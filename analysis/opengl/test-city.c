// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include "renderer.c"
#include "sound.h"
#include "ssampply.h"
static struct Thing pool[THINGS_LIMIT];
struct Thing *things=pool;
static struct MyMapElement test_map[128*128];
struct MyMapElement *game_my_big_map=test_map;
static struct ColVect obstacles[3];
static struct ColVectList links[3];
struct ColVect *game_col_vects=obstacles;
struct ColVectList *game_col_vects_list=links;
ushort next_col_vect=3,next_vects_list=3;
ushort current_map;
__typeof__(render_anim_turn) render_anim_turn;
int alt_at_point(short x,short z){return 0;}
TbBool floor_texture_is_fluid(ushort t){return 0;}
void play_dist_sample(struct Thing *p,ushort s,ushort v,ushort a,int h,int l,ubyte t){}
void init_mech_explode(struct Thing *t){assert(0);}
static int crashes;
void start_crashing(struct Thing *t){assert(t==pool+5);crashes++;}
TbBool person_is_basic_civilian(struct Thing *t,TbBool disguise){return t->SubType==SubTT_PERS_BRIEFCASE_M;}
void make_peep_flee(int dx,int dz,struct Thing *t){
    assert(t==pool+6 && dx>0);t->Flag|=TngF_DangerFlee;
}
// Use the exact native health/armour code compiled for the port.
#include "vehicle-contact.inc"
#include "test-street.inc"
int main(void){
    combat_on=motion_on=1;
    render_anim_turn=10240;
    env_tick=40;
    struct Thing *agent=pool+4,*car=pool+5;
    *agent=(struct Thing){.ThingOffset=4,.Type=TT_PERSON,.SubType=SubTT_PERS_AGENT,
                         .X=1200*256,.Z=1100*256,.Health=100};
    agent->U.UPerson.UniqueID=21;
    *car=(struct Thing){.ThingOffset=5,.Type=TT_VEHICLE,.SubType=SubTT_VEH_GROUND,
                       .X=1210*256,.Z=1100*256,.Health=80};
    car->U.UVehicle.UniqueID=31;
    wrecks[0]=(Wreck){.born=1,.count=2,.owner=7,.chip={{1100,1100,0,40},{1100,1100,0,41}}};
    city_stats.groups=1;
    fallen_step();assert(car->Health==80 && !flinch[4].stamp);
    env_tick++;fallen_step();
    int hp=car->Health;
    assert(hp<80 && hp>0 && car->U.UVehicle.RecoilTimer==5);
    assert(flinch[4].stamp==render_anim_turn && flinch[4].uid==21 && agent->Health==100);
    env_tick++;fallen_step();
    assert(car->Health==hp && city_stats.cars==1 && city_stats.agents==1);
    printf("PASS vehicle 80 -> %d, agent flinch, no duplicate impact\n",hp);
    env_tick+=15;car->Health=3;
    fragment_contact(wrecks[0].chip[0],7);assert(car->Health==1);
    env_tick+=15;car->Health=80;car->Y=200*32;agent->Flag=TngF_InVehicle;
    fragment_contact(wrecks[0].chip[0],7);
    assert(car->Health==80 && city_stats.agents==2);
    agent->Flag=0;
    int dx=-240*256,dz=0;
    avoid_debris(agent,&dx,&dz);
    assert(dx<0 && dx>=-52*256 && dz==0);
    dx=240*256;avoid_debris(agent,&dx,&dz);assert(dx==240*256);
    agent->X=1110*256;dx=55*256;avoid_debris(agent,&dx,&dz);assert(dx==55*256);
    float x=150,z=7;
    assert(deflect(-80,15,40,&x,&z) && z>7 && x<150);
    env_tick=421;fallen_step();assert(city_stats.groups==0);
    puts("PASS swept blocking, sliding, escape and expiry");
    for(int id=1;id<=4;id++){
        city_blocks[id]=(Envelope){1000+500*(id-1),1500,100,100,500,2};
        sites[id].type=TT_BUILDING;
    }
    env_tick=500;building_fire(1,city_index(1100,1500),0);
    env_tick+=17;spread_buildings();assert(!fire_links[2].start);
    env_tick++;spread_buildings();assert(fire_links[2].depth==1 && !fire_links[3].start);
    env_tick+=18;spread_buildings();assert(fire_links[3].depth==2);
    env_tick+=18;spread_buildings();assert(!fire_links[4].start && city_stats.links==2);
    clear_debris();memset(street,0,sizeof street);env_live=0;
    city_blocks[1]=(Envelope){1000,1500,100,100,500,2};
    city_blocks[2]=(Envelope){1500,1500,100,100,500,2};
    env_weather=MWeathr_Rainy;
    building_fire(1,city_index(1100,1500),0);env_tick+=18;
    spread_buildings();assert(!fire_links[2].start);
    env_weather=0;
    test_map[city_index(1240,1500)].ColHead=1;
    links[1]=(struct ColVectList){1,0,9};
    obstacles[1]=(struct ColVect){.X1=1240,.Z1=1400,.X2=1240,.Z2=1600};
    spread_buildings();assert(!fire_links[2].start);
    puts("PASS two generations, rain cutoff and intervening wall");
    Ruin falling={.box={1000,1450,100,100,450,2},.seed=17};
    plan_topple(&falling,3,NULL);
    PanelPoint from=ruin_piece(&falling,0,3,0),dir=throw_axis(&falling,0,3);
    float run=throw_run(&falling,0,3,mix_citizen(20));
    falling.reach[0][3]=run*sweep_piece(from,dir.x*run,dir.z*run,-32*dir.z,32*dir.x,1);
    PanelPoint stop=ruin_piece(&falling,0,3,1);
    assert(stop.x>from.x && stop.x<1240 && stop.z>from.z && falling.reach[0][3]<run);
    puts("PASS diagonal debris stops at the wall");

    memset(test_map,0,sizeof test_map);
    int k=city_index(1100,1500);
    pool[1]=(struct Thing){.Type=TT_BUILDING,.SubType=SubTT_BLD_STANDARD,.Health=45};
    sites[1].peak=100;
    env_tick=fire_links[1].start;
    for(int i=0;i<55;i++,env_tick++)heat_structure(1);
    assert(!hazard.failed && fire_links[1].heat[1]==47);
    env_weather=MWeathr_Rainy;
    heat_structure(1);
    assert(!hazard.failed && fire_links[1].heat[0]==55);
    env_weather=0;
    pool[1].Health=100;heat_structure(1);assert(!hazard.failed);
    pool[1].Health=45;env_tick++;
    heat_structure(1);heat_structure(1);
    assert(hazard.failed==1 && pool[1].Flag&TngF_Unkn00040000);
    Ruin hot={.box.levels=6,.seed=17},cold=hot;
    plan_floors(&cold,3,NULL);plan_floors(&hot,3,fire_links[1].heat);
    assert(hot.release[5][3]<cold.release[5][3] && hot.release[0][0]==38);
    puts("PASS two heated floors, native collapse requested once, earlier failure under heat");
    car->X=1100*256;car->Z=1500*256;car->Y=0;car->Health=20;
    sites[5]=(Site){TT_VEHICLE,31,100,20,k};
    pool[6]=(struct Thing){.Type=TT_PERSON,.SubType=SubTT_PERS_BRIEFCASE_M,
                            .X=1200*256,.Z=1500*256,.Health=100};
    pool[7]=pool[6];pool[7].Flag=TngF_InVehicle;
    car->Health=28;heat_car(5);assert(!fuel[5].start);
    car->Health=20;heat_car(5);env_tick+=6;sites[5].site=0;heat_car(5);assert(!fuel[5].start);
    sites[5].site=k;heat_car(5);env_tick+=23;heat_car(5);assert(!crashes);
    env_tick++;heat_car(5);heat_car(5);
    assert(crashes==1 && car->Health==0 && hazard.exploded==1 && hazard.fled==1);
    puts("PASS interrupted heating, secondary car destruction, civilian escape, passenger excluded");

    clear_debris();clear_flights();memset(street,0,sizeof street);env_live=0;
    env_tick=1000;
    Wing suite={.body={.box={3000,3500,400,400,600,2},.solo=4,.fire.born=920}};
    Ruin *r=&suite.body;
    // Cabinet adjacent to a service pipe, then a desk.
    while(fixture_kind(r,0)!=2 || fixture_kind(r,1)!=3 || fixture_kind(r,2)!=0)r->seed++;
    ignite_room(r,0,room_age(&suite),0);
    for(int tick=0;tick<=32;tick++,env_tick++)room_chain(&suite,1);
    assert(incident.lit==3 && incident.spread==2 && incident.bursts==2);
    assert(r->fire.depth[2]==2 && !r->fire.lit[3] && incident.launched==2);
    assert(!launch_furniture(r,1,0));
    puts("PASS cabinet -> pipe -> desk, bounded spread and single ejection");
    Furniture *item=flights;
    PanelPoint end=flight_point(item,1);
    assert(fabsf(end.x-item->to.x)<1 && fabsf(end.y-item->to.y)<1);
    car->Flag=0;car->Health=80;
    agent->X=car->X=pool[6].X=(int)(end.x+45)*256;
    agent->Z=car->Z=pool[6].Z=(int)end.z*256;
    pool[6].Flag=0;
    *r=(Ruin){0}; // Destruction of the source must not cancel an in-flight item.
    env_tick=item->born+item->duration-1;
    furniture_step();assert(car->Health==80 && incident.hits==0);
    env_tick++;furniture_step();furniture_step();
    assert(car->Health<80 && city_stats.cars==1 && city_stats.agents==1 && hazard.fled==1);
    assert(incident.hits==1 && incident.street==1 && agent->Health==100);
    dx=100*256;dz=0;avoid_debris(agent,&dx,&dz);assert(dx==45*256);
    printf("PASS single landing after collapse, car 80 -> %d, agent stagger and civilian escape\n",car->Health);
    env_weather=MWeathr_Rainy;env_tick+=32;
    pool[6].Flag=TngF_InVehicle;
    furniture_step();assert(incident.hits==2 && incident.street==1);
    env_tick+=181;furniture_step();assert(!item->born && !flights[1].born);
    puts("PASS rain blocks street ignition and expired objects are released");

    // A pipe at a corner cannot throw a missing desk or jump to the next facade.
    clear_flights();
    *r=(Ruin){.box={3000,3500,400,400,600,2},.solo=4,.fire.born=env_tick-80};
    while(fixture_kind(r,2)!=3)r->seed++;
    r->fire.ejected[1]=1;
    ignite_room(r,2,room_age(&suite),0);
    env_tick+=12;room_chain(&suite,1);
    assert(incident.bursts==1 && !incident.launched && room_flashes[0].born==env_tick);
    ignite_room(r,1,room_age(&suite),2);
    env_tick+=4;room_chain(&suite,1);
    assert(r->fire.lit[8]==env_tick && !r->fire.lit[3] && r->fire.depth[8]==1);
    puts("PASS independent pipe flash and vertical duct without facade wrap");

    // Same falling bay, same impact. Only the pre-existing lower damage differs.
    unsigned seed=0;
    for(int weakened=0;weakened<2;weakened++){
        clear_flights();
        *r=(Ruin){.box={3000,3500,400,400,900,3},.solo=4,.seed=seed};
        while(deck_limit(r,6)<100 || deck_limit(r,12)>90)r->seed++;
        seed=r->seed;
        r->fire.stress[6]=weakened?30:0;
        r->fire.lit[12]=env_tick;
        unsigned limit=deck_limit(r,12);
        for(unsigned n=0;n<limit;n++,env_tick++){
            deck_step(r);
            assert(!r->fire.failed[6] && !r->fire.failed[13]);
        }
        assert(slabs.broken==1 && !slabs.landed);
        float start=deck_drop(r,12,.5f);
        while(env_tick<r->fire.failed[12]+DECK_TILT){deck_step(r);env_tick++;}
        assert(deck_drop(r,12,.5f)>start && fabsf(deck_drop(r,12,0)-deck_drop(r,12,1))>.3f);
        while(env_tick<=r->fire.failed[12]+DECK_IMPACT){deck_step(r);env_tick++;}
        assert(slabs.landed==1 && !r->fire.failed[6] && r->fire.load[6]);
        for(int n=0;n<40;n++,env_tick++)deck_step(r);
        assert(slabs.chain==weakened && slabs.held==!weakened);
        assert(slabs.landed==1+weakened && !r->fire.failed[0]);
        assert((deck_drop(r,12,.5f)>1.5f)==weakened);
    }
    puts("PASS progressive tilt, load transfer, surviving support and delayed cascade");

    // A single impact is visible from two walls. One receives less load
    // because it is farther away. A third is behind the static map edge.
    clear_debris();
    memset(sites,0,sizeof sites);
    memset(pool,0,sizeof pool);
    test_map[city_index(1240,1500)].ColHead=1;
    links[1]=(struct ColVectList){1,0,9};
    obstacles[1]=(struct ColVect){.X1=1240,.Z1=1400,.X2=1240,.Z2=1600};
    for(int id=1;id<=5;id++){
        pool[id]=(struct Thing){.Type=TT_BUILDING,.Health=1000,.SubType=SubTT_BLD_STANDARD};
        pool[id].U.UObject.Object=id;
        sites[id]=(Site){TT_BUILDING,id,1000,1000,0};
        city_blocks[id]=(Envelope){1000,1500,100,100,500,2};
    }
    city_blocks[2].x=1500;
    city_blocks[3].z=1820;
    city_blocks[4].z=2300;
    city_blocks[5].z=1100;
    wrecks[0]=(Wreck){.born=env_tick-47,.first=47,.owner=1,.count=2,.levels=2,.hot=1,
        .chip={{1000,1500,0,47},{1000,1500,0,48}}};
    fallen_step();
    assert(shock.scheduled==3 && shock.stopped==1);
    pool[5].U.UObject.Object=99;
    env_tick++;apply_impacts();fallen_step();
    assert(shock.hits==0 && shock.scheduled==3);
    env_tick++;apply_impacts();apply_impacts();
    assert(shock.hits==1 && pool[3].Health<1000 && pool[4].Health==1000);
    env_tick+=8;apply_impacts();
    assert(arrival_count==2 && arrivals[0].strike.id==3 && arrivals[1].strike.id==4);
    assert(arrivals[0].strike.hot && arrivals[0].strike.point.z==1720);
    assert(arrivals[0].strike.point.x==1000 && arrivals[0].strike.point.y==150);
    assert(shock.hits==2 && pool[3].Health<pool[4].Health && pool[4].Health<1000);
    assert(pool[1].Health==1000 && pool[2].Health==1000 && pool[5].Health==1000);
    printf("PASS near %d, far %d, blocked and reused slot intact, no duplicate pressure damage\n",
           pool[3].Health,pool[4].Health);
    pool[3].Health=3;
    plan_impacts(2,1,(PanelPoint){1000,0,1500},1000);
    env_tick+=10;apply_impacts();assert(pool[3].Health==1);
    assert(arrival_count>2 && !arrivals[2].strike.hot);
    clear_debris();assert(!shock.hits && !wall_impulses[2].count && !arrival_count);
    puts("PASS hot and cold wall coordinates, no arrival behind cover, mission reset");
    puts("PASS secondary pressure cannot destroy a mission building");
    pool[3].Health=700;
    for(int i=0;i<3;i++){
        env_tick+=i==2?49:12;
        wall_impulses[0]=(ImpactQueue){.count=1,.wall={{.id=3,.key=3,.loss=40,.due=env_tick}}};
        apply_impacts();
        assert(pool[3].Health==(i==0?660:i==1?600:560));
    }
    clear_debris();assert(!wall_stress[3].turn);
    puts("PASS repeated structural shock, stress expiry and reset");
    test_street_falls();
    test_street_fire();
    test_street_burnout();
    test_street_smoke();
}
