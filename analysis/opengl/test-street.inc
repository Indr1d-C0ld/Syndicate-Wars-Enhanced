// SPDX-License-Identifier: GPL-2.0-or-later
static void test_street_falls(void){
    clear_debris();
    memset(street,0,sizeof street);memset(pool,0,sizeof pool);
    memset(test_map,0,sizeof test_map);memset(sites,0,sizeof sites);
    env_tick=2100;env_live=0;env_weather=0;
    plan_contact(1,(PanelPoint){4100,235,4200},1,0,SPL_RACK,26,77,5,1);
    StreetFall *f=street_falls;
    assert(f->due>env_tick+5 && f->rest>f->due);
    int x=lrintf(f->hit.x),z=lrintf(f->hit.z);
    int cell=city_index(x,z);
    struct Thing *a=pool+4,*car=pool+5;
    *a=(struct Thing){.ThingOffset=4,.Type=TT_PERSON,.SubType=SubTT_PERS_AGENT,
                     .Health=70,.X=x*256,.Z=z*256,.Flag=TngF_Unkn00200000};
    a->U.UPerson.ShieldEnergy=6;a->U.UPerson.UniqueID=97;
    *car=(struct Thing){.ThingOffset=5,.Type=TT_VEHICLE,.SubType=SubTT_VEH_GROUND,
                       .Health=65,.X=x*256,.Z=z*256};
    car->U.UVehicle.UniqueID=21;
    sites[5]=(Site){TT_VEHICLE,21,100,65,cell};
    pool[6]=(struct Thing){.Type=TT_PERSON,.SubType=SubTT_PERS_BRIEFCASE_M,
                            .X=(x+80)*256,.Z=z*256,.Health=100};
    pool[7]=pool[6];pool[7].Flag=TngF_InVehicle;
    env_tick=f->due-1;step_falls();
    assert(a->Health==70 && !hazard.fled && !street[cell].fire);
    env_tick++;step_falls();step_falls();
    assert(fallout.hits==1 && fallout.heavy==1 && fallout.shield==6 && fallout.injury==70-a->Health);
    assert(a->Health<70 && a->U.UPerson.ShieldEnergy==0 && hazard.fled==1);
    assert(!(pool[7].Flag&TngF_DangerFlee) && car->Health<55 && street[cell].embers);
    printf("PASS first impact, agent 70 -> %d, shield 6 -> 0, car 65 -> %d, civilian fled once\n",a->Health,car->Health);
    int before=crashes;
    heat_car(5);env_tick+=5;heat_car(5);assert(fallout.heated==5);
    sites[5].site=0;env_tick++;heat_car(5);assert(!fuel[5].start);
    sites[5].site=cell;
    for(int t=0;t<=30;t++,env_tick++)heat_car(5);
    assert(car->Health==0 && crashes==before+1 && hazard.exploded==1);
    puts("PASS car escapes heat, renewed exposure burns through chassis, single crash");
    step_falls();
    assert(f->solid && fallout.solid==1);
    a->X=lrintf((f->stop.x-110)*256);a->Z=lrintf((f->stop.z+12)*256);
    int dx=180*256,dz=0;
    avoid_debris(a,&dx,&dz);
    assert(dx<180*256 && dz>0);
    dx=-130*256;dz=0;avoid_debris(a,&dx,&dz);assert(dx==-130*256);
    env_tick=f->born+FALL_LIFE;step_falls();
    dx=180*256;dz=0;avoid_debris(a,&dx,&dz);assert(dx==180*256 && !dz && !fallout.solid);
    puts("PASS actual resting footprint diverts walking, exit clear and street reopens");
    a->Health=3;bruise(a,20);assert(a->Health==1);
    clear_debris();memset(street,0,sizeof street);env_live=0;env_weather=MWeathr_Rainy;
    plan_contact(1,(PanelPoint){4100,235,4200},1,0,SPL_RACK,26,77,5,1);
    env_tick=f->due;step_falls();assert(fallout.hits==1 && !env_live);
    clear_debris();assert(!fallout.hits && !f->born);
    puts("PASS protected last HP, rain suppresses ignition, reset clears contact queue");
}
static void test_street_fire(void){
    memset(test_map,0,sizeof test_map);
    int from=city_index(1152,1408),to=from+1;
    obstacles[1]=(struct ColVect){.X1=1280,.Z1=1152,.X2=1280,.Z2=1664};
    links[1]=(struct ColVectList){.Vect=1,.Object=9};
    pool[9]=(struct Thing){.Type=TT_BUILDING};
    test_map[to].ColHead=1;
    gap_count=0;
    assert(!street_fire_path(from,to) && !street_fire_path(to,from));
    links[1].NextColList=0x8000;
    assert(street_fire_path(from,to));
    links[1].NextColList=0;
    obstacles[1].Y1=obstacles[1].Y2=256;
    assert(street_fire_path(from,to));
    obstacles[1].Y1=obstacles[1].Y2=0;
    gap_count=1;
    gaps[0]=(Gap){.owner=9,.vector=1,.p={1280,0,1408},.uz=1,.half=115,.ready=412};
    env_tick=412;
    assert(street_fire_path(from,to) && street_fire_path(to,from));
    gaps[0].p.y=53;assert(!street_fire_path(from,to));gaps[0].p.y=0;
    gaps[0].p.z+=120;assert(!street_fire_path(from,to));gaps[0].p.z-=120;
    pool[9].U.UObject.Object=77;assert(!street_fire_path(from,to));pool[9].U.UObject.Object=0;
    obstacles[2]=obstacles[1];obstacles[2].X1=obstacles[2].X2=1344;
    links[2]=(struct ColVectList){.Vect=2,.Object=9};
    links[1].NextColList=2;
    assert(!street_fire_path(from,to));
    links[1].NextColList=0;
    puts("PASS street fire checks both cells, passable edges, height, live breach and second wall");

    // At turn 12 a still falling panel must protect the utility on the other side.
    // A blocked direction does not consume the one available spread in rain.
    for(int wet=0;wet<=1;wet++)for(int open=0;open<=1;open++){
        memset(street,0,sizeof street);
        env_gust=env_live=env_spread=env_bursts=0;
        env_weather=wet?MWeathr_Rainy:0;
        env_tick=400;
        gaps[0].ready=open?412:413;
        street[to].charge=1;
        light_street(from,0);
        env_tick+=11;street_fires_step();
        assert(!env_spread && !env_bursts && street[to].charge);
        env_tick++;street_fires_step();
        assert(env_spread==(wet?1:2) && env_bursts==open);
        assert(!!street[to].fire==open && !!street[to].burst==open && street[to].charge==!open);
        assert(!!street[from+128].fire==(!wet || !open));
        assert(!!street[from-1].fire==(!wet && !open));
        env_tick++;street_fires_step();
        assert(env_spread==(wet?1:2) && !!street[to].fire==open);
    }
    puts("PASS intact panel protects charged street, open gap transmits fire, dry and rainy wind fallback");
}
static void test_street_burnout(void){
    const int weather[]={MWeathr_Sunny,MWeathr_Rainy,MWeathr_Snowy};
    const int duration[]={92,48,60};
    NavPoint start={1152,1408},end={1408,1408};
    int k=city_index(end.x,end.z),portal;
    memset(test_map,0,sizeof test_map);
    gap_count=0;env_on=1;
    for(int i=0;i<3;i++){
        memset(street,0,sizeof street);
        env_tick=200;env_weather=weather[i];env_live=0;
        light_street(k,2);
        street[k].rubble=env_tick;
        for(int age=0;age<=duration[i]+50;age++,env_tick++){
            street_fires_step();
            int live=age<duration[i];
            assert(env_live==live && street_burning(k)==live);
            assert(touches_fire((PanelPoint){end.x,0,end.z})==live);
            assert(nav_safe(end)==!live);
            float cost=nav_edge(pool+4,start,end,&portal);
            assert(live?cost<0:cost>256); // Rubble still slows an otherwise open route.
            if(age<duration[i]+50){
                light_street(k,0);
                assert(street[k].fire==200 && street[k].depth==2 && env_live==live);
            }
        }
        assert(!street[k].fire && street[k].rubble==200);
        light_street(k,0);
        assert(street_burning(k) && !nav_safe(end) && env_live==1);
        printf("PASS street reopens at %d, rubble remains, reignition blocked for 50 turns\n",duration[i]);
    }
}
static void test_street_smoke(void){
    const int weather[]={MWeathr_Sunny,MWeathr_Rainy,MWeathr_Snowy};
    float peak=0;
    int bends=0;
    memset(test_map,0,sizeof test_map);
    for(int m=0;m<3;m++)for(int map=1;map<=12;map++){
        current_map=map;
        env_weather=weather[m];
        int k=city_index(4096,4096)+map;
        unsigned duration=burn_time();
        StreetPuff prev[128]={0};
        int remaining=SMOKE_PUFFS;
        for(unsigned age=0;age<=duration+SMOKE_LIFE;age++){
            env_tick=80+age;
            int count=0;
            for(int j=0;j<SMOKE_PUFFS;j++){
                StreetPuff p;
                if(!street_puff(k,age,j,&p))continue;
                int elapsed=lrintf(SMOKE_LIFE*p.t);
                unsigned born=age-elapsed;
                assert(born<duration && p.t>=0 && p.t<1 && p.opacity>0 && p.opacity<=.72f);
                if(elapsed){
                    StreetPuff q=prev[born];
                    assert(q.opacity>0 && q.pos.y<p.pos.y);
                    float step=hypotf(p.pos.x-q.pos.x,p.pos.z-q.pos.z);
                    assert(step<17);
                    peak=SDL_max(step,peak);
                    if(!(env_tick%36))bends++;
                    if(age>=duration+3)assert(p.opacity<q.opacity);
                }
                prev[born]=p;
                count++;
            }
            if(age==duration)assert(count>=7);
            if(age>=duration){assert(count<=remaining);remaining=count;}
        }
        assert(!remaining);
    }
    assert(bends);
    printf("PASS drifting smoke, dry/rain/snow, 12 maps, %d gust boundary samples, peak step %.2f, no new puffs after burnout\n",bends,peak);
}
