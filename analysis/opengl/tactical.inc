// SPDX-License-Identifier: GPL-2.0-or-later
#include "pepgroup.h"
enum { GAP_LIMIT=128, SHOCK_TURNS=6, MOVE_TURNS=26, HOLD_TURNS=40 };
typedef struct {
    int vector,face,owner,key,kind;
    PanelPoint p;
    float ux,uz,half;
    unsigned ready;
    Uint32 stamp;
} Gap;
typedef struct {
    unsigned start,uid;
    float x,z,back_x,back_z;
    int blocked,side,go;
} Retreat;
static Gap gaps[GAP_LIMIT];
static unsigned gap_count;
static Retreat retreats[THINGS_LIMIT];
static unsigned stepped[THINGS_LIMIT],active_until;
static void reset_clouds(void);
static void reset_navigation(void);
static void clear_tactical(void){
    reset_navigation();
    reset_clouds();
    gap_count=active_until=0;
    memset(stepped,0,sizeof stepped);
    memset(gaps,0,sizeof gaps);
    memset(retreats,0,sizeof retreats);
}
static int gap_live(const Gap *g){
    if(!g->vector || g->vector>=next_col_vect || !game_col_vects || !things)return 0;
    struct Thing *o=things+g->owner;
    return o->Type==TT_BUILDING && !(o->Flag&TngF_Destroyed) && o->U.UObject.Object==g->key &&
        game_col_vects[g->vector].Face==g->face;
}
static float gap_axis(const Gap *g,float x,float z){
    return (x-g->p.x)*g->ux+(z-g->p.z)*g->uz;
}
static float gap_side(const Gap *g,float x,float z){
    return (z-g->p.z)*g->ux-(x-g->p.x)*g->uz;
}
static int gap_cut(const Gap *g,float x,float z,float dx,float dz,float radius){
    float a=gap_side(g,x,z),d=dz*g->ux-dx*g->uz;
    if(fabsf(d)<.001f)return 0;
    float u=-a/d;
    return u>=0 && u<=1 && fabsf(gap_axis(g,x+u*dx,z+u*dz))+radius<=g->half;
}
static Gap *shot_gap(int v,PanelPoint p){
    for(unsigned i=0;i<gap_count;i++){
        Gap *g=gaps+i;
        if(g->vector==v && env_tick>=g->ready && p.y>=g->p.y-12 && p.y<=g->p.y+190 &&
           fabsf(gap_axis(g,p.x,p.z))<=g->half && gap_live(g))return g;
    }
    return NULL;
}
static int doorway(const struct Thing *t,int v,int owner,float x,float z,float dx,float dz){
    if(!gap_count || t->U.UPerson.OnFace || (t->Flag&(TngF_InVehicle|TngF_StandOnVehicle)))return 0;
    for(unsigned i=0;i<gap_count;i++){
        const Gap *g=gaps+i;
        if(g->vector!=v || g->owner!=owner || env_tick<g->ready || !gap_live(g))continue;
        if(fabsf((t->Y>>5)-g->p.y)>52)continue;
        if(gap_cut(g,x,z,dx,dz,SDL_max(48,t->Radius)+4))return 1;
    }
    return 0;
}
int tactical_pass(struct Thing *t,int v,int owner,int dx,int dz){
    return gap_count && city_allowed() && doorway(t,v,owner,t->X>>8,t->Z>>8,dx,dz);
}
static void gap_dust(PanelPoint p,int kind,unsigned seed,int foot);
static void weather_stride(struct Thing *,float,float);
void tactical_crossed(struct Thing *t,int oldx,int oldz){
    if(!city_allowed() || t->U.UPerson.OnFace)return;
    int id=t->ThingOffset;
    int routed=env_tick && id>0 && id<THINGS_LIMIT && stepped[id]==env_tick;
    int wet_agent=(t->Flag&TngF_PlayerAgent) && (env_weather==MWeathr_Rainy || env_weather==MWeathr_Snowy);
    if((routed || wet_agent) && !(t->Flag&(TngF_InVehicle|TngF_StandOnVehicle)))
        weather_stride(t,oldx/256.f,oldz/256.f);
    if(!gap_count)return;
    float x=oldx/256.f,z=oldz/256.f,ex=t->X/256.f,ez=t->Z/256.f;
    for(unsigned i=0;i<gap_count;i++){
        Gap *g=gaps+i;
        if(env_tick<g->ready || fabsf((t->Y>>5)-g->p.y)>52 ||
           !gap_cut(g,x,z,ex-x,ez-z,SDL_max(48,t->Radius)+4) || !gap_live(g))continue;
        if((gap_side(g,x,z)<0)==(gap_side(g,ex,ez)<0))continue;
        struct Thing *o=things+g->owner;
        if(gap_side(g,o->X>>8,o->Z>>8)*gap_side(g,ex,ez)>0)t->Flag2|=TgF2_InsideBuilding;
        else t->Flag2&=~TgF2_InsideBuilding;
        gap_dust((PanelPoint){ex,g->p.y+8,ez},g->kind,t->ThingOffset+env_tick,1);
        break;
    }
}
// Adjacent penetrations must cut the same low section of one wall.
static int gap_pair(Gap *g,const WeakSpot *s,const WeakSpot *b,struct ColVect c,int floor){
    if(s==b || b->wear!=100 || b->face!=s->face || b->vector!=s->vector ||
       fabsf(s->p.y-b->p.y)>85 || SDL_max(s->p.y,b->p.y)>floor+170 ||
       SDL_min(s->p.y,b->p.y)<floor-12)return 0;
    float tx=c.X2-c.X1,tz=c.Z2-c.Z1,len=hypotf(tx,tz);
    if(len<200)return 0;
    g->ux=tx/len;g->uz=tz/len;
    float dist=fabsf((s->p.x-b->p.x)*g->ux+(s->p.z-b->p.z)*g->uz);
    if(dist<54 || dist>144)return 0;
    g->p=(PanelPoint){(s->p.x+b->p.x)*.5f,floor,(s->p.z+b->p.z)*.5f};
    float u=-gap_axis(g,c.X1,c.Z1);
    g->half=SDL_min(94+dist*.5f,SDL_min(u,len-u));
    return g->half>=100;
}
// Planning, following a route and reacting to a breach require the same
// ground-level actor. A stunned person can still have health and a weapon.
static int tactical_walker(const struct Thing *t){
    return t->Type==TT_PERSON && t->Health>0 && !t->U.UPerson.OnFace &&
        !(t->Flag&(TngF_Destroyed|TngF_InVehicle|TngF_StandOnVehicle|TngF_Unkn4000)) &&
        !(t->Flag2&(TgF2_KnockedOut|TgF2_ExistsOffMap));
}
static int defender(struct Thing *t){
    if(!tactical_walker(t) || !t->U.UPerson.CurrentWeapon ||
       (t->Flag&(TngF_PlayerAgent|TngF_Persuaded)) || t->State==PerSt_PERSON_BURNING)return 0;
    int group=t->U.UPerson.EffectiveGroup,ours=ingame.MyGroup;
    if(group>=32 || ours<0 || ours>=32 || group==ours || groups_have_truce(group,ours) ||
       groups_have_truce(ours,group) || person_is_dead_or_dying(t->ThingOffset))return 0;
    return groups_have_kill_on_sight(group,ours) || (t->PTarget && career_slot(t->PTarget)>=0);
}
static int flank_clear(const Gap *g,float x,float z,int radius){
    struct ColVect c=game_col_vects[g->vector];
    float u=gap_axis(g,x,z);
    if(u<gap_axis(g,c.X1,c.Z1)+radius || u>gap_axis(g,c.X2,c.Z2)-radius)return 0;
    for(unsigned i=0;i<gap_count;i++)if(gaps[i].vector==g->vector &&
        fabsf(gap_axis(gaps+i,x,z))<gaps[i].half+radius)return 0;
    return 1;
}
static void seek_flank(struct Thing *t,const Gap *g,Retreat *r){
    float x=t->X>>8,z=t->Z>>8,side=gap_side(g,x,z),u=gap_axis(g,x,z);
    int radius=SDL_max(48,t->Radius);
    float dir=side<0?-1:1;
    r->back_x=-dir*g->uz;r->back_z=dir*g->ux;
    r->side=u<0?-1:1;
    for(int k=0;k<2;k++){
        int sign=k?-r->side:r->side;
        float offset=sign*(g->half+radius+56),back=SDL_max(radius+42,fabsf(side)+35);
        float ex=g->p.x+g->ux*offset+r->back_x*back,ez=g->p.z+g->uz*offset+r->back_z*back;
        int cell=city_index(ex,ez);
        if(!flank_clear(g,ex,ez,radius) || !street_open(cell) || street[cell].fire ||
           fabsf(ground_height(ex,ez)-g->p.y)>48 || hypotf(ex-x,ez-z)>495)continue;
        if(sweep_piece((PanelPoint){x,g->p.y,z},ex-x,ez-z,0,0,-1)<1)continue;
        r->side=sign;r->x=ex;r->z=ez;r->go=1;return;
    }
}
static void alert_gap(Gap *g,float dx,float dz){
    for(int i=1;i<THINGS_LIMIT;i++){
        struct Thing *t=things+i;
        if(t->Type!=TT_PERSON || fabsf((t->Y>>5)-g->p.y)>65)continue;
        float x=t->X>>8,z=t->Z>>8;
        if(hypotf(x-g->p.x,z-g->p.z)>395 || gap_side(g,x,z)*(dz*g->ux-dx*g->uz)<0 ||
           fabsf(gap_axis(g,x,z))>g->half+76 || !defender(t))continue;
        if(sweep_piece(g->p,x-g->p.x,z-g->p.z,0,0,g->owner)<1)continue;
        Retreat *r=retreats+i;
        if(r->start && r->uid==t->U.UPerson.UniqueID && env_tick-r->start<55)continue;
        *r=(Retreat){.start=env_tick,.uid=t->U.UPerson.UniqueID};
        seek_flank(t,g,r);
        braces[i]=(Brace){render_anim_turn,t->U.UPerson.UniqueID,r->side,1};
        active_until=env_tick+HOLD_TURNS;
    }
}
static void open_gap(WeakSpot *s,int owner,int kind,float dx,float dz){
    if(!owner || gap_count>=GAP_LIMIT || !env_tick)return;
    struct Thing *o=things+owner;
    struct ColVect c=game_col_vects[s->vector];
    if(o->Type!=TT_BUILDING || (o->Flag&TngF_Destroyed) || o->SubType==SubTT_BLD_GATE ||
       (c.Face<0 && (-c.Face>=next_object_face4 || (game_object_faces4[-c.Face].GFlags&FGFlg_Unkn10))))return;
    Gap g={.vector=s->vector,.face=c.Face,.owner=owner,.key=o->U.UObject.Object,.kind=kind,
           .ready=env_tick+(kind==W_METAL?8:kind==W_GLASS?3:5),.stamp=render_anim_turn};
    int floor=ground_height(s->p.x,s->p.z);
    for(unsigned i=0;i<SDL_min(spot_next,2048u);i++){
        if(!gap_pair(&g,s,spots+i,c,floor))continue;
        for(unsigned j=0;j<gap_count;j++)if(gaps[j].vector==s->vector &&
            fabsf(gap_axis(gaps+j,g.p.x,g.p.z))<70)return;
        gaps[gap_count++]=g;
        gap_dust(g.p,kind,env_tick+s->vector,0);
        alert_gap(&g,dx,dz);
        return;
    }
}
static Retreat *active_retreat(struct Thing *t){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT || env_tick>=active_until)return NULL;
    Retreat *r=retreats+id;
    return r->start && r->uid==t->U.UPerson.UniqueID && env_tick-r->start<HOLD_TURNS && defender(t)?r:NULL;
}
#include "navigation.inc"
// Once per turn, either redirect the normal stride or use the same collision
// solver for a stationary guard. Never move a unit twice.

static void retreat_motion(struct Thing *t,Retreat *r,unsigned age,int *dx,int *dz){
    float x=t->X/256.f,z=t->Z/256.f;
    float vx=r->x-x,vz=r->z-z,d=hypotf(vx,vz);
    if(age<SHOCK_TURNS){
        float speed=(6-age)*2;
        vx=r->back_x*speed;vz=r->back_z*speed;
    }else if(r->go && age<MOVE_TURNS && d>12){
        float speed=SDL_min(21.f,d)*SDL_min(1.f,(age-4)*.36f);
        vx*=speed/d;vz*=speed/d;
    }else{
        if(!r->go || d>35)r->start=0;
        return;
    }
    int cell=city_index(x+vx,z+vz);
    if(!street_open(cell) || street[cell].fire){r->start=0;return;}
    *dx=lrintf(256*vx);*dz=lrintf(256*vz);
    if(age>=SHOCK_TURNS && age%3==0)
        gap_dust((PanelPoint){x,(t->Y>>5)+5,z},W_STONE,env_tick+t->ThingOffset,1);
}
static void defensive_stride(struct Thing *t,int *dx,int *dz){
    Retreat *r=active_retreat(t);
    if(!r){navigate_stride(t,dx,dz,0);return;}
    unsigned age=env_tick-r->start;
    *dx=*dz=0;
    if(stepped[t->ThingOffset]==env_tick)return;
    stepped[t->ThingOffset]=env_tick;
    retreat_motion(t,r,age,dx,dz);
}
extern short tactical_displace(struct Thing *,int,int);
static void stationary_defenders(void){
    if(!city_allowed() || !env_tick)return;
    for(int i=1;i<THINGS_LIMIT;i++){
        if(!retreats[i].start && !routes[i].count)continue;
        struct Thing *t=things+i;
        if(t->Type!=TT_PERSON)continue;
        if(routes[i].target && route_valid(t,routes+i) && !active_retreat(t))
            face_sector(t,nav_pos(t->PTarget));
        if(stepped[i]==env_tick)continue;
        int dx=0,dz=0;
        if(active_retreat(t))defensive_stride(t,&dx,&dz);
        else if(!navigate_stride(t,&dx,&dz,1))continue;
        if(!dx && !dz)continue;
        avoid_debris(t,&dx,&dz);
        if(tactical_displace(t,dx,dz) && retreats[i].start && ++retreats[i].blocked>=3)retreats[i].start=0;
    }
}
#include "tactical_fx.inc"

#include "tactical_probe.inc"
#include "navigation_probe.inc"
