// SPDX-License-Identifier: GPL-2.0-or-later
// Local single-player reactions. Only a flight actually started here may
// be steered. Leave native alarms, mission commands and combat AI alone.
#include "bfmath.h"
enum { CIV_IMPACT, CIV_FIRE, CIV_SHOT, CIV_WITNESS, CIV_CAUSES };
enum { CIV_SHOTS=16, CIV_WAVE_DELAY=4, CIV_COOLDOWN=80 };
typedef struct {
    unsigned born;
    int uid,x,z,cause,running,blocked,hesitate,peer,peer_uid;
} CivilFlight;
typedef struct {PanelPoint start,end;} CivilShot;
static CivilFlight civil_flights[THINGS_LIMIT];
static CivilShot civil_shots[CIV_SHOTS];
static int civil_pending,civil_running;
static struct {int starts[CIV_CAUSES],cover,turns,held,finished,aids,paced,pauses,detours;} civil_stats;
static void reset_civil_groups(void);
static void reset_civilians(void){
    reset_civil_groups();
    memset(civil_flights,0,sizeof civil_flights);
    memset(civil_memories,0,sizeof civil_memories);
    civil_last_seen=0;
    civil_pending=civil_running=0;
    civil_stats=(typeof(civil_stats)){0};
    civil_protect_mission();
}
static int civil_eligible(struct Thing *t){
    if(t->Type!=TT_PERSON || t->Health<=0 || t->U.UPerson.OnFace || civil_protected(t) ||
       (t->Flag&(TngF_PlayerAgent|TngF_SelectedAgent|TngF_Destroyed|TngF_InVehicle|TngF_Persuaded|
          TngF_WepRecoil|TngF_StationrSht|TngF_PersKeepPost|TngF_Unkn4000|TngF_Unkn40000000)) ||
       (t->Flag2&(TgF2_IgnoreEnemies|TgF2_ExistsOffMap|TgF2_KnockedOut|TgF2_Unkn0008)))return 0;
    if(t->State!=PerSt_NONE && t->State!=PerSt_WANDER &&
       t->State!=PerSt_WAIT && t->State!=PerSt_GOTO_POINT)return 0;
    return person_is_basic_civilian(t,1) && city_index(t->X>>8,t->Z>>8);
}
static int civil_available(int id){
    struct Thing *t=things+id;
    CivilFlight *f=civil_flights+id;
    if((t->Flag&TngF_DangerFlee) || !civil_eligible(t))return 0;
    return !f->born || f->uid!=t->U.UPerson.UniqueID || env_tick-f->born>=CIV_COOLDOWN;
}
static int civil_begin(int id,int x,int z,int cause,const Uint8 *forecast){
    struct Thing *t=things+id;
    civil_remember(id,x,z);
    CivilExit out=civil_exit(t,x,z,forecast);
    if(!out.dx && !out.dz)return 0;
    make_peep_flee(out.dx,out.dz,t);
    if(!(t->Flag&TngF_DangerFlee))return 0;
    CivilFlight *f=civil_flights+id;
    if(!f->running)civil_running++;
    *f=(CivilFlight){.born=env_tick,.uid=t->U.UPerson.UniqueID,.x=x,.z=z,.cause=cause,.running=1};
    if(civil_profile(t)==CIV_HESITANT && (cause==CIV_WITNESS || cause==CIV_SHOT) &&
       nav_dist(nav_pos(t),(NavPoint){x,z})>=128)f->hesitate=1;
    hazard.fled++;
    civil_stats.starts[cause]++;
    civil_stats.cover+=out.cover;
    return 1;
}
// Existing blast and collapse sources retain their original radius and
// owner exclusion. A victim on the far side of a wall is not a witness.
static void flee_from(int x,int z,int radius,int owner){
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        if(!civil_eligible(t))continue;
        int dx=(t->X>>8)-x,dz=(t->Z>>8)-z;
        if(hypotf(dx,dz)>radius || abs((t->Y>>5)-ground_height(x,z))>150 ||
           sweep_piece((PanelPoint){x,0,z},dx,dz,0,0,owner)<1)continue;
        if(civil_available(id))civil_begin(id,x,z,CIV_IMPACT,NULL);
        else{
            civil_remember(id,x,z);
            civil_flights[id].hesitate=0;
            civil_flights[id].peer=0;
        }
    }
}
// Sample the first real shot segment only. The weapon's Y units are
// one eighth of a street height. Never extend a shot past its contact.
static void civil_shot(int x,int y,int z,int ex,int ey,int ez){
    if(civil_pending>=CIV_SHOTS || (x==ex && z==ez) || !city_index(x,z))return;
    civil_shots[civil_pending++]=(CivilShot){{x,y*8.f,z},{ex,ey*8.f,ez}};
}
static int civil_visible(NavPoint from,NavPoint other){
    if(!city_index(other.x,other.z))return 0;
    int y=ground_height(from.x,from.z);
    return abs(y-ground_height(other.x,other.z))<=150 && wall_passage(from,other,y,0)>=0;
}
static int civil_shot_threat(struct Thing *t,NavPoint *danger){
    NavPoint here=nav_pos(t);
    float best=224;
    int found=0;
    for(int i=0;i<civil_pending;i++){
        PanelPoint a=civil_shots[i].start,b=civil_shots[i].end;
        float dx=b.x-a.x,dz=b.z-a.z;
        float u=SDL_clamp(((here.x-a.x)*dx+(here.z-a.z)*dz)/(dx*dx+dz*dz),0.f,1.f);
        NavPoint p={a.x+u*dx,a.z+u*dz};
        float d=nav_dist(here,p);
        if(d>=best || fabsf(a.y+(b.y-a.y)*u-(t->Y>>5))>192 || !civil_visible(here,p))continue;
        *danger=p;best=d;found=1;
    }
    return found;
}
static int civil_fire_at(NavPoint here,NavPoint *danger){
    int cx=(int)here.x>>8,cz=(int)here.z>>8,found=0;
    float best=416;
    for(int z=SDL_max(1,cz-2);z<=SDL_min(126,cz+2);z++)
    for(int x=SDL_max(1,cx-2);x<=SDL_min(126,cx+2);x++){
        if(!street_burning(z*128+x))continue;
        NavPoint p={x*256+128,z*256+128};
        float d=nav_dist(here,p);
        if(d>=best || !civil_visible(here,p))continue;
        *danger=p;best=d;found=1;
    }
    return found;
}
static int civil_fire_threat(struct Thing *t,NavPoint *danger){
    return civil_fire_at(nav_pos(t),danger);
}
#include "civilian_aid.inc"
#include "civilian_loss.inc"
#include "civilian_meet.inc"
#include "civilian_groups.inc"
// Relay once to at most two nearby observers. The danger stays where
// it was, so neighbours do not run away from the escaping person.
static void civil_relay(struct Thing *runner,const CivilFlight *f,const Uint8 *forecast){
    int ids[2]={0};
    float scores[2]={384,384};
    NavPoint here=nav_pos(runner);
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        if(t==runner || !civil_available(id))continue;
        NavPoint p=nav_pos(t);
        float d=nav_dist(here,p);
        if(d>=384)continue;
        float score=d-768*civil_aid_priority(runner,t)-384*civil_together(runner->ThingOffset,id);
        if(score>=scores[1] || !civil_visible(here,p))continue;
        int slot=score<scores[0]?0:1;
        if(!slot){scores[1]=scores[0];ids[1]=ids[0];}
        scores[slot]=score;ids[slot]=id;
    }
    for(int j=0;j<2;j++)
        if(ids[j] && civil_begin(ids[j],f->x,f->z,CIV_WITNESS,forecast)){
            social.alerts+=civil_together(runner->ThingOffset,ids[j]);
            civil_offer_aid(runner->ThingOffset,ids[j]);
        }
}
static void civil_reactions(void){
    if(!env_live && !civil_running && !civil_pending &&
       (!civil_last_seen || env_tick-civil_last_seen>=CIV_LONGEST_MEMORY))return;
    const Uint8 *forecast=env_live && watch_forecast()?watch_plan.cells:NULL;
    // Direct danger takes precedence over a delayed alarm.
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        CivilFlight *f=civil_flights+id;
        if(f->running && (t->Type!=TT_PERSON || f->uid!=t->U.UPerson.UniqueID ||
           !(t->Flag&TngF_DangerFlee) || !civil_eligible(t) || env_tick-f->born>=50)){
            f->running=0;civil_running--;civil_stats.finished++;
        }
        CivilMemory *m=civil_memories+id;
        if(!env_live && !civil_pending && !m->place[0].seen)continue;
        if(m->place[0].seen && (t->Type!=TT_PERSON || m->uid!=t->U.UPerson.UniqueID ||
           env_tick-m->place[0].seen>=civil_duration(t)))
            *m=(CivilMemory){0};
        if(!civil_eligible(t))continue;
        NavPoint danger;
        int cause=-1;
        if(env_live && civil_fire_threat(t,&danger))cause=CIV_FIRE;
        else if(civil_pending && civil_shot_threat(t,&danger))cause=CIV_SHOT;
        if(cause>=0){
            if(!f->running && civil_available(id))
                civil_begin(id,danger.x,danger.z,cause,forecast);
            else{
                // Learn about a new threat without restarting the native timer.
                civil_remember(id,danger.x,danger.z);
                if(cause==CIV_FIRE || nav_dist(nav_pos(t),danger)<128)f->hesitate=0;
                if(cause==CIV_SHOT)f->peer=0;
            }
        }
        if(m->place[0].seen && !f->running && t->State==PerSt_WANDER &&
           !(t->Flag&(TngF_DangerFlee|TngF_TriggerUse)) && !t->U.UPerson.RecoilTimer)
            civil_stats.detours+=civil_detour(t,forecast);
    }
    civil_pending=0;
    for(int id=1;id<THINGS_LIMIT && civil_running;id++){
        CivilFlight *f=civil_flights+id;
        if(!f->running)continue;
        struct Thing *t=things+id;
        unsigned age=env_tick-f->born;
        if(age==CIV_WAVE_DELAY && f->cause!=CIV_WITNESS)civil_relay(t,f,forecast);
        if(!f->blocked && (!age || age%8))continue;
        f->blocked=0;
        NavPoint danger;
        if(env_live && civil_fire_threat(t,&danger)){f->x=danger.x;f->z=danger.z;}
        CivilExit out=civil_exit(t,f->x,f->z,forecast);
        if(!out.dx && !out.dz)continue;
        short angle=LbArcTanAngle(out.dx,-out.dz);
        if(t->U.UPerson.RecoilDir==(angle>>3))continue;
        change_person_angle_full(t,angle);
        t->U.UPerson.RecoilDir=angle>>3;
        civil_stats.turns++;
        civil_stats.cover+=out.cover;
    }
}
static void civil_turn(void){
    civil_reactions();
    civil_group_turn();
}
// Check the proposed step before the native collision solver. Never
// trap a runner inside the burning cell they are trying to leave.
static void civil_stride(struct Thing *t,int *dx,int *dz){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT || (!*dx && !*dz))return;
    CivilFlight *f=civil_flights+id;
    if(!f->running || f->uid!=t->U.UPerson.UniqueID || civil_protected(t) ||
       (t->Flag&(TngF_Persuaded|TngF_WepRecoil|TngF_Destroyed)))return;
    NavPoint a=nav_pos(t);
    int from=city_index(a.x,a.z),via;
    int burning=from && street_burning(from);
    if(f->hesitate && env_tick-f->born<3 && from && !burning){
        *dx=*dz=0;civil_stats.pauses++;return;
    }
    if(!burning && f->peer)civil_aid_stride(t,dx,dz);
    NavPoint b={a.x+*dx/256.f,a.z+*dz/256.f};
    if(burning && from==city_index(b.x,b.z))return;
    if(nav_edge(t,a,b,&via)<0){
        f->blocked=1;*dx=*dz=0;civil_stats.held++;
    }
}

#include "civilian_fixture.inc"
