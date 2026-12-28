// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include "renderer.c"
static struct Thing pool[THINGS_LIMIT];
struct Thing *things=pool;
static struct MyMapElement test_map[128*128];
struct MyMapElement *game_my_big_map=test_map;
static struct ColVect test_edges[3];
static struct ColVectList links[3];
struct ColVect *game_col_vects=test_edges;
struct ColVectList *game_col_vects_list=links;
ushort next_col_vect=3,next_vects_list=3;
__typeof__(render_anim_turn) render_anim_turn;
__typeof__(next_object_face4) next_object_face4;
__typeof__(game_object_faces4) game_object_faces4;
struct InGame ingame;
struct Mission mission_list[MISSIONS_MAX_COUNT];
struct AgentInfo cryo_agents;
struct LoginControl login_control[4];
PlayerInfo players[PLAYERS_LIMIT];
PlayerIdx local_player_no;
ubyte execute_commands,in_network_game,pktrec_mode;
static int slope_fixture;
int alt_at_point(short x,short z){
    if(slope_fixture==1)return ((x-400)/4+(z-400)/8)*32;
    if(slope_fixture==2)return x>=410?80*32:0;
    return 0;
}
TbBool floor_texture_is_fluid(ushort t){return 0;}
TbBool groups_have_truce(short a,short b){return a==4 || b==4;}
TbBool groups_have_kill_on_sight(short a,short b){return a==2;}
TbBool person_is_dead_or_dying(ThingIdx id){return 0;}
TbBool person_has_weapon_target_within_range(struct Thing *p,ThingIdx id){return 1;}
// Only the line primitive is substituted for this axis-aligned fixture.
short word_1AA38E,word_1AA390,word_1AA392,word_1AA394;
ubyte debug_hud_collision;
void draw_mapcoord_line_at_ground(int x,int y,int z,int w,TbPixel c){}
void draw_mark_over_tile_with_number(short x,short y,sbyte n,int num){}
TbBool two4_line_intersection(int a,int b,int c,int d,int x,int z,int ex,int ez){
    assert(b==d && ex==x);
    return x>=a && x<=c && z<b && ez>=b;
}
#include "tactical-collision.inc"
// Exercise the actual GL tile scan on an empty cell, a contact and a
// non-blocking occupant. Only coincident positions are used for collisions.
static short occupant;
short bad_mapwho_tl_x,bad_mapwho_tl_z;
struct SimpleThing *sthings;
short static_radii[1];
short get_mapwho_thing_index(short x,short z){return occupant;}
u32 map_distance_deltas_fast(int x,int y,int z){return abs(x)+abs(y)+abs(z);}
void should_i_get_item(struct Thing *t,struct SimpleThing *item){assert(0);}
TbBool can_i_enter_vehicle(struct Thing *t,struct Thing *vehicle){return 0;}
#include "tactical-contact.inc"
static void test_tile_contacts(void){
    struct Thing walker={.Type=TT_PERSON,.Radius=48};
    pool[7]=(struct Thing){.ThingOffset=7,.Type=TT_PERSON,.Radius=48};
    for(int i=0;i<32;i++){
        occupant=7;
        walker.Flag=0;
        assert(check_for_other_people_on_tile(0,0,0,1,1,&walker)==7);
        occupant=0;
        assert(!check_for_other_people_on_tile(0,0,0,1,1,&walker));
        occupant=7;
        walker.Flag=TngF_PlayerAgent;
        assert(!check_for_other_people_on_tile(0,0,0,1,1,&walker));
    }
    occupant=0;pool[7]=(struct Thing){0};
    puts("PASS native tile scan clears contacts on empty and non-blocking cells");
}
static int obstruction,casts;
int bul_path_end(int x,int y,int z,int *ex,int *ey,int *ez,int radius,struct Thing *src,ubyte *status){
    casts++;
    if(z>1200){
        *status=1;*ez=1200;*ex=x;
        return -1;
    }
    *status=3;
    return obstruction?obstruction:2;
}
// Capture the vector just before the native collision solver. Neither of
// these fixtures has an enemy target that would require a change of facing.
short arctan(int dx,int dz){assert(0);return 0;}
void change_person_angle(struct Thing *t,ubyte angle){assert(0);}
static struct Thing *stride_actor;
static int stride_calls,stride_x,stride_z;
short tactical_displace(struct Thing *t,int dx,int dz){
    assert(t==stride_actor);
    stride_calls++;stride_x=dx;stride_z=dz;
    return 0;
}
static void test_rubble_stride(struct Thing *t){
    int id=t->ThingOffset,k=city_index(t->X>>8,t->Z>>8);
    assert(k && !street[k].rubble && !street[k].fire);
    unsigned last=stepped[id],steps=env_steps,slow=env_slow;
    int speed=t->Speed;
    Route saved=routes[id];
    t->Speed=18;stride_actor=t;
    int nominal_x=0,nominal_z=0;
    for(int pass=0;pass<3;pass++){
        street[k].rubble=pass==1?env_tick:0;
        int dx=18*256,dz=0;
        stepped[id]=0;routes[id]=saved;stride_calls=0;
        city_stride(t,&dx,&dz);
        assert(stepped[id]==env_tick && (dx || dz));
        if(!pass){nominal_x=dx;nominal_z=dz;}
        assert(dx==(pass==1?nominal_x*3/4:nominal_x));
        assert(dz==(pass==1?nominal_z*3/4:nominal_z));
        stationary_defenders();
        assert(!stride_calls); // The normal stride already ran this turn.
        stepped[id]=0;routes[id]=saved;
        stationary_defenders();stationary_defenders();
        assert(stride_calls==1 && stepped[id]==env_tick);
        printf("terrain actor=%d rubble=%d native=%d,%d tactical=%d,%d\n",
               id,pass==1,dx,dz,stride_x,stride_z);
        assert(stride_x==dx && stride_z==dz);
    }
    assert(env_steps==steps+6 && env_slow==slow+2);
    t->Speed=speed;stepped[id]=last;routes[id]=saved;
    env_steps=steps;env_slow=slow;stride_actor=NULL;
    puts("PASS rubble stride parity on clear, obstructed and reopened street, once per turn");
}
#include "test-navigation.inc"
int main(void){
    test_tile_contacts();
    clear_cover();
    env_on=execute_commands=1;
    env_tick=10;render_anim_turn=2560;
    ingame.DisplayMode=DpM_ENGINEPLY;ingame.Flags=TngF_ProgressAction;
    ingame.MyGroup=1;
    test_edges[1]=(struct ColVect){.X1=600,.X2=1800,.Z1=1200,.Z2=1200};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    pool[1]=(struct Thing){.Type=TT_BUILDING,.ThingOffset=1,.X=1200<<8,.Z=1500<<8};
    for(int i=2;i<=6;i++){
        struct Thing *t=pool+i;
        *t=(struct Thing){.Type=TT_PERSON,.ThingOffset=i,.X=1200<<8,.Z=1300<<8,.Radius=80,.Health=100};
        t->U.UPerson.CurrentWeapon=WEP_UZI;
        t->U.UPerson.EffectiveGroup=i==3?2:i;
        t->U.UPerson.UniqueID=i+10;
    }
    struct Thing *a=pool+2,*guard=pool+3;
    players[0].MyAgent[0]=a;
    a->Flag=TngF_PlayerAgent;a->Z=1190<<8;
    guard->PTarget=a;pool[4].PTarget=a;
    pool[6].Flag=TngF_Persuaded;pool[6].PTarget=a;
    WeakSpot *s=cover_spot(1,0,(PanelPoint){1160,105,1200});
    s->wear=100;open_gap(s,1,W_STONE,0,1);
    assert(!gap_count);
    WeakSpot high={1,0,100,{1240,260,1200}};
    open_gap(&high,1,W_STONE,0,1);assert(!gap_count);
    WeakSpot *b=cover_spot(1,0,(PanelPoint){1240,105,1200});
    guard->Flag2|=TgF2_KnockedOut;
    b->wear=100;open_gap(b,1,W_STONE,0,1);
    assert(gap_count==1 && !tactical_pass(a,1,1,0,30));
    assert(!retreats[3].start && !braces[3].strong && !tactical_trigger(guard));
    guard->Flag2&=~TgF2_KnockedOut;
    {
        unsigned saved=env_tick;
        env_tick=200;
        Retreat first={0},alternate={0},again={0};
        seek_flank(guard,gaps,&first);assert(first.go);
        int side=city_index(first.x,first.z),step=city_index(1200,1312);
        assert(side!=step);
        street[side].fire=street[step].fire=env_tick-burn_time()+1;
        seek_flank(guard,gaps,&alternate);
        assert(alternate.go && alternate.side==-first.side);
        int mx=0,mz=0;
        first.start=env_tick;
        retreat_motion(guard,&first,0,&mx,&mz);
        assert(!first.start && !mx && !mz);
        env_tick++;
        seek_flank(guard,gaps,&again);
        assert(again.go && again.side==first.side);
        again.start=env_tick;
        retreat_motion(guard,&again,0,&mx,&mz);
        assert(again.start && !mx && mz==12*256);
        street[side].fire=street[step].fire=0;
        env_tick=saved;
        puts("PASS flanking and retreat resume on the first turn without flames");
    }
    alert_gap(gaps,0,1);
    assert(!retreats[2].start && !retreats[4].start && !retreats[5].start && !retreats[6].start);
    assert(retreats[3].start && retreats[3].go && braces[3].strong && tactical_trigger(guard)<0);
    int dx=0,dz=0;
    guard->Flag2|=TgF2_KnockedOut;
    defensive_stride(guard,&dx,&dz);
    assert(!active_retreat(guard) && !dx && !dz && stepped[3]!=env_tick);
    guard->Flag2&=~TgF2_KnockedOut;
    test_rubble_stride(guard);
    defensive_stride(guard,&dx,&dz);
    assert(dz>0 && !dx);
    defensive_stride(guard,&dx,&dz);assert(!dx && !dz);
    env_tick+=6;
    assert(tactical_pass(a,1,1,0,30));
    struct MyMapElement *cell=test_map+4*128+4;
    cell->ColHead=1;
    assert(do_move_colide(a,0,15<<8,cell)==0);
    test_edges[2]=test_edges[1];
    test_edges[2].Z1=test_edges[2].Z2=1212;
    links[2]=(struct ColVectList){.Object=1,.Vect=2};
    links[1].NextColList=2;
    assert(do_move_colide(a,0,15<<8,cell)==2);
    cell->ColHead=2;links[2].NextColList=1;links[1].NextColList=0;
    assert(do_move_colide(a,0,15<<8,cell)==2);
    cell->ColHead=0;
    puts("PASS native collision scan preserves a second wall in either order");
    assert(!tactical_pass(a,2,1,0,30) && !tactical_pass(a,1,2,0,30));
    assert(!tactical_pass(a,1,1,80,10));
    a->Radius=160;assert(!tactical_pass(a,1,1,0,30));a->Radius=80;
    a->Y=90<<5;assert(!tactical_pass(a,1,1,0,30));a->Y=0;
    in_network_game=1;assert(!tactical_pass(a,1,1,0,30));in_network_game=0;
    a->Z=1210<<8;tactical_crossed(a,a->X,1190<<8);
    assert(a->Flag2&TgF2_InsideBuilding);
    a->Z=1190<<8;tactical_crossed(a,a->X,1210<<8);
    assert(!(a->Flag2&TgF2_InsideBuilding));
    puts("PASS selective movement, width, floor, delayed entry, exit, network exclusion");
    a->Z=900<<8;
    guard->Flag2|=TgF2_KnockedOut;
    assert(!tactical_trigger(guard) && !casts);
    guard->Flag2&=~TgF2_KnockedOut;
    guard->Flag2|=TgF2_ExistsOffMap;
    assert(!active_retreat(guard) && !tactical_trigger(guard) && !casts);
    guard->Flag2&=~TgF2_ExistsOffMap;
    defensive_stride(guard,&dx,&dz);assert(dx>0);
    assert(tactical_trigger(guard)==1 && casts==2);
    puts("PASS inactive guards skip breach reaction, retreat and fire until recovery");
    obstruction=5;assert(tactical_trigger(guard)==0);
    guard->PTarget=NULL;assert(!tactical_trigger(guard));
    guard->U.UPerson.UniqueID++;assert(!active_retreat(guard));
    pool[1].Flag=TngF_Destroyed;assert(!shot_gap(1,(PanelPoint){1200,100,1200}));
    clear_cover();assert(!gap_count && !retreats[3].start);
    puts("PASS hostile only, retreat, flank, unique turn, targeting, obstruction, destruction and restart");
    test_navigation();
}
