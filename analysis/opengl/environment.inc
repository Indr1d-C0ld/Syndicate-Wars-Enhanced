// SPDX-License-Identifier: GPL-2.0-or-later
// Single-player street state. Nothing here depends on the draw list, current
// camera or frame rate. Cells are indexed with the game's 128 x 128 map.
#include "game.h"
#include "game_options.h"
#include "game_speed.h"
#include "command.h"
#include "packet.h"
#include "campaign.h"
#include "enginsngtxtr.h"
typedef struct {
    Uint32 fire,rubble,burst;
    Uint8 depth,charge,embers;
} Street;
typedef struct {int type,key,peak,hp,site;} Site;
static Street street[128*128];
static Site sites[THINGS_LIMIT];
static unsigned env_tick,env_turn,env_spread,env_bursts,env_steps,env_slow;
static int env_on,env_test,env_map,env_mission,env_weather,env_live,env_gust;
#include "city_debris.inc"
static int city_index(int x,int z){
    if(x<256 || z<256 || x>=127*256 || z>=127*256)return 0;
    return (z>>8)*128+(x>>8);
}
static int street_open(int k){
    if(k<128 || k>=127*128 || (k&127)==0 || (k&127)==127)return 0;
    struct MyMapElement *m=game_my_big_map+k;
    return !(m->Flags2&(MEF2_Unkn04|MEF2_Unkn01)) && !floor_texture_is_fluid(m->Texture&0x3fff);
}
static int nearby_street(int k){
    if(!k || street_open(k))return k;
    static const int around[]={1,-1,128,-128,129,127,-127,-129};
    for(int j=0;j<8;j++)if(street_open(k+around[j]))return k+around[j];
    return 0;
}
static int utility_site(struct Thing *t){
    int first=t->U.UObject.Object,last=first+t->U.UObject.NumbObjects;
    if(first<0 || last>next_object || !game_textures)return 0;
    for(int i=first;i<last;i++){
        struct SingleObject *o=game_objects+i;
        int end=o->StartFace4+o->NumbFaces4;
        if(end>next_object_face4)continue;
        for(int j=o->StartFace4;j<end;j++){
            struct SingleObjectFace4 *f=game_object_faces4+j;
            if(!f->Texture || f->Texture>=game_textures_limit)continue;
            struct SingleFloorTexture *tex=game_textures+f->Texture;
            // Original portal atlas rectangle, also used by Neon HD.
            if(t->SubType!=SubTT_BLD_BILLBOARD && !(tex->Page==3 &&
                tex->TMapX1>=129 && tex->TMapX1<=160 && tex->TMapY1>=92 && tex->TMapY1<=124))continue;
            int x=0,z=0;
            for(int n=0;n<4;n++){
                int idx=f->PointNo[n];
                if(idx<0 || idx>=next_object_point)return 0;
                x+=game_object_points[idx].X;z+=game_object_points[idx].Z;
            }
            int k=nearby_street(city_index(o->MapX+x/4,o->MapZ+z/4));
            if(k)return k;
        }
    }
    return 0;
}
enum { STREET_FIRE_LIMIT=32, STREET_SCORCH=50 };
static void light_street(int k,int depth){
    if(!k || !street_open(k) || street[k].fire || env_live>=STREET_FIRE_LIMIT)return;
    Street *s=street+k;
    s->fire=env_tick;s->depth=depth;s->embers=0;env_live++;
    if(depth)env_spread++;
    if(depth && s->charge){
        s->burst=s->rubble=env_tick;env_bursts++;
    }
    s->charge=0;
}
static void wing_clear(void);
static void clear_cover(void);
static void reset_civilians(void);
static void civil_turn(void);
static void civil_report(void);
static void civil_fixture(void);
static void civil_stride(struct Thing *,int *,int *);
static void civil_group_stride(struct Thing *,int *,int *);
static void reset_city(void){
    clear_cover();
    wing_clear();
    clear_debris();
    memset(street,0,sizeof street);memset(sites,0,sizeof sites);
    env_tick=env_spread=env_bursts=env_steps=env_slow=env_live=0;
    env_map=current_map;env_mission=ingame.CurrentMission;
    reset_civilians();
    env_weather=env_mission>=0 && env_mission<MISSIONS_MAX_COUNT?
        mission_list[env_mission].Atmosphere>>4:0;
}
static int burn_time(void){
    return env_weather==MWeathr_Rainy?48:env_weather==MWeathr_Snowy?60:92;
}
// Keep the timestamp for 50 turns after burnout to draw the scorch mark
// and suppress immediate reignition. Only live flames obstruct a route.
static int street_burning(int k){
    return street[k].fire && env_tick-street[k].fire<(unsigned)burn_time();
}
static int street_walkable(int k){
    return street_open(k) && !street_burning(k);
}
#include "city_fire.inc"
#include "street_fall_step.inc"
static void plan_street_falls(int first);
static void room_city_step(void);
static void room_new_site(int);
static void room_site_hit(int,int,int);
static void test_london_passages(void);
static void test_fire_detours(int k);
static void test_debris_detours(int k);
static void test_fire_spread_routes(void);
static int street_fire_path(int from,int to);
static int street_fire_path_at(int from,int to,unsigned tick);
static int street_neighbour(int k,int n){
    return street_open(n) && abs(game_my_big_map[n].Alt-game_my_big_map[k].Alt)<=24;
}
#include "street_forecast.inc"
// Hidden London regression. Check each eligible pair once in both directions
// without lighting a cell, moving a character or changing collision vectors.
static void test_street_paths(void){
    int clear=0,blocked=0,asymmetric=0;
    for(int k=129;k<127*128;k++){
        if(!street_open(k))continue;
        for(int i=0;i<2;i++){
            int n=k+(i?128:1);
            if(!street_neighbour(k,n))continue;
            int pass=street_fire_path(k,n);
            if(pass)clear++;else blocked++;
            asymmetric+=pass!=street_fire_path(n,k);
        }
    }
    fprintf(stderr,"GL street paths clear=%d blocked=%d asymmetric=%d\n",clear,blocked,asymmetric);
}
static void street_fires_step(void);
static void city_step(void){
    if(!env_tick || env_map!=current_map || env_mission!=ingame.CurrentMission || gameturn<env_turn)reset_city();
    if(env_tick && gameturn==env_turn)return;
    env_turn=gameturn;env_tick++;
    if(env_tick==3)test_london_passages();
    int first_arrival=arrival_count;
    apply_impacts();
    env_gust=street_gust(env_tick);
    for(int i=1;i<THINGS_LIMIT;i++){
        struct Thing *t=things+i;Site *v=sites+i;
        int type=t->Type;
        if(v->type==TT_BUILDING && (type==TT_UNKN55 || (type==TT_BUILDING && (t->Flag&TngF_Destroyed)))){
            int k=v->site?v->site:nearby_street(city_index(t->X>>8,t->Z>>8));
            if(k){
                street[k].rubble=street[k].burst=env_tick;
                building_fire(i,k,0);
            }
            city_collapse(i);
            flee_from(t->X>>8,t->Z>>8,1300,i);
        }
        if((type!=TT_BUILDING && type!=TT_VEHICLE) || (t->Flag&TngF_Destroyed)){
            v->type=0;continue;
        }
        int car=type==TT_VEHICLE;
        int key=car?t->U.UVehicle.UniqueID:t->U.UObject.Object;
        if(v->type!=type || v->key!=key){
            *v=(Site){type,key,car?t->U.UVehicle.MaxHealth:t->Health,t->Health,car?0:utility_site(t)};
            wall_stress[i]=(WallStress){0};
            room_new_site(i);
            city_blocks[i]=car?(Envelope){0}:measure_block(t);
            fire_links[i]=(FireLink){0};fuel[i].start=0;
            if(v->site)street[v->site].charge=1;
        }
        if(car)v->site=city_index(t->X>>8,t->Z>>8);
        int h=t->Health;
        if(h<v->hp && v->peak>0){
            if(!car)room_site_hit(i,h,v->peak);
            int k=v->site;
            if(!k && !car)k=nearby_street(city_index(t->X>>8,t->Z>>8));
            if(k && car && h*100<=v->peak*27)light_street(k,0);
            if(k && !car && h*100<=v->peak*46)building_fire(i,k,0);
            if(k && !car && h*100<=v->peak*65)street[k].rubble=env_tick;
        }
        v->peak=SDL_max(v->peak,h);v->hp=h;
    }
    // A burning utility frontage can transmit a street fire into its block.
    for(int id=1;id<THINGS_LIMIT;id++){
        int k=sites[id].site;
        if(sites[id].type==TT_BUILDING && k && street[k].fire && !fire_links[id].start &&
           env_tick-street[k].fire==6)building_fire(id,k,street[k].depth);
    }
    plan_street_falls(first_arrival);
    step_falls();
    fallen_step();
    room_city_step();
    spread_buildings();
    for(int id=1;id<THINGS_LIMIT;id++){
        if(sites[id].type==TT_BUILDING)heat_structure(id);
        if(sites[id].type==TT_VEHICLE)heat_car(id);
    }
    if(env_test && env_tick==8){
        test_street_paths();
        // Isolated fixture on a London street. Never modify a Thing or the map.
        int k=nearby_street(city_index(18366,15719));
        if(k){
            street[k].rubble=env_tick;
            for(int j=-1;j<=1;j++)for(int l=-1;l<=1;l++)street[k+128*j+l].charge=1;
            test_debris_detours(k);
            light_street(k,0);
            test_fire_detours(k);
        }
    }
    street_fires_step();
    if(frontage_test==7)civil_fixture();
    civil_turn();
    if(frontage_test==7)civil_report();
    if(env_test && env_tick==20)test_fire_spread_routes();
}
static void street_fires_step(void){
    for(int k=129;k<127*128;k++){
        Street *s=street+k;
        if(s->rubble && env_tick-s->rubble>420)s->rubble=0;
        if(s->burst && env_tick-s->burst>=20)s->burst=0;
        if(!s->fire)continue;
        int age=env_tick-s->fire;
        if(age>=burn_time()+STREET_SCORCH){s->fire=0;continue;}
        if(age==burn_time())env_live--;
        if(env_test && s->fire==8 && !s->depth && (age==burn_time()-1 || age==burn_time()))
            fprintf(stderr,"GL street cooling tick=%u age=%d burning=%d walkable=%d rubble=%d\n",
                env_tick,age,street_burning(k),street_walkable(k),!!s->rubble);
        if(age!=FIRE_HORIZON)continue;
        int next[2],count=street_targets(k,env_gust,0,NULL,0,next);
        for(int j=0;j<count;j++)light_street(next[j],s->depth+1);
    }
}
static int city_allowed(void){
    return env_on && !in_network_game && pktrec_mode==PktR_NONE &&
        ingame.DisplayMode==DpM_ENGINEPLY && execute_commands &&
        (ingame.Flags&TngF_ProgressAction) && game_my_big_map && things;
}
static void cyber_step(void);
static void stationary_defenders(void);
static void navigation_step(void);
static void defensive_stride(struct Thing *,int *,int *);
extern void __real_process_things(void);
void __wrap_process_things(void){
    int simulate=city_allowed() && !((ingame.Flags&GamF_Unkn0004) && (gameturn&15));
    if(simulate){city_step();navigation_step();}
    cyber_step();
    __real_process_things();
    if(simulate)stationary_defenders();
}
// Both movement paths have already chosen a direction. Apply the surface
// once to the temporary vector before the same native collision check.
static void street_stride(struct Thing *t,int *dx,int *dz){
    if(!*dx && !*dz)return;
    env_steps++;
    avoid_debris(t,dx,dz);
    int k=city_index(t->X>>8,t->Z>>8);
    if(!k || !street[k].rubble)return;
    *dx=*dx*3/4;*dz=*dz*3/4;env_slow++;
}
void city_stride(struct Thing *t,int *dx,int *dz){
    if(!city_allowed() || !env_tick || t->U.UPerson.OnFace || (t->Flag&TngF_InVehicle))return;
    defensive_stride(t,dx,dz);
    if(t->Flag&TngF_DangerFlee)civil_stride(t,dx,dz);
    else if(t->State==PerSt_WANDER)civil_group_stride(t,dx,dz);
    street_stride(t,dx,dz);
}
