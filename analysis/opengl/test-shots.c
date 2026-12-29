// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include "renderer.c"
static struct MyMapElement test_map[128*128];
static struct ColVect obstacles[2];
static struct ColVectList links[3];
struct MyMapElement *game_my_big_map=test_map;
struct ColVect *game_col_vects=obstacles;
struct ColVectList *game_col_vects_list=links;
ushort next_col_vect=2,next_vects_list=2;
int alt_at_point(short x,short z){return 0;}
static void test_shard_shadows(void){
    int w=hi_w,h=hi_h,samples=0;
    hi_w=960;hi_h=540;
    for(int r=1;r<=8;r++)for(int age=0;age<=6;age++){
        float alpha=1,width=0;
        for(int lift=0;lift<=144;lift++){
            shadow_pending=0;
            shard_footprint(210,330,r,lift,age);
            float expected=.64f*(144-lift)*(144-lift)/(144*144)*(6-age)/6;
            assert(shadow_pending==(expected>=.01f));
            if(shadow_pending){
                Billboard *b=shard_shadows;
                assert(fabsf(b->color[3]-expected)<.00001f && b->color[3]<=alpha);
                assert(b->xywh[0]==210 && b->xywh[1]==330 && b->xywh[2]>=width);
                assert(!b->xywh[3] && b->effect[0]==CONTACT && !b->effect[1] &&
                       b->effect[2]>=1 && b->effect[2]<b->xywh[2] && b->effect[3]==-1);
                width=b->xywh[2];alpha=b->color[3];
            }
            samples++;
        }
    }
    shard_footprint(-15,30,1,0,0);shard_footprint(100,560,2,0,0);
    shard_footprint(100,50,0,0,0);assert(!shadow_pending);
    for(int i=0;i<64;i++)shard_footprint(37+i,220,1,0,-1);
    assert(shadow_pending==48 && shard_shadows[0].color[3]==.64f);
    optical_count[CONTACT]=191;
    optical[CONTACT][190].xywh[0]=555;
    finish_shadows();
    assert(shadow_added==1 && optical_count[CONTACT]==192);
    assert(optical[CONTACT][190].xywh[0]==555 && optical[CONTACT][191].xywh[0]==37);
    finish_shadows();assert(!shadow_added && optical_count[CONTACT]==192);
    shadow_pending=optical_count[CONTACT]=0;
    hi_w=w;hi_h=h;
    printf("PASS %d shard shadows, contact, lift, settling, clipping, relaunch and reserved capacity\n",samples);
}
static void test_shards(void){
    int samples=0;
    for(int kind=W_GLASS;kind<=W_BOARD;kind++){
        int stone=kind==W_STONE;
        int glass=kind==W_GLASS || kind==W_NEON;
        float peak=0;
        for(int view=0;view<256;view++){
            float angle=.55f;
            ShardLight f=shard_light(kind,angle,view*256,6,0);
            ShardLight back=shard_light(kind,angle,view*256+32768,6,0);
            ShardLight loop=shard_light(kind,angle,view*256-65536,6,0);
            assert(fabsf(f.width-back.width)<.00001f && fabsf(f.glint-back.glint)<.00001f);
            assert(fabsf(f.shade-loop.shade)<.00001f && fabsf(f.glint-loop.glint)<.00001f);
            assert(f.glint>=0 && f.glint<=1 && f.shade>=.46f && f.shade<=1);
            if(stone)assert(!f.glint && f.shade==1 && fabsf(f.width-.79f)<.00001f);
            else assert(f.width>=.27f && f.width<=.76f);
            ShardLight hot=shard_light(kind,angle,view*256,8,1);
            ShardLight end=shard_light(kind,angle,view*256,21,0);
            assert(hot.shade==1 && !hot.glint && end.shade==1 && !end.glint);
            Billboard chip={.color={.4f,.5f,.6f,.7f}};
            light_shard(&chip,f);
            assert(chip.color[3]>=.699f && chip.color[3]<=1 && chip.color[0]<chip.color[2]);
            if(!view)peak=f.glint;
            if(view==64)assert(f.glint<.0001f);
            assert(f.glint<=peak+.00001f);
            samples++;
        }
        assert(fabsf(peak-(stone?0:glass?.94f:.71f))<.00001f);
        assert(fabsf(shard_light(kind,.55f,0,18.5f,0).glint-.5f*peak)<.00001f);
        assert(fabsf(shard_light(kind,.55f,0,10,1).glint-.5f*peak)<.00001f);
    }
    printf("PASS %d shard lighting samples, two faces, camera wrap, incandescence and landing\n",samples);
    // Sample one complete flight at 1/16 of a turn and again directly at
    // contact and at rest. Rendering fewer frames must not change the pose.
    int count=0,stopped=0;
    for(int kind=W_GLASS;kind<=W_BOARD;kind++)for(int hot=0;hot<2;hot++){
        ShardMaterial m=shard_material(kind);
        ShardPose previous={0};
        for(int frame=0;frame<=24*16;frame++){
            float t=frame/16.f;
            ShardPose p=shard_pose(m,hot,t);
            assert(p.travel>=previous.travel && p.turn>=previous.turn);
            assert(p.rise>=0 && p.fall>=0 && p.fall<=1);
            if(frame==0)assert(!p.travel && !p.rise && !p.turn && !p.fall);
            if(frame==256)assert(p.travel==1 && p.fall==1 && !p.rise);
            if(t>16 && t<16+m.hop)assert(p.rise>0);
            if(t>=16+m.hop)assert(!p.rise && p.fall==1);
            if(t>21)assert(p.travel==previous.travel && p.turn==previous.turn);
            previous=p;
        }
        ShardPose mid=shard_pose(m,hot,8),rest=shard_pose(m,hot,100);
        assert(mid.travel==.5f && mid.fall==.25f && mid.rise>0);
        // The i386 FPU may keep the direct sample in extended precision.
        // Compare both paths within one float rounding at these scales.
        assert(fabsf(rest.travel-previous.travel)<.0000002f &&
               fabsf(rest.turn-previous.turn)<.000002f && !rest.rise);
        float speed=1.f/16;
        assert(fabsf(rest.travel-(1+speed*m.grip*2.5f))<.0001f);
        for(unsigned n=0;n<64;n++){
            Scar hit={.p={284,90,300},.owner=75,.kind=kind,.hits=5,.seed=mix_citizen(n)};
            test_map[129].ColHead=1;
            links[1]=(struct ColVectList){1,0,9};
            obstacles[1]=(struct ColVect){.X1=310,.X2=310,.Z1=100,.Z2=520};
            launch_spall(hit,1,0,hot);
            Spall blocked=spall[(spall_cursor-1)%32];
            links[1].NextColList=0x8000;
            launch_spall(hit,1,0,hot);
            Spall *open=spall+(spall_cursor-1)%32;
            hit.owner=9;
            launch_spall(hit,1,0,hot);
            Spall *own=spall+(spall_cursor-1)%32;
            for(int j=0;j<13;j++){
                ShardPath path=blocked.path[j];
                assert(path.dx>0 && path.limit>=0 && path.limit<=rest.travel+.0000002f);
                assert(284+path.dx*path.limit<=310.001f);
                assert(fabsf(open->path[j].limit-rest.travel)<.0000002f &&
                       own->path[j].limit==open->path[j].limit);
                assert(open->path[j].seed==path.seed && own->path[j].dz==path.dz);
                if(284+path.dx*rest.travel>310.001f){
                    assert(path.limit<rest.travel);
                    stopped++;
                }
                count++;
            }
        }
    }
    ShardMaterial stone=shard_material(W_STONE),glass=shard_material(W_GLASS),metal=shard_material(W_METAL);
    assert(stone.range<glass.range && glass.range<metal.range && glass.fan>metal.fan);
    assert(stone.grip<glass.grip && glass.grip<metal.grip);
    assert(stone.hop<glass.hop && glass.hop<metal.hop);
    assert(count==8320 && stopped>0);
    test_map[129].ColHead=0;links[1]=(struct ColVectList){0};obstacles[1]=(struct ColVect){0};
    reset_scars();assert(!spall_cursor && !spall[0].origin.owner);
    printf("PASS %d shard paths, %d blocked, five materials, hot and cold, rebound, slide and rest\n",count,stopped);
}
static void test_spill(void){
    PanelPoint site={1200,240,1200};
    for(int k=0;k<4;k++){
        spill_launch(site,1,0,k,9,10,128);
        const Spill *s=spills+k;
        for(int i=1;i<=3;i++){
            SpillPose a=spill_pose(s,s->time[i]-.0001f),b=spill_pose(s,s->time[i]);
            assert(a.hits==i-1 && b.hits==i && fabsf(a.pos.y-b.pos.y)<.02f);
            assert(fabsf(a.pos.x-b.pos.x)<.02f);
            if(i<3)assert(s->up[i]<3.8f*(s->time[i]-s->time[i-1])-s->up[i-1]);
        }
        SpillPose rest=spill_pose(s,120);
        assert(rest.hits==3 && rest.pos.y==0 && rest.pos.x==spill_pose(s,180).pos.x);
    }
    assert(spills[0].up[1]>spills[2].up[1] && spills[2].up[1]>spills[1].up[1]);
    assert(spills[0].along[3]>spills[1].along[3]);
    reset_partial();
    assert(!spills[0].size && !spill_cursor);
    puts("PASS continuous contacts, glass rebound, plaster friction and settled furniture");
}
static void test_conduit(void){
    Partial early={.planned=1,.burnt=1,.duct=1,.sources=1};
    Partial late=early,metal=early,cold={.planned=1,.duct=1};
    spread_heat(&early,17*256,W_GLASS);
    assert(!early.transmitted);
    for(int i=18;i<=160;i++)spread_heat(&early,i*256,W_GLASS);
    spread_heat(&late,160*256,W_GLASS);
    spread_heat(&metal,160*256,W_METAL);
    spread_heat(&cold,160*256,W_GLASS);
    assert(early.transmitted==6 && early.burnt==7 && early.sources==1);
    assert(early.ignited[1]==27*256 && early.ignited[2]==54*256);
    assert(!memcmp(&early,&late,sizeof early));
    assert(!metal.transmitted && !cold.burnt);
    Partial expired={.burnt=1,.planned=1,.duct=1,.duct_at=60*256};
    spread_heat(&expired,160*256,W_GLASS);
    assert(!expired.transmitted && expired.burnt==1);
    puts("PASS lateral transfer, delayed ignition, cold and metal barriers, skipped frames");
}
static void test_fronts(void){
    Pulse e={.x=230,.y=100,.z=300,.profile=CONVENTIONAL};
    test_map[129].ColHead=1;
    links[1]=(struct ColVectList){1,0,9};
    obstacles[1]=(struct ColVect){.X1=310,.X2=310,.Z1=250,.Z2=350};
    launch_front(e,1);
    assert(fronts[0].reach[0]<80 && fronts[0].reach[20]==960);
    assert(sweep_piece(fronts[0].site,220,0,0,0,10)<1);
    assert(sweep_piece(fronts[0].site,220,0,0,0,9)==1);
    links[1].NextColList=0x8000;
    launch_front(e,1);
    assert(fronts[1].reach[0]==960);
    for(int profile=0;profile<4;profile++){
        e.profile=profile;
        Front a=front_profile(e,.78f),b=front_profile(e,1.66f);
        assert(a.radius<b.radius && front_load(&a,300)<front_load(&b,300));
        assert(front_load(&a,a.radius)==0 && front_load(&a,0)>front_load(&a,200));
    }
}
static void test_skid(void){
    // Crossing through a small obstacle must stop at the entrance,
    // including when a whole sequence is evaluated on one draw.
    Slip p={1500,1400},v={40,0};
    assert(fabsf(skid_hit(p,v,(Slip){1520,1400},5)-.375f)<.001f);
    assert(skid_hit(p,v,(Slip){1480,1400},30)==1);
    Skid start={.radius=23,.path={p},.velocity={23,0}},body=start;
    pieces[0]=(PanelPiece){.origin={1590,0,1400},.duration=4,.width=25,.kind=W_METAL};
    for(int i=1;i<=SKID_END;i++)skid_step(&body,(100+i)*256,10);
    assert(body.contact==3 && body.material==W_METAL && body.path[15].x==1549 && body.edge.x==1572);
    body=start;
    pieces[0].birth=110*256;
    for(int i=1;i<=SKID_END;i++)skid_step(&body,(100+i)*256,10);
    assert(!body.contact && body.path[15].x>1650);
    pieces[0]=(PanelPiece){0};
    bays[0].width=100;
    bays[0].slide[0].radius=30;
    bays[0].slide[0].path[SLIDE_STEPS]=(Slip){1600,1400};
    body=start;
    for(int i=1;i<=SKID_END;i++)skid_step(&body,(100+i)*256,10);
    assert(body.contact==3 && body.path[15].x==1547);
    bays[0]=(FloorBay){0};
}
static void test_lintel(void){
    for(int steel=0;steel<2;steel++)for(int side=-1;side<=1;side++){
        BreakPose before=header_pose(-12,530,side,steel);
        assert(!before.drop && !before.angle && !before.reach);
        float previous=0;
        for(int i=-48;i<220;i++){
            BreakPose p=header_pose(i*.25f,530,side,steel);
            assert(p.reach>=previous && p.reach<=1.00001f);
            assert(p.drop>=0 && p.drop<=530.001f);
            assert(p.heat>=0 && p.heat<=1);
            previous=p.reach;
        }
        BreakPose rest=header_pose(57,530,side,steel),late=header_pose(160,530,side,steel);
        assert(rest.drop==530 && rest.drop==late.drop && !rest.heat && fabsf(rest.angle)<.00001f);
        assert(rest.reach==late.reach && fabsf(rest.reach-1)<.00001f);
    }
}
static int queries,fixture_hit;
int bul_path_end(int x,int y,int z,int *ex,int *ey,int *ez,int radius,struct Thing *src,ubyte *status){
    queries++;
    *status=1;
    *ex=x;*ey=y;*ez=z;
    if(fixture_hit==1 && queries==2)return -2;
    if(fixture_hit==2)(*ex)++;
    return -1;
}
static void test_cover(void){
    next_vects_list=3;
    links[1]=links[2]=(struct ColVectList){.Object=75,.Vect=1};
    assert(cover_vector(-2u)==1 && cover_vector(-1u)==1 && cover_owner(-2u)==75);
    assert(!cover_vector(0) && !cover_vector(-3u) && !cover_vector(1));
    links[2].Vect=2;next_col_vect=3;
    for(fixture_hit=0;fixture_hit<3;fixture_hit++){
        int x=150,y=5,z=100;
        ubyte status=0;
        queries=0;
        unsigned hit=exit_query(NULL,(PanelPoint){100,40,100},1,1,0,0,50,&x,&y,&z,&status);
        assert(queries==(fixture_hit==0?3:fixture_hit==1?2:1));
        assert(cover_vector(hit)==(fixture_hit==1?2:1));
    }
    next_col_vect=2;
    links[1]=links[2]=(struct ColVectList){0};
    next_vects_list=2;
    clear_cover();
    PanelPoint p={1300,184,1210};
    WeakSpot *s=cover_spot(1,-22,p);
    for(int i=0;i<3;i++){
        ExitRay r=strike_cover(s,W_STONE,0,64,1,0,0,512,0);
        assert(!r.path && !r.open && s->wear==(i+1)*29);
    }
    ExitRay r=strike_cover(s,W_STONE,0,64,1,0,0,512,0);
    assert(r.path==THROUGH && !r.open && r.energy>0 && r.energy<64);
    assert(cover_spot(1,-22,(PanelPoint){1302,184,1210})==s);
    assert(!cover_spot(1,-22,(PanelPoint){1300,240,1210})->wear);
    assert(!cover_spot(1,-22,(PanelPoint){1300,184,1270})->wear);
    assert(!cover_spot(2,-22,p)->wear && !cover_spot(1,-300,p)->wear);
    r=strike_cover(s,W_STONE,0,64,-1,0,0,512,0);
    assert(r.open && r.energy==62 && !r.shards);
    WeakSpot glass={0},metal={0},normal={0},ap={0};
    r=strike_cover(&glass,W_GLASS,0,64,1,0,0,512,0);
    assert(r.path==THROUGH && r.shards && r.energy==27);
    r=strike_cover(&metal,W_METAL,0,92,.96f,.28f,512,0,0);
    assert(r.path==DEFLECTED && fabsf(r.dz+.28f)<.001f && r.energy==48);
    assert(!strike_cover(&metal,W_METAL,0,48,.96f,-.28f,512,0,1).path);
    r=strike_cover(&metal,W_METAL,2,64,.96f,.28f,512,0,0);
    assert(r.shards && !r.path);
    assert(!strike_cover(&normal,W_METAL,0,152,1,0,0,512,0).path);
    assert(strike_cover(&ap,W_METAL,1,220,1,0,0,512,0).path==THROUGH);
    assert(plate_damage(4,8,0,1,0,100,100)==100);
    assert(plate_damage(4,8,0,1,0,100,100)>100);
    assert(plate_damage(4,8,0,-1,0,100,100)==100);
    assert(plate_damage(4,8,1024,-1,0,100,100)>100);
    assert(plate_damage(4,9,0,1,0,100,100)==100);
    obstacles[1]=(struct ColVect){.X1=1280,.X2=1280,.Z1=1000,.Z2=1500};
    PanelPoint mark=contact_point(1,p,1,0,.1f);
    assert(mark.x==1280 && mark.y==168 && mark.z==1210);
    obstacles[1]=(struct ColVect){0};
    clear_cover();assert(!spot_next && !plating[4].uid);
    puts("PASS selective breaches, angle, residual energy, shards, rotating armour, collision samples and reset");
}
int main(void){
    test_shard_shadows();
    test_shards();
    test_cover();
    float age[3];
    Partial pair={.burnt=27,.ignited={0,18*256,0,8*256,22*256,0}};
    floor_ages(&pair,W_GLASS,39*256,age);
    assert(!age[0] && !age[1] && !age[2]);
    floor_ages(&pair,W_GLASS,49*256,age);
    assert(age[0]==10 && age[1]==1 && !age[2]);
    floor_ages(&pair,W_METAL,49*256,age);
    assert(!age[0] && !age[1]);
    pair.ignited[3]=43*256;
    floor_ages(&pair,W_GLASS,240*256,age);
    assert(!age[0] && age[1]==161 && !age[2]);
    pair.burnt=7;
    floor_ages(&pair,W_GLASS,240*256,age);
    assert(!age[0] && !age[1] && !age[2]);
    puts("PASS shared floor, thermal overlap, material resistance and delayed load transfer");
    test_spill();test_conduit();
    test_lintel();
    test_skid();
    test_fronts();
    Partial bay={.planned=7,.fuel=2,.ignition=4000};
    PanelPoint bayCentres[6]={0};
    heat_face(&bay,bayCentres,W_GLASS,3999);
    assert(!bay.burnt);
    heat_face(&bay,bayCentres,W_GLASS,4000);
    assert(bay.burnt==2 && bay.weakened==16 && bay.due[4]==4000+17*256);
    heat_face(&bay,bayCentres,W_GLASS,4000+120*256);
    assert(bay.burnt==63 && bay.weakened==56);
    assert(secondary_ready(&bay,1,0) && !secondary_ready(&bay,0,0));
    bay.depth=1;assert(secondary_ready(&bay,1,.25f) && !secondary_ready(&bay,1,.5f));
    bay.depth=2;assert(!secondary_ready(&bay,1,0));
    assert(weapon_burst(WEP_NULL)==CONVENTIONAL && weapon_burst(WEP_EXPLMINE)==CONVENTIONAL);
    assert(weapon_burst(WEP_NAPALMMINE)==INCENDIARY && weapon_burst(WEP_FLAMER)==INCENDIARY);
    assert(weapon_burst(WEP_QDEVASTATOR)==PLASMA && weapon_burst(WEP_BEAM)==PLASMA);
    assert(weapon_burst(WEP_ELEMINE)==ELECTRIC && weapon_burst(WEP_ELLASER)==ELECTRIC);
    assert(blast_light(0)>blast_light(.3f) && blast_light(.3f)>blast_light(.8f));
    int hits=0;
    for(int tick=0;tick<=100;tick++){
        SparkPath p=spark_path(1,-.7f,tick*.01f);
        assert(p.y<=.16001f && p.hits>=hits && p.hits<=3);
        assert(p.flight>=0 && p.flight<=tick*.01f+.0001f);
        hits=p.hits;
    }
    assert(hits==3 && blast_light(1)<.001f);
    assert(shot_look(TT_LASER11,WEP_LASER)==RUBY);
    assert(shot_look(TT_LASER11,WEP_ELLASER)==ION);
    assert(shot_look(TT_LASER29,WEP_LASER)==RIBBON);
    assert(shot_look(TT_LASER38,WEP_NULL)==ARC);
    assert(shot_look(0,WEP_UZI)==RAPID && shot_look(0,WEP_MINIGUN)==HEAVY);
    assert(shot_look(0,WEP_NULL)==AMBER);
    SampleVertex faces[6]={0};
    for(int i=0;i<6;i++){
        faces[i].kind=i<3?W_STONE:W_GLASS;
        faces[i].world[0]=100+(i%3==1?300:0);
        faces[i].world[1]=i%3==2?200:0;
        faces[i].world[2]=i<3?40:60;
        faces[i].world[3]=75;
    }
    hi_vertices=faces;triangles=2;
    PanelPoint near={150,40,59};
    ssaa=0;assert(shot_material(near)==W_AUTO);
    ssaa=1;assert(shot_material(near)==W_GLASS);
    assert(shot_material((PanelPoint){150,40,42})==W_STONE);
    assert(shot_material((PanelPoint){390,190,42})==W_AUTO);
    assert(shot_material((PanelPoint){150,40,150})==W_AUTO);
    PanelPoint echo=reflected_tip((PanelPoint){150,40,20},(PanelPoint){150,40,40},faces);
    assert(echo.x==150 && echo.y==40 && echo.z==-88);
    echo=reflected_tip((PanelPoint){130,40,20},(PanelPoint){150,40,40},faces);
    assert(echo.x>150 && echo.z<40 && fabsf(echo.x-150+echo.z-40)<.001f);
    int weapons[]={WEP_UZI,WEP_MINIGUN,WEP_LONGRANGE};
    for(int w=0;w<3;w++){
        for(int mag=0;mag<2;mag++){
            if(mag && magazine_release(weapons[w])<0)continue;
            CaseProfile c=mag?magazine_profile(weapons[w]):case_profile(weapons[w]);
            for(unsigned n=0;n<16;n++){
                CasePath prev={0};
                for(int frame=0;frame<=320;frame++){
                    CasePath path=case_path(c,frame/16.f,n<<28);
                    assert(path.height>=0 && path.travel>=prev.travel && path.travel<13);
                    assert(path.contacts>=prev.contacts && path.contacts<=3);
                    if(prev.contacts==3)assert(path.height==0 && path.spin==prev.spin && path.travel==prev.travel);
                    prev=path;
                }
                assert(prev.contacts==3);
            }
        }
    }
    assert(magazine_release(WEP_UZI)==5 && magazine_release(WEP_LONGRANGE)==4);
    assert(magazine_release(WEP_MINIGUN)<0 && magazine_release(WEP_BEAM)<0);
    assert(!brass_weapon(WEP_LASER) && !brass_weapon(WEP_BEAM));
    reset_scars();
    faces[3].face=812;
    assert(mark_contact(near,1000,0));
    assert(scar_cursor==1 && scars[0].p.z==60 && scars[0].hits==1);
    assert(mark_contact(near,1024,1) && scars[0].hits==1);
    assert(mark_contact((PanelPoint){157,43,59},2000,0));
    assert(scars[0].hits==2 && scars[0].p.x==150 && spall_cursor==2);
    assert(mark_contact((PanelPoint){230,40,59},3000,0) && scar_cursor==2);
    faces[3].face=813;
    assert(mark_contact(near,4000,0) && scar_cursor==3);
    generation[75]++;
    assert(mark_contact(near,5000,0) && scar_cursor==4);
    for(int n=0;n<10;n++)assert(mark_contact(near,6000+n*256,0));
    assert(scars[3].hits==5);
    // A full rotation of the bullet history must leave pressure marks alone.
    scars[BULLET_MARKS]=(Scar){.face=77000,.owner=52,.hits=4};
    front_cursor_wall=1;
    for(int n=0;n<BULLET_MARKS;n++){
        faces[3].face=900+n;
        assert(mark_contact(near,11000+n*256,0));
    }
    assert(scar_cursor==BULLET_MARKS+4 && scars[0].face==900+BULLET_MARKS-4);
    assert(BULLET_MARKS==96 && scars[BULLET_MARKS].owner==52 && scars[BULLET_MARKS].face==77000);
    reset_scars();
    assert(!scar_cursor && !scars[0].owner && !spall_cursor);
    assert(!front_cursor_wall && !scars[BULLET_MARKS].owner);
    puts("PASS independent bullet marks and blast damage, both cleared on reset");
    faces[3].world[3]=0;assert(shot_material(near)==W_STONE);
    faces[0]=faces[1];assert(shot_material(near)==W_AUTO);
    // A scar is local to one cell. The fifth hit can only open its
    // vertical neighbour and one adjacent cell on the original floor.
    Partial low={0},high={0},centre={0};
    plan_partial(&low,.28f,.34f,3,1000,0,W_GLASS);
    plan_partial(&low,.01f,.34f,5,1000,3000,W_GLASS);
    assert(!low.planned);
    plan_partial(&low,.28f,.34f,4,1000,0,W_GLASS);
    assert(low.planned==1 && low.due[0]==1512);
    plan_partial(&low,.28f,.34f,5,1000,3000,W_GLASS);
    assert(low.planned==0x0b && low.due[3]<low.due[1]);
    plan_partial(&low,.28f,.34f,5,5000,6000,W_GLASS);
    assert(low.due[0]==1512 && low.due[3]==3768);
    plan_partial(&high,.72f,.66f,5,1000,3000,W_METAL);
    assert(high.planned==0x34 && high.due[4]<high.due[2]);
    assert(high.due[5]>low.due[0]);
    assert(high.lead[5]==6 && high.lead[4]==7 && high.lead[2]==16);
    assert(hinge_lag(W_METAL)>hinge_lag(W_GLASS));
    for(int kind=W_GLASS;kind<=W_METAL;kind++){
        assert(hinge_angle(0,kind,0)==0);
        assert(hinge_angle(1,kind,0)>hinge_angle(1,kind,1));
        for(int step=0;step<=100;step++){
            float angle=hinge_angle(step*.01f,kind,0);
            PanelPoint p=hinge_centre((PanelPoint){40,60,80},.6f,.8f,30,angle);
            assert(angle>=0 && angle<1.57f);
            assert(fabsf(p.x-.6f*30*sinf(angle)-40)<.001f);
            assert(fabsf(p.y+30*cosf(angle)-90)<.001f);
            assert(fabsf(p.z-.8f*30*sinf(angle)-80)<.001f);
        }
    }
    plan_partial(&centre,.54f,.34f,5,1000,3000,W_STONE);
    assert(centre.planned==0x16 && centre.due[1]==2024);
    PanelPoint centres[6]={{0}};
    Uint32 start=20000;
    pulses[0]=(Pulse){.kind=BURST_FX,.birth=start,.life=256,.x=190};
    heat_face(&low,centres,W_GLASS,start);
    assert(!low.burnt);
    pulses[0].x=0;
    pulses[0].profile=ELECTRIC;
    heat_face(&low,centres,W_GLASS,start);
    assert(!low.burnt);
    pulses[0].profile=CONVENTIONAL;
    heat_face(&low,centres,W_GLASS,start+256);
    assert(!low.burnt);
    heat_face(&low,centres,W_GLASS,start);
    assert(low.sources==1 && low.burnt==1);
    Partial skipped=low;
    spread_heat(&low,start+9*256,W_GLASS);
    assert(low.burnt==9 && !low.weakened);
    spread_heat(&low,start+15*256,W_GLASS);
    assert(low.burnt==11 && low.weakened==16 && low.due[4]==start+39*256);
    spread_heat(&low,start+42*256,W_GLASS);
    spread_heat(&skipped,start+120*256,W_GLASS);
    assert(low.burnt==27 && low.planned==59 && low.due[5]==start+54*256);
    spread_heat(&low,start+57*256,W_GLASS);
    assert(low.burnt==59 && skipped.burnt==59 && skipped.ignited[5]==low.ignited[5]);
    Partial cold={.burnt=27,.planned=27};
    cold.ignited[0]=start+59*256;
    heat_lintel(&cold,W_GLASS);
    assert(cold.planned==27);
    for(int k=0;k<=200;k++){
        Strut q={.centre={1,20,3},.ux=.6f,.uz=.8f,.nx=-.8f,.nz=.6f,
                 .width=52,.height=37,.age=k*.25f,.burn=k*.25f};
        for(int side=-1;side<=1;side+=2){
            PanelPoint a=strut_pin(q,side),b=strut_end(q,side);
            float d=hypotf(hypotf(a.x-b.x,a.z-b.z),a.y-b.y);
            assert(fabsf(d-hypotf(q.width,.44f*q.height))<.001f);
        }
    }
    Ruin tower={.box.levels=6,.seed=27};
    plan_floors(&tower,1,NULL);
    for(int l=0;l<6;l++)for(int j=0;j<4;j++){
        float landing=floor_landing(&tower,l,j);
        assert(silt_time(&tower,landing,l,j)==0 && floor_progress(&tower,landing,l,j)==1);
        assert(silt_time(&tower,landing+164,l,j)==1);
    }
    high.burnt=32;high.ignited[5]=start;
    spread_heat(&high,start+120*256,W_METAL);
    assert(high.burnt==54 && high.weakened==2 && high.due[1]==start+51*256);
    Partial isolated={.planned=17,.burnt=1};
    spread_heat(&isolated,100*256,W_STONE);
    assert(isolated.burnt==1 && !isolated.weakened);
    reset_scars();
    for(int i=1;i<=7;i++)stamp_scar(75,65536+3125,W_STONE,near,i*256);
    assert(scar_pending[3125] && scars[0].fracture==1024 && scars[0].spread==1280);
    reset_scars();
    assert(!scar_pending[3125]);
    return 0;
}
