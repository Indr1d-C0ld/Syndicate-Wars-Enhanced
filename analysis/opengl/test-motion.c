// SPDX-License-Identifier: GPL-2.0-or-later
// Exercise the live pose selector without enabling the showcase or opening GL.
#include "renderer.c"
#include <assert.h>
__typeof__(render_anim_turn) render_anim_turn;
// Empty collision map for the isolated motion fixture.
struct MyMapElement *game_my_big_map;
struct ColVect *game_col_vects;
struct ColVectList *game_col_vects_list;
ushort next_col_vect,next_vects_list;
int main(void){
    struct Thing person={0};
    person.Type=TT_PERSON;person.SubType=SubTT_PERS_AGENT;
    person.ThingOffset=5;person.U.UPerson.UniqueID=31;
    person.U.UPerson.CurrentWeapon=WEP_UZI;
    person.U.UPerson.AnimMode=ANIM_PERS_Unkn06;
    person.Health=100;
    combat_on=motion_on=1;
    render_anim_turn=256;
    int w=WEP_UZI;
    assert(combat_pose(&person,2,&w)==2);
    unsigned phases=0;
    for(int i=1;i<=12;i++){
        render_anim_turn+=256;
        person.X+=32*256;
        if(i==2)fire_kick(&person);
        int pose=combat_pose(&person,2,&w);
        assert(pose/96==1+i%6);
        assert(pose==combat_pose(&person,2,&w));
        if(i==2)assert(pose%96==10);
        if(i==3)assert(pose%96==18);
        phases|=1u<<(pose/96);
    }
    assert(phases==126);
    render_anim_turn+=512;
    assert(combat_pose(&person,2,&w)==2);
    observe_health(&person,31,0,0,0);
    person.Health-=12;render_anim_turn+=256;
    observe_health(&person,31,0,0,0);
    assert(combat_pose(&person,2,&w)==674);
    render_anim_turn+=256;
    assert(combat_pose(&person,2,&w)==682);
    render_anim_turn+=512;
    assert(combat_pose(&person,2,&w)==690);
    person.U.UPerson.UniqueID=32;
    assert(combat_pose(&person,2,&w)==2);
    assert(person.Health==88);
    fall_on=1;
    person.U.UPerson.MaxHealth=100;
    agent_hit(&person,88,DMG_UZI);
    assert(!worn[5].stage);
    agent_hit(&person,100,DMG_UZI);
    assert(worn[5].stage==1 && person.Health==88);
    person.Health=65;
    agent_hit(&person,88,DMG_RAP);
    assert(worn[5].stage==2);
    person.Health=30;
    agent_hit(&person,65,DMG_BEAM);
    assert(worn[5].stage==3 && !worn[5].dead);
    person.U.UPerson.Angle=0;
    Wear pushed={.death=render_anim_turn};
    fronts[0]=(Front){.birth=render_anim_turn,.site={(person.X>>8)-100,0,person.Z>>8},.radius=500,.power=1};
    blast_direction(&person,&pushed);
    assert(pushed.lateral>.99f && fabsf(pushed.forward)<.01f);
    fronts[0]=(Front){0};
    int types[]={DMG_MINIGUN,DMG_LONGRANGE,DMG_LASER,DMG_ELSTRAND};
    for(int f=0;f<4;f++){
        person.Health=0;
        agent_hit(&person,30,types[f]);
        person.Flag=TngF_Destroyed;
        for(int step=0;step<15;step++){
            for(int angle=0;angle<8;angle++)
                assert(combat_pose(&person,angle,&w)==768+96*f+8*SDL_min(11,step)+angle);
            render_anim_turn+=256;
        }
        person.Flag=0;person.Health=100;
        if(f%2)person.U.UPerson.UniqueID++;
        assert(fall_pose(&person,0)==-1 && !worn[5].stage);
    }
    limb_on=1;
    person.Health=100;
    agent_impact(&person,100,DMG_RAP,100,-80,0);
    assert(!worn[5].stage && !worn[5].zone);
    person.Health=75;
    person.U.UPerson.Angle=0;
    for(int side=-1;side<=1;side+=2){
        agent_impact(&person,100,DMG_LASER,-side*100,-50,0);
        assert(worn[5].zone==1 && worn[5].side==side && person.Health==75);
        assert(combat_pose(&person,2,&w)==(14+(side>0))*96+2);
        for(int i=0;i<64;i++){
            render_anim_turn+=256;
            agent_impact(&person,100,DMG_MINIGUN,-side*100,0,0);
            if(worn[5].zone==2)break;
        }
        assert(worn[5].zone==2 && worn[5].side==side);
        assert(combat_pose(&person,2,&w)==(12+(side>0))*96+2);
        assert(reaction_pose(1,2,6,25,2,side)==-1);
        assert(reaction_pose(1,2,1,25,3,side)==682);
    }
    person.U.UPerson.Angle=2;
    agent_impact(&person,100,DMG_UZI,0,-70,100);
    assert(worn[5].side==1 && worn[5].zone==1);
    agent_impact(&person,100,DMG_UZI,0,0,0);
    assert(worn[5].zone==3 && !worn[5].side);
    limb_on=0;
    assert(reaction_pose(1,2,1,25,1,1)==682);
    Shape samples[]={{120,120,1,0},{124,120,1,0},{128,120,1,0}};
    shapes=samples;shape_count=1;
    int index=56+1152;
    arcs[0]=(ImpactPoint){.index=index,.zone=2};
    body_zones[index][30][30]=2;       // other arm
    body_zones[index][30][31]=128;     // sleeve
    body_zones[index][30][32]=128|2;   // wrist
    identities[0]=1<<(8+3);
    arc_point(0);assert(!arcs[0].score);
    arc_point(1);assert(arcs[0].pixel==1 && !arcs[0].metal);
    arc_point(2);assert(arcs[0].pixel==2 && arcs[0].metal);
    identities[0]=1<<8; // leg modification only
    arcs[0].score=0;arc_point(2);assert(!arcs[0].metal);
    Scrap *fragment=scraps;
    fragment->end=2;
    fragment->path[0]=(PanelPoint){3,5,7};
    fragment->path[1]=(PanelPoint){9,15,17};
    fragment->path[2]=(PanelPoint){12,0,20};
    PanelPoint mid=scrap_position(fragment,.5f);
    assert(mid.x==6 && mid.y==10 && mid.z==12);
    PanelPoint settled=scrap_position(fragment,2);
    PanelPoint later=scrap_position(fragment,999999);
    assert(settled.x==later.x && settled.y==later.y && settled.z==later.z);
    released[5].valid=1;scrap_cursor=77;
    reset_scraps();
    assert(!released[5].valid && !scrap_cursor && !scraps[0].end);
    PanelPoint impulse;
    FlashSite wave={{0,0,0},1,2};
    assert(!wave_force(wave,(PanelPoint){360,0,0},5,0,&impulse));
    assert(wave_force(wave,(PanelPoint){118,0,0},2,0,&impulse));
    assert(impulse.x>0 && impulse.z==0 && impulse.y>0);
    float push=impulse.x;
    assert(wave_force(wave,(PanelPoint){118,0,0},2,1,&impulse) && impulse.x<push);
    assert(!wave_force(wave,(PanelPoint){118,0,0},.2f,1,&impulse));
    Passage road={{0,0,0},{400,0,0},80};
    assert(passage_force(road,(PanelPoint){200,0,28},&impulse,1) && impulse.z>0);
    assert(passage_force(road,(PanelPoint){200,0,-28},&impulse,1) && impulse.z<0);
    assert(!passage_force(road,(PanelPoint){200,200,0},&impulse,1));
    assert(!passage_force(road,(PanelPoint){200,0,105},&impulse,1));
    assert(passage_force(road,(PanelPoint){200,0,105},&impulse,0));
    road.b=road.a;
    assert(!passage_force(road,road.a,&impulse,0));
    unsigned seen=0;
    for(render_anim_turn=0;render_anim_turn<10000;render_anim_turn+=64){
        int n=idle_frame(&person,3);
        assert(n%8==3 && n<128 && idle_frame(&person,3)==n);
        seen|=1u<<(n/8);
    }
    assert(seen==65535);
    heat_shot(19,31,AIM_MINI,1024);
    float cold=mechanisms[19][AIM_MINI].heat;
    heat_shot(19,31,AIM_MINI,1024);
    assert(cold>0 && mechanisms[19][AIM_MINI].heat==cold);
    heat_shot(19,31,AIM_MINI,1280);
    assert(mechanisms[19][AIM_MINI].heat>cold);
    assert(cooled(mechanisms[19][AIM_MINI].heat,50)==0);
    assert(!mechanisms[18][AIM_MINI].valid && !mechanisms[19][0].valid);
    heat_shot(19,32,AIM_MINI,1536);
    assert(mechanisms[19][AIM_MINI].heat==cold);
    memset(mechanisms,0,sizeof mechanisms);
    step_on=1;
    struct Thing live={0};
    live.Type=TT_PERSON;live.SubType=SubTT_PERS_AGENT;
    live.ThingOffset=7;live.Health=100;live.U.UPerson.UniqueID=79;
    live.U.UPerson.CurrentWeapon=WEP_UZI;
    live.U.UPerson.AnimMode=ANIM_PERS_IDLE;
    render_anim_turn=1024;
    int held=WEP_UZI;
    assert(combat_pose(&live,4,&held)==-1);
    live.Z+=16*256;render_anim_turn+=128;
    assert(combat_pose(&live,4,&held)==STEP_FIRST+320+24*8+4);
    fire_kick(&live);
    assert(combat_pose(&live,4,&held)==STEP_AIM+24*96+8+4);
    assert(combat_pose(&live,6,&held)==STEP_AIM+24*96+8+6);
    assert(gait[7].travel==16 && !gait[7].turn);
    puts("PASS live start, recoil and camera rotation at fixed time");
    const int profiles[]={WEP_UZI,WEP_MINIGUN,WEP_RAP,WEP_LONGRANGE,WEP_FLAMER,
                          WEP_LASER,WEP_BEAM,WEP_ELLASER,WEP_QDEVASTATOR};
    for(int m=0;m<9;m++){
        int id=8+m,model=held_model(profiles[m]);
        live.ThingOffset=id;live.U.UPerson.CurrentWeapon=held=0;
        render_anim_turn=10240;
        assert(combat_pose(&live,3,&held)==-1);
        live.U.UPerson.CurrentWeapon=held=profiles[m];
        for(int i=0;i<8;i++){
            render_anim_turn+=128;
            assert(combat_pose(&live,3,&held)==(i==7?aimed_stance(aim_profile(held),7,3):handle_pose(model,i,3)));
            assert(combat_pose(&live,6,&held)==(i==7?aimed_stance(aim_profile(held),7,6):handle_pose(model,i,6)));
        }
        for(int i=0;i<3;i++){
            render_anim_turn+=512;
            fire_kick(&live);
            assert(combat_pose(&live,3,&held)==aimed_stance(aim_profile(held),0,3));
        }
        render_anim_turn+=512;
        combat_pose(&live,3,&held);
        render_anim_turn+=SDL_max(1024,8*responses[m].period)-512;
        for(int i=0;i<12;i++){
            int q=STEP_FIRST+SERVICE_BASE+96*m+i*8;
            assert(combat_pose(&live,3,&held)==q+3);
            assert(combat_pose(&live,6,&held)==q+6);
            render_anim_turn+=service_period(held);
        }
        fire_kick(&live);
        assert(combat_pose(&live,3,&held)==aimed_stance(aim_profile(held),0,3));
        for(int side=-1;side<=1;side+=2){
            live.Health=82;
            agent_hit(&live,100,DMG_UZI);
            worn[id].lateral=side*.6f;
            flinch[id]=(Flinch){live.U.UPerson.UniqueID,18,render_anim_turn};
            assert(combat_pose(&live,3,&held)==handle_pose(model,side>0?26:20,3));
            live.Health=0;
            agent_impact(&live,82,DMG_RAP,side*100,0,0);
            assert(combat_pose(&live,3,&held)==SIDE_FIRST+(side>0?96:0)+3);
            render_anim_turn+=4096;
            assert(combat_pose(&live,3,&held)==SIDE_FIRST+(side>0?96:0)+91);
            live.Health=100;agent_wear(&live);
        }
    }
    puts("PASS draw, aim, nine service cycles, three grips, impact and side falls");
    for(int p=0;p<9;p++){
        assert(aim_profile(profiles[p])==p);
        int period=responses[p].period;
        assert(recoil_sample(p,8*period)==-1);
        for(int j=0;j<8;j++){
            assert(recoil_sample(p,(j+1)*period-1)==j);
            for(int a=0;a<8;a++){
                int pose=aimed_stance(p,j,a);
                assert(pose<POSE_LIMIT && pose%8==a && pose>=STEP_FIRST+RECOIL_BASE);
            }
        }
        for(int side=-1;side<=1;side+=2){
            Gait run={0};
            advance_gait(&run,17,0,0,0,0);
            for(int n=1;n<10;n++)advance_gait(&run,17,n*16*side,0,0,128*n);
            assert(run.cross==side && run.running);
            int start=carry_to_aim(&run,2,profiles[p],1,-1,1152);
            assert(start>=STEP_FIRST+LIFT_BASE && start<STEP_FIRST+RECOIL_BASE);
            assert(carry_to_aim(&run,6,profiles[p],1,-1,1152)==start+4);
            int fire=carry_to_aim(&run,2,profiles[p],1,2,1152);
            int bank=STEP_FIRST+STRAFE_BASE+576*p+288*(side>0);
            assert(fire>=bank && fire<bank+288);
            run.cross=0;
            int direct=carry_to_aim(&run,2,profiles[p],1,2,1152);
            assert((direct-STEP_FIRST-SPRINT_BASE)/384==p && direct%8==2);
            assert(carry_to_aim(&run,2,profiles[p],0,-1,1920)==-1);
        }
    }
    puts("PASS 9 recoil curves, 8 headings, both cross steps and reversible lift");
    live=(struct Thing){.ThingOffset=57,.Type=TT_PERSON,.SubType=SubTT_PERS_AGENT,.Health=100};
    live.U.UPerson.CurrentWeapon=held=WEP_LONGRANGE;
    live.U.UPerson.UniqueID=33;
    live.Flag=TngF_TriggerUse;
    render_anim_turn=50000;
    combat_pose(&live,3,&held);
    for(int i=1;i<=8;i++){render_anim_turn+=128;combat_pose(&live,3,&held);}
    for(int i=0;i<8;i++){
        live.X+=16*256;render_anim_turn+=128;
        int pose=combat_pose(&live,3,&held);
        assert((pose>=STEP_AIM && pose<STEP_FIRST+LIFT_BASE) || (pose>=STEP_FIRST+SPRINT_BASE && pose<POSE_LIMIT));
        assert(combat_pose(&live,4,&held)==pose+1);
    }
    for(int i=0;i<10;i++){render_anim_turn+=128;combat_pose(&live,3,&held);}
    assert(combat_pose(&live,3,&held)==aimed_stance(AIM_RIFLE,-1,3));
    puts("PASS shoulder carry through start, camera turn, sidestep and stop");
    Gait cycle={0};
    advance_gait(&cycle,31,0,0,7,0);
    assert(cycle.stage==-1);
    unsigned walked=0,ran=0;
    for(int i=1;i<=16;i++){
        advance_gait(&cycle,31,i*16,0,7,i*256);
        if(i>2)walked|=1u<<cycle.stage;
        int phase=cycle.stage;
        advance_gait(&cycle,31,i*16,0,7,i*256);
        assert(cycle.stage==phase && !cycle.turn);
    }
    assert(walked==4095);
    for(int i=1;i<=24;i++){
        advance_gait(&cycle,31,256,i*16,0,4096+i*128);
        if(i<=4)assert(cycle.stage==35+i);
        else {assert(cycle.running);ran|=1u<<(cycle.stage-12);}
    }
    assert(ran==4095);
    for(int i=0;i<4;i++){
        advance_gait(&cycle,31,256,384,0,7168+384+128*i);
        assert(cycle.stage==28+i);
    }
    advance_gait(&cycle,31,256,384,0,8064);
    assert(cycle.stage==-1 && !cycle.active);
    advance_gait(&cycle,31,270,384,0,8192);
    assert(cycle.stage==24);
    advance_gait(&cycle,31,278,384,7,8320);
    assert(cycle.stage==32);
    advance_gait(&cycle,31,800,384,7,8448);
    assert(cycle.stage==-1 && cycle.travel==0);
    advance_gait(&cycle,33,816,384,7,8576);
    assert(cycle.stage==-1);
    for(int stage=0;stage<40;stage++){
        cycle.stage=stage;
        for(int angle=0;angle<8;angle++){
            int arm=running_shot(&cycle,angle,2,3);
            assert(arm>=STEP_AIM && arm<POSE_LIMIT && arm%8==angle);
            int down=stride_pose(&cycle,angle,WEP_MINIGUN);
            assert(down==STEP_FIRST+640+8*stage+angle);
        }
    }
    puts("PASS walk, sprint, both turns, deceleration, stop, teleport, identity and pose limits");
    puts("PASS impulse timing, swept vehicle contact, height and 16 idle poses");
    puts("PASS fragment interpolation, persistence and mission reset");
    puts("PASS contact side, sleeve and implant selection");
    puts("PASS limb banks, direction, shielding and fallback");
    puts("PASS wear, four fall families, revival");
    puts("PASS stride, recoil, repeated draws, halt, impact and slot reuse");
}
