// SPDX-License-Identifier: GPL-2.0-or-later
// Independent of actor subtype, camera and the native gameplay RNG.
enum { CIV_CAUTIOUS, CIV_IMPULSIVE, CIV_HESITANT, CIV_HELPFUL, CIV_PROFILES };
static int civil_profile(const struct Thing *t){
    unsigned key=t->U.UPerson.UniqueID+257u*t->ThingOffset;
    return (key*2654435761u)>>30;
}
enum { CIV_LONGEST_MEMORY=224 };
static unsigned civil_duration(const struct Thing *t){
    static const unsigned duration[CIV_PROFILES]={CIV_LONGEST_MEMORY,112,160,192};
    return duration[civil_profile(t)];
}
typedef struct { NavPoint p;unsigned seen; } CivilPlace;
typedef struct { int uid; CivilPlace place[2]; } CivilMemory;
static CivilMemory civil_memories[THINGS_LIMIT];
static unsigned civil_last_seen;
static void civil_remember(int id,int x,int z){
    if(!city_index(x,z))return;
    CivilMemory *m=civil_memories+id;
    int uid=things[id].U.UPerson.UniqueID;
    if(m->uid!=uid)*m=(CivilMemory){.uid=uid};
    NavPoint p={x,z};
    // A burst or a second warning at the same spot consumes one slot.
    if(m->place[0].seen && nav_dist(m->place[0].p,p)>192)m->place[1]=m->place[0];
    m->place[0]=(CivilPlace){p,env_tick};
    civil_last_seen=env_tick;
}
// Charge only the part of a step that actually approaches a remembered
// source. Moving out, or passing beyond its fading radius, costs nothing.
static float civil_risk(const struct Thing *t,NavPoint a,NavPoint b){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT)return 0;
    const CivilMemory *m=civil_memories+id;
    if(!m->place[0].seen || m->uid!=t->U.UPerson.UniqueID)return 0;
    float dx=b.x-a.x,dz=b.z-a.z,len2=dx*dx+dz*dz;
    if(!len2)return 0;
    unsigned life=civil_duration(t);
    float risk=0;
    for(int i=0;i<2;i++){
        CivilPlace q=m->place[i];
        unsigned age=env_tick-q.seen;
        if(!q.seen || age>=life)continue;
        float u=((q.p.x-a.x)*dx+(q.p.z-a.z)*dz)/len2;
        if(u<=0)continue;
        u=SDL_min(u,1.f);
        float weight=1.f-age/(float)life;
        float approach=SDL_min(nav_dist(a,q.p),1024*weight)-
            nav_dist((NavPoint){a.x+u*dx,a.z+u*dz},q.p);
        if(approach>0)risk+=weight*approach;
    }
    return risk;
}
// Reorient only free walkers, before the native wander routine computes
// its velocity. No path, timer, destination or animation mode is replaced.
static NavPoint civil_ahead(NavPoint pos,int dir){
    const struct Direction *d=angle_direction+dir;
    float scale=192.f/ANGLE_DIRECTION_DISTANCE;
    return (NavPoint){pos.x+d->DiX*scale,pos.z+d->DiY*scale};
}
static int civil_detour(struct Thing *t,const Uint8 *forecast){
    int dir=t->U.UPerson.Angle;
    NavPoint here=nav_pos(t);
    int from=city_index(here.x,here.z);
    if(dir>=8 || !from || street_burning(from))return 0;
    float risk=civil_risk(t,here,civil_ahead(here,dir));
    if(risk<12)return 0;
    // Prefer a small turn. Never take a shortcut into a predicted fire.
    int best=dir,side=(t->U.UPerson.UniqueID&1)?1:-1;
    float score=risk;
    for(int n=1;n<=2;n++)for(int j=0;j<2;j++){
        int next=(dir+(j?-side:side)*n+8)&7,via;
        NavPoint b=civil_ahead(here,next);
        float cost=nav_edge(t,here,b,&via);
        if(cost<0)continue;
        int to=city_index(b.x,b.z);
        if(forecast && (forecast[to] || nav_scan(here,b,from,to,0,NULL,forecast)))continue;
        float value=civil_risk(t,here,b)+n*5+SDL_max(0.f,cost-192);
        if(value<score){score=value;best=next;}
    }
    if(best==dir)return 0;
    change_person_angle(t,best);
    return 1;
}
