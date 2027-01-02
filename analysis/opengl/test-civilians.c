// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include "renderer.c"
#include "bfmath.h"
static struct Thing pool[THINGS_LIMIT];
struct Thing *things=pool;
static struct MyMapElement test_map[128*128];
struct MyMapElement *game_my_big_map=test_map;
static struct ColVect obstacles[16];
static struct ColVectList links[16];
struct ColVect *game_col_vects=obstacles;
struct ColVectList *game_col_vects_list=links;
ushort next_col_vect=16,next_vects_list=16,current_map;
struct Mission mission_list[MISSIONS_MAX_COUNT];
int alt_at_point(short x,short z){return 0;}
TbBool floor_texture_is_fluid(ushort t){return t==1;}
void change_person_angle(struct Thing *t,ubyte angle){t->U.UPerson.Angle=angle;}
static int runs;
void set_person_animmode_run(struct Thing *t){runs++;}
#include "native-flight.inc"
#include "test-civilian-objectives.inc"
#include "test-civilian-escape.inc"
static void clean_street(void){
    memset(pool,0,sizeof pool);
    memset(street,0,sizeof street);
    memset(test_map,0,sizeof test_map);
    memset(obstacles,0,sizeof obstacles);
    memset(links,0,sizeof links);
    env_mission=1;env_tick=120;env_live=0;env_weather=MWeathr_Sunny;
    watch_plan.tick=0;gap_count=0;hazard.fled=0;runs=0;
    reset_civilians();
}
static struct Thing *passer(int id,int x,int z){
    struct Thing *t=pool+id;
    *t=(struct Thing){.ThingOffset=id,.Type=TT_PERSON,.SubType=SubTT_PERS_BRIEFCASE_M,
        .Health=70,.X=x<<8,.Z=z<<8,.Radius=28,.State=PerSt_WANDER};
    t->U.UPerson.UniqueID=30+id;
    return t;
}
#include "test-civilian-loss.inc"
#include "test-civilian-meet.inc"
#include "test-civilian-groups.inc"
#include "test-civilian-aid.inc"
#include "test-civilian-memory.inc"
static void test_witnesses(void){
    clean_street();
    struct Thing *a=passer(2,8192,8192);
    passer(3,8352,8192);passer(4,8464,8192);passer(5,8520,8192);
    passer(6,8736,8192);
    flee_from(8000,8192,220,1);
    assert(runs==1 && a->U.UPerson.RecoilTimer==50 && a->U.UPerson.Mood==-64);
    assert(a->U.UPerson.RecoilDir==(LbArcTanAngle(384,0)>>3));
    for(int tick=1;tick<=10;tick++){
        env_tick++;civil_turn();
        assert(runs==(tick<4?1:3));
    }
    assert(civil_stats.starts[CIV_WITNESS]==2 && civil_running==3);
    assert(civil_flights[3].running && civil_flights[4].running);
    assert(!civil_flights[5].running && !civil_flights[6].running);
    assert(civil_flights[3].x==8000 && civil_flights[3].z==8192);
    puts("PASS civil panic two nearest witnesses after four turns, no relay from indirect witnesses");
    clean_street();
    a=passer(2,8192,8192);
    passer(3,8448,8192);
    obstacles[1]=(struct ColVect){.X1=8330,.X2=8330,.Z1=7900,.Z2=8450};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    test_map[city_index(8330,8192)].ColHead=1;
    flee_from(8000,8192,600,0);
    assert(runs==1);
    env_tick+=4;civil_turn();assert(runs==1);
    a->Flag&=~TngF_DangerFlee;
    env_tick++;civil_turn();
    assert(!civil_running && !civil_available(2));
    env_tick=199;assert(!civil_available(2));
    env_tick++;assert(civil_available(2));
    puts("PASS civil wall shields direct and delayed alarms, native recovery and 80-turn cooldown");
}
static void test_shot_witness(void){
    clean_street();
    struct Thing *t=passer(2,8192,8312);
    passer(3,8192,8416);passer(4,9120,8192);
    civil_shot(7680,8,8192,7680,8,8192);
    assert(!civil_pending);
    civil_shot(7680,40,8192,8704,40,8192);
    civil_turn();assert(!runs && !civil_pending);
    civil_shot(7680,8,8192,8704,8,8192);
    assert(!runs && civil_pending==1);
    env_tick++;civil_turn();
    assert(runs==1 && civil_stats.starts[CIV_SHOT]==1 && civil_flights[2].running);
    assert(civil_flights[2].x==8192 && civil_flights[2].z==8192);
    assert(t->U.UPerson.RecoilDir==(LbArcTanAngle(0,-384)>>3));
    t->U.UPerson.RecoilTimer=32;
    for(int n=0;n<40;n++)civil_shot(7680,8,8192,8704,8,8192);
    assert(civil_pending==CIV_SHOTS);
    env_tick++;civil_turn();
    assert(!civil_pending && runs==1 && t->U.UPerson.RecoilTimer==32);
    clean_street();
    passer(2,8192,8312);
    obstacles[1]=(struct ColVect){.X1=7900,.X2=8400,.Z1=8256,.Z2=8256};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    test_map[city_index(8192,8256)].ColHead=1;
    civil_shot(7680,8,8192,8704,8,8192);env_tick++;civil_turn();
    assert(!runs);
    puts("PASS civil shots nearest point, altitude, wall, endpoint, 224-unit limit and bursts leave timer unchanged");
}
static void test_fire_flight(void){
    clean_street();
    int k=city_index(8320,8320);
    struct Thing *t=passer(2,8320,8320);
    light_street(k,0);civil_turn();
    assert(runs==1 && civil_stats.starts[CIV_FIRE]==1 && civil_flights[2].running);
    int x=20*256,z=0;
    civil_stride(t,&x,&z);assert(x==20*256 && !z);
    t->X=8460*256;x=-32*256;
    civil_stride(t,&x,&z);assert(!x && !z && civil_flights[2].blocked);
    t->U.UPerson.RecoilTimer=38;
    env_tick++;civil_turn();
    assert(!civil_flights[2].blocked && t->U.UPerson.RecoilTimer==38 && runs==1);
    assert(t->U.UPerson.RecoilDir==(LbArcTanAngle(384,0)>>3));
    t->Flag|=TngF_Persuaded;env_tick++;civil_turn();
    assert(!civil_running && civil_stats.finished==1);
    t=passer(2,8320,8320);t->U.UPerson.UniqueID++;
    env_tick++;civil_turn();assert(runs==2 && civil_running==1);
    reset_civilians();assert(!civil_running && !civil_pending && !civil_flights[2].born);
    clean_street();
    passer(2,8320,8320);
    street[k].fire=env_tick-burn_time();env_live=1;
    civil_turn();assert(!runs);
    puts("PASS civil fire escape, blocked re-entry, reorientation, persuasion, slot reuse, reset and cold smoke");
}
static void test_exclusions(void){
    clean_street();
    struct Thing *t=passer(2,8320,8320);
    struct Thing saved=*t;
    unsigned flags[]={TngF_PlayerAgent,TngF_SelectedAgent,TngF_Persuaded,TngF_WepRecoil,
        TngF_StationrSht,TngF_InVehicle,TngF_DangerFlee,TngF_Destroyed,TngF_PersKeepPost};
    for(unsigned i=0;i<SDL_arraysize(flags);i++){t->Flag=flags[i];assert(!civil_available(2));}
    *t=saved;t->Flag2=TgF2_KnockedOut;assert(!civil_available(2));
    t->Flag2=TgF2_IgnoreEnemies;assert(!civil_available(2));
    t->Flag2=TgF2_ExistsOffMap;assert(!civil_available(2));
    t->Flag2=TgF2_AlteredSubType;t->U.UPerson.OldSubType=SubTT_PERS_AGENT;assert(!civil_available(2));
    *t=saved;t->State=PerSt_PERSON_BURNING;assert(!civil_available(2));
    *t=saved;t->U.UPerson.OnFace=1;assert(!civil_available(2));
    *t=saved;t->Health=0;assert(!civil_available(2));
    *t=saved;assert(civil_available(2));
    puts("PASS civil exclusions player, vehicle, native flight, persuasion, combat, scripted, disguise, off-map and casualties");
}
static void test_priority(void){
    clean_street();
    struct Thing *a=passer(2,8512,8320);
    struct Thing *b=passer(3,8520,8360);
    struct Thing *c=passer(4,8510,8380);
    a->SubState=PCmd_WAND_TIME;
    a->U.UPerson.ComHead=12;a->U.UPerson.ComCur=24;
    civil_protect_person(3);
    c->SubState=PCmd_WAND_OBJV;c->U.UPerson.ComCur=1;
    light_street(city_index(8320,8320),0);
    civil_shot(8690,8,8192,8690,8,8460);
    civil_turn();
    assert(runs==1 && civil_flights[2].cause==CIV_FIRE && !civil_pending);
    assert(a->U.UPerson.ComHead==12 && a->U.UPerson.ComCur==24);
    env_tick+=4;civil_turn();
    assert(runs==1 && !(b->Flag&TngF_DangerFlee) && !(c->Flag&TngF_DangerFlee));
    a->SubState=PCmd_WAND_OBJV;
    env_tick++;civil_turn();
    assert(!civil_running && a->U.UPerson.ComCur==24);
    puts("PASS civil fire before shots, protected witnesses, command preservation and handover");
}
int main(void){
    clean_street();
    test_civil_objectives();
    test_civil_exits();
    test_exclusions();
    test_witnesses();
    test_shot_witness();
    test_fire_flight();
    test_priority();
    test_civil_aid();
    test_memory();
    test_memory_walk();
    test_hesitation();
    test_civil_loss();
    test_civil_meet();
    test_company();
    test_party_alarm();
    test_party_reunion();
    return 0;
}
