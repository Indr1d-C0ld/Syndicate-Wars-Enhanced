// SPDX-License-Identifier: GPL-2.0-or-later
// Local single-player reactions. Only a flight actually started here may
// be steered. Leave native alarms, mission commands and combat AI alone.
#include "bfmath.h"
enum { CIV_IMPACT, CIV_FIRE, CIV_SHOT, CIV_WITNESS, CIV_CAUSES };
enum { CIV_SHOTS=16, CIV_WAVE_DELAY=4, CIV_COOLDOWN=80 };
typedef struct {
    unsigned born;
    int uid,x,z,cause,running,blocked;
} CivilFlight;
typedef struct {PanelPoint start,end;} CivilShot;
static CivilFlight civil_flights[THINGS_LIMIT];
static CivilShot civil_shots[CIV_SHOTS];
static int civil_pending,civil_running;
static struct {int starts[CIV_CAUSES],cover,turns,held,finished;} civil_stats;
static void reset_civilians(void){
    memset(civil_flights,0,sizeof civil_flights);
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
    CivilExit out=civil_exit(t,x,z,forecast);
    if(!out.dx && !out.dz)return 0;
    make_peep_flee(out.dx,out.dz,t);
    if(!(t->Flag&TngF_DangerFlee))return 0;
    CivilFlight *f=civil_flights+id;
    if(!f->running)civil_running++;
    *f=(CivilFlight){env_tick,t->U.UPerson.UniqueID,x,z,cause,1,0};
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
        if(!civil_available(id))continue;
        int dx=(t->X>>8)-x,dz=(t->Z>>8)-z;
        if(hypotf(dx,dz)>radius || abs((t->Y>>5)-ground_height(x,z))>150 ||
           sweep_piece((PanelPoint){x,0,z},dx,dz,0,0,owner)<1)continue;
        civil_begin(id,x,z,CIV_IMPACT,NULL);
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
static int civil_fire_threat(struct Thing *t,NavPoint *danger){
    NavPoint here=nav_pos(t);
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
// Relay once to at most two nearby observers. The danger stays where
// it was, so neighbours do not run away from the escaping person.
static void civil_relay(struct Thing *runner,const CivilFlight *f,const Uint8 *forecast){
    int ids[2]={0};
    float ranges[2]={384,384};
    NavPoint here=nav_pos(runner);
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        if(t==runner || !civil_available(id))continue;
        NavPoint p=nav_pos(t);
        float d=nav_dist(here,p);
        if(d>=ranges[1] || !civil_visible(here,p))continue;
        int slot=d<ranges[0]?0:1;
        if(!slot){ranges[1]=ranges[0];ids[1]=ids[0];}
        ranges[slot]=d;ids[slot]=id;
    }
    for(int j=0;j<2;j++)if(ids[j])civil_begin(ids[j],f->x,f->z,CIV_WITNESS,forecast);
}
static void civil_turn(void){
    if(!env_live && !civil_running && !civil_pending)return;
    const Uint8 *forecast=env_live && watch_forecast()?watch_plan.cells:NULL;
    // Direct danger takes precedence over a delayed alarm.
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        CivilFlight *f=civil_flights+id;
        if(f->running && (t->Type!=TT_PERSON || f->uid!=t->U.UPerson.UniqueID ||
           !(t->Flag&TngF_DangerFlee) || !civil_eligible(t) || env_tick-f->born>=50)){
            f->running=0;civil_running--;civil_stats.finished++;
        }
        if(f->running || (!civil_pending && !env_live) || !civil_available(id))continue;
        NavPoint danger;
        if(env_live && civil_fire_threat(t,&danger))
            civil_begin(id,danger.x,danger.z,CIV_FIRE,forecast);
        else if(civil_pending && civil_shot_threat(t,&danger))
            civil_begin(id,danger.x,danger.z,CIV_SHOT,forecast);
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
// Check the proposed step before the native collision solver. Never
// trap a runner inside the burning cell they are trying to leave.
static void civil_stride(struct Thing *t,int *dx,int *dz){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT || (!*dx && !*dz))return;
    CivilFlight *f=civil_flights+id;
    if(!f->running || f->uid!=t->U.UPerson.UniqueID || civil_protected(t) ||
       (t->Flag&(TngF_Persuaded|TngF_WepRecoil|TngF_Destroyed)))return;
    NavPoint a=nav_pos(t),b={a.x+*dx/256.f,a.z+*dz/256.f};
    int from=city_index(a.x,a.z),to=city_index(b.x,b.z),via;
    if(from && from==to && street_burning(from))return;
    if(nav_edge(t,a,b,&via)<0){
        f->blocked=1;*dx=*dz=0;civil_stats.held++;
    }
}

#include "civilian_fixture.inc"
