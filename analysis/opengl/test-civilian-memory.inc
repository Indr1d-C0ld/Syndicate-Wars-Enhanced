// SPDX-License-Identifier: GPL-2.0-or-later
static struct Thing *profile_passer(int profile){
    struct Thing *t=passer(2,8320,8320);
    for(int n=0;n<16;n++,t->U.UPerson.UniqueID++)
        if(civil_profile(t)==profile)return t;
    assert(0);
    return NULL;
}
static void test_memory(void){
    static const unsigned duration[]={224,112,160,192};
    NavPoint here={8320,8320},ahead={8512,8320};
    for(int i=0;i<CIV_PROFILES;i++){
        clean_street();
        struct Thing *t=profile_passer(i);
        unsigned start=env_tick;
        civil_remember(2,8640,8320);
        float risk=civil_risk(t,here,ahead);
        assert(risk>0 && civil_duration(t)==duration[i]);
        assert(!civil_risk(t,ahead,here));
        assert(!civil_risk(passer(3,8320,8320),here,ahead));
        t->Health=10;t->U.UPerson.Mood=-64;
        assert(civil_profile(t)==i);
        env_tick=start+duration[i]/2;
        float half=civil_risk(t,here,ahead);
        assert(half>0 && half<risk);
        env_tick=start+duration[i];
        assert(!civil_risk(t,here,ahead));
    }
    puts("PASS civil four stable profiles, personal and directional memory, fading and expiry at 224/112/160/192");
    clean_street();
    struct Thing *t=profile_passer(CIV_CAUTIOUS);
    CivilMemory *m=civil_memories+2;
    civil_remember(2,8640,8320);
    env_tick++;civil_remember(2,8680,8320);
    assert(!m->place[1].seen && m->place[0].seen==121);
    env_tick++;civil_remember(2,7950,8320);
    assert(m->place[1].p.x==8680 && civil_risk(t,here,ahead)>0);
    env_tick++;civil_remember(2,8320,8950);
    assert(m->place[1].p.x==7950 && !civil_risk(t,here,ahead));
    t->U.UPerson.UniqueID++;
    assert(!civil_risk(t,here,(NavPoint){8320,8710}));
    civil_remember(2,8600,8320);assert(!m->place[1].seen);
    reset_civilians();assert(!civil_last_seen && !m->place[0].seen);
    puts("PASS civil bursts update one place, third zone evicts oldest, slot reuse and mission reset");
}
static void test_memory_walk(void){
    clean_street();
    struct Thing *t=profile_passer(CIV_CAUTIOUS);
    t->U.UPerson.Angle=2;t->SubState=PCmd_WAND_TIME;
    t->U.UPerson.ComHead=10;t->U.UPerson.ComCur=12;
    civil_remember(2,8704,8320);
    struct Thing before=*t;
    civil_turn();
    assert(civil_stats.detours==1 && !runs && !civil_running);
    int angle=t->U.UPerson.Angle;
    assert(angle==0 || angle==4);
    before.U.UPerson.Angle=angle;assert(!memcmp(t,&before,sizeof before));
    env_tick++;civil_turn();assert(civil_stats.detours==1);
    // Closed shoulders and predicted fires are not acceptable detours.
    int k=city_index(8320,8320);
    t->U.UPerson.Angle=2;
    Uint8 forecast[128*128]={0};
    forecast[k+128]=forecast[k-128]=forecast[k+129]=forecast[k-127]=1;
    assert(!civil_detour(t,forecast));
    for(int n=-1;n<=1;n+=2){
        test_map[k+128*n].Texture=1;
        test_map[k+128*n+1].Texture=1;
    }
    assert(!civil_detour(t,NULL) && t->U.UPerson.Angle==2);
    memset(test_map,0,sizeof test_map);
    t->Flag=TngF_Persuaded;env_tick++;civil_turn();
    t->Flag=TngF_DangerFlee;env_tick++;civil_turn();
    t->Flag=0;t->U.UPerson.Within=2;env_tick++;civil_turn();
    t->U.UPerson.Within=0;t->SubState=PCmd_WAND_OBJV;env_tick++;civil_turn();
    t->SubState=PCmd_WAND_TIME;t->U.UPerson.RecoilTimer=1;env_tick++;civil_turn();
    assert(t->U.UPerson.Angle==2 && civil_stats.detours==1);
    t->U.UPerson.RecoilTimer=0;env_tick=120+224;civil_turn();
    assert(t->U.UPerson.Angle==2 && !runs && !civil_detour(t,NULL));
    puts("PASS civil return detour after danger, no oscillation, blind alley, forecast, orders, native flight and expiry");
    clean_street();
    t=profile_passer(CIV_IMPULSIVE);
    CivilExit run=civil_exit(t,7800,8320,NULL);
    assert(run.dx==384 && !run.dz);
    civil_remember(2,8704,8320);
    run=civil_exit(t,7800,8320,NULL);
    assert(run.dz && run.dx>=0);
    // An alley leaves only a single exit across the remembered spot.
    for(int n=1;n<=2;n++){
        int z=n==1?8272:8368;
        obstacles[n]=(struct ColVect){.X1=8160,.X2=8800,.Z1=z,.Z2=z};
        links[n]=(struct ColVectList){.Object=1,.Vect=n,.NextColList=n-1};
    }
    test_map[k].ColHead=2;
    run=civil_exit(t,7800,8320,NULL);
    assert(run.dx>0 && !run.dz);
    puts("PASS civil escape avoids remembered danger without vetoing the last way out");
}
static void test_hesitation(void){
    for(int i=0;i<CIV_PROFILES;i++){
        clean_street();
        struct Thing *t=profile_passer(i);
        assert(civil_begin(2,8120,8320,CIV_WITNESS,NULL));
        for(int n=0;n<=3;n++){
            int x=32*256,z=0;
            civil_stride(t,&x,&z);
            assert(!z && x==((i==CIV_HESITANT && n<3)?0:32*256));
            env_tick++;civil_turn();
        }
        assert(t->U.UPerson.RecoilTimer==50 && runs==1);
    }
    clean_street();
    struct Thing *t=profile_passer(CIV_HESITANT);
    civil_shot(8120,8,8192,8120,8,8448);civil_turn();
    assert(civil_flights[2].hesitate);
    civil_shot(8400,8,8192,8400,8,8448);env_tick++;civil_turn();
    int x=32*256,z=0;
    civil_stride(t,&x,&z);
    assert(x==32*256 && runs==1 && !civil_flights[2].hesitate);
    assert(civil_memories[2].place[0].p.x==8400 && civil_memories[2].place[1].p.x==8120);
    clean_street();t=profile_passer(CIV_HESITANT);
    assert(civil_begin(2,8120,8320,CIV_WITNESS,NULL));
    light_street(city_index(8320,8320),0);env_tick++;civil_turn();
    civil_stride(t,&x,&z);
    assert(x==32*256 && !civil_flights[2].hesitate);
    puts("PASS civil three-turn hesitation, nearby shot and live fire cancel it without restarting flight");
}
