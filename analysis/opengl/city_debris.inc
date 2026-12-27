// SPDX-License-Identifier: GPL-2.0-or-later
// Simulation state. Only the single-player turn hook can create contacts.
// One group per collapsed building, using the same geometry as ruin_mesh.
#include "vehicle.h"
typedef struct {float x,z,rx,rz,height;int levels;} Envelope;
static Envelope measure_block(struct Thing *);
static Envelope city_blocks[THINGS_LIMIT];
typedef struct {float x,z,y;unsigned due;} Landing;
typedef struct {Landing chip[24];int count,owner;unsigned born,first;int levels,hot;} Wreck;
static Wreck wrecks[32];
#include "impact_wave.inc"
static float impact_radius(int levels){return 840+levels*108;}
static struct {unsigned tick;int uid;} staggered[THINGS_LIMIT];
static struct {int x,z,valid;} origin[THINGS_LIMIT];
typedef struct {unsigned start;int depth,cell;unsigned char heat[6];} FireLink;
static FireLink fire_links[THINGS_LIMIT];
static struct {unsigned start;int uid;} fuel[THINGS_LIMIT];
static struct {int fled,exploded,failed;} hazard;
static struct {int groups,landed,blocks,agents,cars,links;} city_stats;
static void city_collapse(int id);
static void reset_falls(void);
static void clear_debris(void){
    reset_falls();
    memset(origin,0,sizeof origin);
    memset(fuel,0,sizeof fuel);
    memset(&hazard,0,sizeof hazard);
    memset(city_blocks,0,sizeof city_blocks);
    memset(staggered,0,sizeof staggered);
    memset(wrecks,0,sizeof wrecks);
    arrival_count=0;
    memset(wall_stress,0,sizeof wall_stress);
    memset(wall_impulses,0,sizeof wall_impulses);
    memset(&shock,0,sizeof shock);
    memset(fire_links,0,sizeof fire_links);
    memset(&city_stats,0,sizeof city_stats);
}
// Clip the entire segment, not only its endpoint. Preserve tangential motion.
// An actor caught inside a fresh landing may walk out of it.
static int deflect(float x,float z,float r,float *vx,float *vz){
    float dot=x*(*vx)+z*(*vz);
    if(dot>=0)return 0;
    float len2=*vx*(*vx)+*vz*(*vz),d2=x*x+z*z;
    float disc=dot*dot-len2*(d2-r*r);
    if(disc<=0 || len2<.000001f)return 0;
    float t=(-dot-sqrtf(disc))/len2;
    if(t>=1)return 0;
    t=SDL_max(0.f,t-.001f);
    x+=t*(*vx);z+=t*(*vz);
    float inward=(1-t)*(x*(*vx)+z*(*vz))/SDL_max(.00001f,x*x+z*z);
    *vx-=x*inward;*vz-=z*inward;
    return 1;
}
#include "street_contact.inc"
static void avoid_debris(struct Thing *t,int *dx,int *dz){
    if(t->Health<=0 || (t->Flag&TngF_Destroyed))return;
    int id=t->ThingOffset;
    float x=t->X/256.f,z=t->Z/256.f,vx=*dx/256.f,vz=*dz/256.f;
    if(id>0 && id<THINGS_LIMIT && staggered[id].tick &&
       staggered[id].uid==t->U.UPerson.UniqueID && env_tick-staggered[id].tick<6){
        vx*=.45f;vz*=.45f;
    }
    if(!city_stats.groups && !fallout.solid){*dx=(int)(vx*256);*dz=(int)(vz*256);return;}
    int changed=0;
    for(int pass=0;pass<3;pass++){
        int contacts=avoid_falls(x,t->Y>>5,z,SDL_clamp(t->Radius,12,42),&vx,&vz);
        for(int i=0;i<32;i++){
            Wreck *w=wrecks+i;
            if(!w->count || env_tick-w->born>=420)continue;
            for(int j=0;j<w->count;j++){
                Landing p=w->chip[j];
                if(env_tick-w->born<p.due || fabsf((t->Y>>5)-p.y)>115)continue;
                contacts+=deflect(x-p.x,z-p.z,36+SDL_clamp(t->Radius,12,42),&vx,&vz);
            }
        }
        if(!contacts)break;
        changed=1;
    }
    *dx=(int)(vx*256);*dz=(int)(vz*256);
    city_stats.blocks+=changed;
}
static void debris_contact(Landing p,int owner,int material){
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        int car=t->Type==TT_VEHICLE && t->SubType==SubTT_VEH_GROUND;
        if(!car && !(t->Type==TT_PERSON && t->SubType==SubTT_PERS_AGENT))continue;
        if(t->Health<=0 || (t->Flag&(TngF_Destroyed|TngF_InVehicle)) ||
           (t->Flag2&TgF2_ExistsOffMap) || (!car && t->U.UPerson.OnFace))continue;
        float x=(t->X>>8)-p.x,z=(t->Z>>8)-p.z;
        if(fabsf(x)>320 || fabsf(z)>320 || fabsf((t->Y>>5)-p.y)>146)continue;
        float r=car?155+SDL_clamp(t->Radius,32,144):172;
        if(material>=0)r*=material==SPL_GLASS?.36f:material==SPL_PLASTER?.55f:.82f;
        float d=hypotf(x,z);
        if(d>=r || sweep_piece((PanelPoint){p.x,p.y,p.z},x,z,0,0,owner)<1)continue;
        int uid=car?t->U.UVehicle.UniqueID:t->U.UPerson.UniqueID;
        if(staggered[id].uid==uid && staggered[id].tick && env_tick-staggered[id].tick<10)continue;
        staggered[id].tick=env_tick;staggered[id].uid=uid;
        int loss=material<0?4+(int)(20*(1-d/r)):
            1+(int)((material==SPL_GLASS?2:material==SPL_PLASTER?5:material==SPL_RACK?18:11)*(1-d/r));
        if(car){
            // Armoured vehicles, trains and the final hit point are excluded.
            loss=SDL_min(t->Health-1,loss);
            if(loss>0){
                vehicle_hit_by_bullet(t,2*loss,(int)x,-64,(int)z,things+owner,DMG_NULL);
                city_stats.cars++;
            }
        }else{
            if(material>=0)bruise(t,loss);
            float a=t->U.UPerson.Angle*.78539816f;
            Wear *w=agent_wear(t);
            if(w){
                w->lateral=(x*cosf(a)-z*sinf(a))/SDL_max(d,1.f);
                w->side=w->lateral>0?-1:1;
                w->zone=1;
            }
            flinch[id]=(Flinch){uid,12,render_anim_turn};
            city_stats.agents++;
        }
    }
}
static void fragment_contact(Landing p,int owner){debris_contact(p,owner,-1);}
static void fallen_step(void){
    for(int i=0;i<32;i++){
        Wreck *w=wrecks+i;
        if(!w->count)continue;
        unsigned age=env_tick-w->born;
        if(age>=420){w->count=0;city_stats.groups--;continue;}
        for(int j=0;j<w->count;j++)if(age==w->chip[j].due){
            if(w->first && w->first==age){
                w->first=0;
                Landing p=w->chip[j];
                plan_impacts(i,w->owner,(PanelPoint){p.x,p.y,p.z},impact_radius(w->levels));
            }
            city_stats.landed++;
            fragment_contact(w->chip[j],w->owner);
        }
    }
}
