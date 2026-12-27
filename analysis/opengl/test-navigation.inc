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
    a->U.UPerson.GotoX++;
    assert(!route_valid(a,r));a->U.UPerson.GotoX--;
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
    obstruction=0;assert(tactical_trigger(cover)==1);
    obstruction=4;assert(!tactical_trigger(cover));
    obstruction=0;env_tick+=3;assert(!tactical_trigger(cover));
    hurt->Health++;assert(!route_valid(hurt,back));
    fx_active=1;env_weather=MWeathr_Rainy;
    tactical_crossed(a,a->X-48*256,a->Z);assert(!shoe_cursor);
    tactical_crossed(a,a->X-48*256,a->Z);assert(shoe_cursor==1);
    tactical_crossed(a,a->X-320*256,a->Z);assert(shoe_cursor==1);
    clear_tracks();assert(!shoe_cursor && !weather_steps[2].travel);
    puts("PASS weather contacts, teleport rejection and reset");
    puts("PASS withdrawal, covering burst, friendly obstruction, pause and recovery");
    puts("PASS four firing sectors, simultaneous advances, planning budget, target motion, persuasion and reset");
}
