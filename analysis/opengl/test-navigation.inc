// SPDX-License-Identifier: GPL-2.0-or-later
static void test_navigation(void){
    clear_cover();
    env_tick=80;
    memset(test_map,0,sizeof test_map);
    struct Thing *a=pool+2;
    a->State=PerSt_GOTO_POINT;
    a->X=4000<<8;a->Z=3450<<8;
    a->U.UPerson.GotoX=4000;a->U.UPerson.GotoZ=4750;
    pool[1].Flag=0;
    test_edges[1]=(struct ColVect){.X1=800,.X2=8100,.Z1=4100,.Z2=4100};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    for(int x=3;x<=31;x++)test_map[x+16*128].ColHead=1;
    Route check={0};
    assert(!plan_path(a,ordered_point(a),&check,0));
    gaps[0]=(Gap){.owner=1,.vector=1,.p={3810,0,4100},.half=125,.ux=1};
    gaps[1]=(Gap){.owner=1,.vector=1,.p={4290,0,4100},.half=125,.ux=1};
    gap_count=2;
    navigation_step();
    Route *r=routes+2;
    assert(route_valid(a,r) && r->portal==1);
    assert(plan_path(a,ordered_point(a),&check,1) && check.portal==2);
    struct Thing *mate=pool+5,previous=*mate;
    *mate=*a;mate->ThingOffset=5;mate->U.UPerson.UniqueID=15;
    players[0].MyAgent[1]=mate;
    assert(squad_bottleneck(mate)==1 && !squad_bottleneck(a));
    env_tick++;navigation_step();
    assert(route_valid(mate,routes+5) && routes[5].portal==2);
    gaps[1].half=70;
    assert(plan_path(mate,ordered_point(mate),&check,squad_bottleneck(mate)) && check.portal==1);
    gaps[1].half=125;
    a->U.UPerson.GotoX++;assert(!squad_bottleneck(mate));a->U.UPerson.GotoX--;
    mate->U.UPerson.EffectiveGroup++;assert(!squad_bottleneck(mate));mate->U.UPerson.EffectiveGroup--;
    Route saved_route=*r;
    r->next=1;
    assert(!squad_bottleneck(mate));
    *r=saved_route;
    {
        struct Thing original=*a;
        a->X=mate->X=3810*256;a->Z=4004*256;mate->Z=4090*256;
        Route queue={.path={{3810,4196}},.count=1,.next=1,.prior=nav_pos(a),
                     .group=a->U.UPerson.EffectiveGroup,.stamp=env_tick};
        int dx=0,dz=0;
        for(int tick=1;tick<=12;tick++){
            assert(route_step(a,&queue,&dx,&dz,1) && !dx && !dz);
            assert(queue.count && queue.waiting==tick && !queue.stalled);
        }
        Route timeout=queue;
        assert(route_step(a,&timeout,&dx,&dz,1) && !timeout.count);
        mate->Y=53<<5;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0 && queue.count && !queue.waiting);
        mate->Y=0;mate->Flag2|=TgF2_KnockedOut;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0);
        mate->Flag2=TgF2_ExistsOffMap;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0);
        mate->Flag2=0;mate->Y=52<<5;
        assert(route_step(a,&queue,&dx,&dz,1) && !dz && queue.waiting==1);
        mate->Z=4300*256;mate->Y=0;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0 && !queue.stalled);
        *a=original;
        puts("PASS doorway yield resumes after twelve waits, ignores other floors and inactive peers, times out at thirteen");
    }
    players[0].MyAgent[1]=NULL;*mate=previous;routes[5]=(Route){0};
    puts("PASS squad splits between breaches, shares sole crossing, releases changed orders and passed openings");
    a->U.UPerson.GotoX++;
    assert(!route_valid(a,r));a->U.UPerson.GotoX--;
    unsigned initial_retry=r->retry;
    a->U.UPerson.GotoX=4500;
    env_tick++;navigation_step();
    assert(env_tick<initial_retry && route_valid(a,r) && r->portal==2 && r->goal.x==4500);
    a->U.UPerson.GotoX=9000;
    env_tick++;navigation_step();
    assert(!r->count && !r->next && r->goal.x==9000);
    unsigned failed_retry=r->retry;
    env_tick++;navigation_step();
    assert(!r->count && r->retry==failed_retry);
    a->U.UPerson.GotoX=4000;
    env_tick++;navigation_step();
    assert(env_tick<failed_retry && route_valid(a,r) && r->portal==1);
    puts("PASS changed destinations bypass retry delay, unchanged failed orders stay throttled");
    gaps[0].ready=env_tick+4;gaps[1].ready=env_tick+2;gaps[1].half=70;
    a->U.UPerson.GotoX=3990;
    env_tick++;navigation_step();
    assert(!r->count && r->failed_at==env_tick);
    unsigned blocked_retry=r->retry;
    for(int tick=0;tick<2;tick++){
        env_tick++;navigation_step();
        assert(!r->count && r->retry==blocked_retry);
    }
    env_tick++;navigation_step();
    assert(env_tick<blocked_retry && route_valid(a,r) && r->portal==1 && !r->failed_at);
    gaps[1].half=125;gaps[1].ready=env_tick+1;
    unsigned established=r->until;
    env_tick++;navigation_step();
    assert(r->until==established && r->portal==1);
    a->U.UPerson.GotoX=4000;env_tick++;navigation_step();
    assert(route_valid(a,r) && r->portal==1);
    puts("PASS failed order retries when a usable breach opens, ignores narrow gaps and preserves active routes");
    Route interrupted=*r;
    NavPoint next=interrupted.path[interrupted.next-1];
    int cell=city_index(next.x,next.z),dx0=1,dz0=1;
    street[cell].fire=env_tick;
    assert(route_step(a,&interrupted,&dx0,&dz0,0) && !interrupted.count && !dx0 && !dz0);
    street[cell].fire=0;
    fallout.solid=1;
    street_falls[0]=(StreetFall){.solid=1,.radius=42,.stop={3810,0,4100}};
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    reset_falls();
    street[city_index(3810,4100)].fire=env_tick;
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    street[city_index(3810,4100)].fire=0;
    gaps[0].half=70;
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    gaps[0].half=125;
    for(int k=0;k<95 && r->next;k++){
        env_tick++;navigation_step();
        int dx=20*256,dz=0;
        assert(navigate_stride(a,&dx,&dz,0));
        a->X+=dx;a->Z+=dz;
    }
    assert(nav_dist(nav_pos(a),ordered_point(a))<11);
    puts("PASS player route through offset opening, congestion, fire, narrow gap and change of orders");
    clear_cover();memset(test_map,0,sizeof test_map);
    a->State=PerSt_NONE;a->X=6000<<8;a->Z=6000<<8;
    for(int i=3;i<=6;i++){
        struct Thing *p=pool+i;
        p->Flag=0;p->PTarget=a;p->U.UPerson.EffectiveGroup=2;
        p->State=PerSt_KILL_PERSON;p->X=(6000+(i==4?-240:i==5?240:0))*256;
        p->Z=(i==6?7650:7300)*256;
    }
    env_tick++;navigation_step();
    assert(routes[3].count && routes[4].count && !routes[5].count);
    env_tick++;navigation_step();
    for(int i=3;i<=6;i++)assert(routes[i].sector==i-3 && routes[i].target==2 && routes[i].count>0);
    assert(routes[3].goal.z>6500 && routes[4].goal.x<5600 && routes[5].goal.x>6400 && routes[6].goal.z<5600);
    for(int n=0;n<138;n++){
        env_tick++;navigation_step();
        for(int i=3;i<=6;i++){
            int dx=0,dz=0;
            assert(navigate_stride(pool+i,&dx,&dz,1));
            pool[i].X+=dx;pool[i].Z+=dz;
            assert(nav_dist(nav_pos(pool+i),nav_pos(a))>295);
        }
    }
    for(int i=3;i<=6;i++)printf("sector %d remaining %d distance %.1f\n",i-3,routes[i].next,nav_dist(nav_pos(pool+i),routes[i].goal));
    for(int i=3;i<=6;i++)assert(nav_dist(nav_pos(pool+i),routes[i].goal)<12);
    a->X+=300*256;assert(!route_valid(pool+4,routes+4));
    a->X-=300*256;pool[4].PTarget=NULL;assert(!route_valid(pool+4,routes+4));
    pool[5].Flag=TngF_Persuaded;assert(!route_valid(pool+5,routes+5));
    clear_cover();assert(!routes[6].count);
    int portal;
    NavPoint start={6000,6000},end={6200,6000};
    wrecks[0]=(Wreck){.born=env_tick,.count=1,.chip={{6100,6000,0,2}}};
    city_stats.groups=1;
    assert(nav_edge(a,start,end,&portal)>0);
    env_tick+=2;assert(nav_edge(a,start,end,&portal)<0);
    env_tick+=418;assert(nav_edge(a,start,end,&portal)>0);
    clear_debris();
    puts("PASS routing around landed wreckage until expiry");
    struct Thing *hurt=pool+4,*cover=pool+3;
    hurt->PTarget=cover->PTarget=a;
    hurt->U.UPerson.MaxHealth=300;hurt->Health=100;
    a->Z=500*256;cover->Z=900*256;hurt->Z=950*256;
    a->X=cover->X=6000*256;hurt->X=6200*256;
    env_tick+=10-env_tick%10+7;
    Route *back=routes+4;
    *back=(Route){.uid=hurt->U.UPerson.UniqueID,.group=2,.until=env_tick+150};
    assert(plan_manoeuvre(hurt,back,2) && back->withdraw && back->goal.z>1200);
    // Place the direct retreat and the two diagonal exits in distinct cells.
    a->X=hurt->X=6016*256;
    int direct=city_index(6016,1310),left=city_index(5790,1230),right=city_index(6242,1230);
    Route escape={0};
    assert(plan_manoeuvre(hurt,&escape,2) && fabsf(escape.goal.x-6016)<1);
    street[direct].rubble=1;
    assert(plan_manoeuvre(hurt,&escape,2) && escape.goal.x<5900);
    street[left].fire=1;
    assert(plan_manoeuvre(hurt,&escape,2) && escape.goal.x>6200);
    street[right].fire=1;
    assert(plan_manoeuvre(hurt,&escape,2) && fabsf(escape.goal.x-6016)<1);
    street[direct].fire=1;
    assert(!plan_manoeuvre(hurt,&escape,2));
    street[direct].fire=street[direct].rubble=street[left].fire=street[right].fire=0;
    a->X=6000*256;hurt->X=6200*256;
    puts("PASS wounded retreat ranks clear diagonals ahead of rubble, avoids fire and preserves straight ties");
    obstruction=0;assert(tactical_trigger(cover)==1);
    obstruction=4;assert(!tactical_trigger(cover));
    obstruction=0;env_tick+=3;assert(!tactical_trigger(cover));
    hurt->Health++;assert(!route_valid(hurt,back));
    fx_active=1;env_weather=MWeathr_Rainy;
    tactical_crossed(a,a->X-48*256,a->Z);assert(!shoe_cursor);
    tactical_crossed(a,a->X-48*256,a->Z);assert(shoe_cursor==1);
    tactical_crossed(a,a->X-320*256,a->Z);assert(shoe_cursor==1);
    clear_tracks();assert(!shoe_cursor && !weather_steps[2].travel);
    // Same path split into two fast displacements or five short ones.
    int old_x=a->X,old_z=a->Z;
    a->X=80*256;a->Z=400*256;
    tactical_crossed(a,0,a->Z);assert(!shoe_cursor);
    a->X=240*256;tactical_crossed(a,80*256,a->Z);
    assert(shoe_cursor==2 && weather_steps[2].travel==48);
    assert(tracks[0].p.x==96 && tracks[0].p.z==417);
    assert(tracks[1].p.x==192 && tracks[1].p.z==383 && tracks[0].seed!=tracks[1].seed);
    clear_tracks();
    for(int i=1;i<=5;i++){
        a->X=i*48*256;tactical_crossed(a,a->X-48*256,a->Z);
    }
    assert(shoe_cursor==2 && weather_steps[2].travel==48);
    assert(tracks[0].p.x==96 && tracks[0].p.z==417);
    assert(tracks[1].p.x==192 && tracks[1].p.z==383);
    a->Z+=64*256;tactical_crossed(a,a->X,400*256);
    assert(shoe_cursor==3 && tracks[2].p.x==223 && tracks[2].p.z==448);
    a->X+=192*256;tactical_crossed(a,a->X-192*256,a->Z);
    assert(shoe_cursor==3 && !weather_steps[2].travel);
    a->X=old_x;a->Z=old_z;clear_tracks();
    puts("PASS spatial stride spacing, split moves, side alternation and cornering");
    mission_list[0].Atmosphere=MAtmsph_Earth|(MWeathr_Snowy<<4);
    ingame.CurrentMission=0;
    route_foot((NavPoint){0,0},1,0,0,1,1);
    mission_list[0].Atmosphere=MAtmsph_Earth|(MWeathr_Rainy<<4);
    assert(tracks[0].weather==MWeathr_Snowy && visual_weather()==MWeathr_Rainy);
    clear_tracks();
    assert(track_strength(MWeathr_Rainy,24)==0 && track_strength(MWeathr_None,24)==0);
    assert(track_strength(MWeathr_Snowy,24)==.5f && track_strength(MWeathr_Snowy,48)==0);
    assert(track_strength(MWeathr_Snowy,60)==0 && track_strength(MWeathr_Snowy,0)==1);
    RippleAxes flat=ripple_axes(64,0,0,32,0),rotated=ripple_axes(0,32,-64,0,0);
    assert(flat.width==13 && flat.height==6.5f && flat.shear==0);
    assert(rotated.width==flat.width && rotated.height==flat.height && rotated.shear==0);
    RippleAxes tilt=ripple_axes(64,16,0,48,.5f);
    assert(tilt.width==32.5f && tilt.height==24.375f && tilt.shear==8.125f);
    assert(!ripple_axes(0,0,0,0,0).width);
    WeatherFlow flow={0};
    advance_weather(&flow,MWeathr_Rainy,4096,.5f,.25f,1);
    assert(flow.x==0 && flow.y==0 && flow.slope>0);
    advance_weather(&flow,MWeathr_Rainy,4096,.5f,.25f,0);
    assert(flow.x==54 && flow.y==27);
    advance_weather(&flow,MWeathr_Rainy,0,-.5f,0,0);
    assert(flow.x==54 && flow.y==27 && flow.slope<0);
    advance_weather(&flow,MWeathr_Rainy,4096,-.5f,-.25f,0);
    assert(flow.x==0 && flow.y==0);
    advance_weather(&flow,MWeathr_Snowy,4096,1,0,0);
    assert(flow.x==0 && flow.y==0);
    advance_weather(&flow,MWeathr_Snowy,2048,1,0,0);
    assert(flow.x==17 && flow.y==0);
    advance_weather(&flow,MWeathr_None,4096,1,0,0);
    assert(!flow.x && !flow.y && !flow.slope);
    for(int snow=0;snow<2;snow++){
        int weather=snow?MWeathr_Snowy:MWeathr_Rainy;
        advance_weather(&flow,weather,0,0,0,1);
        advance_weather(&flow,weather,1048576-128,0,0,0);
        float before[4],after[4];weather_offsets(&flow,before);
        advance_weather(&flow,weather,256,0,0,0);
        weather_offsets(&flow,after);
        for(int layer=0;layer<2;layer++){
            double shift=after[2*layer+1]-before[2*layer+1];
            assert(fabs(shift-(snow?26.:238.)*(layer?1.33:1.)/16.)<.002);
        }
        flow.fall=256*(snow?23.:39.)-.25;weather_offsets(&flow,before);
        flow.fall+=.5;weather_offsets(&flow,after);
        assert(after[1]==.25f && before[1]==256*(snow?23:39)-.25f);
        assert(flow.sway>=0 && flow.sway<6.284);
    }
    puts("PASS continuous precipitation across animation clock and lattice wraps");
    puts("PASS precipitation drift, pause, reversal and weather reset");
    puts("PASS rain ripple projection, camera rotation, tilt and degenerate view");
    puts("PASS weather contacts, snow compression lifetime, teleport rejection and reset");
    puts("PASS withdrawal, covering burst, friendly obstruction, pause and recovery");
    puts("PASS four firing sectors, simultaneous advances, planning budget, target motion, persuasion and reset");
}
