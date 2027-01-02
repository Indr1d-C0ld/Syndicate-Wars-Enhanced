// SPDX-License-Identifier: GPL-2.0-or-later
static void walking_party(int count){
    clean_street();
    const int offset[]={0,144,-144,212};
    for(int i=0;i<count;i++){
        struct Thing *t=passer(2+i,8200,8320+offset[i]);
        t->U.UPerson.Angle=2;
    }
    for(int sample=0;sample<=3;sample++){
        env_tick=120+sample*4;
        for(int i=0;i<count;i++)pool[2+i].X=(8200+80*sample)*256;
        civil_turn();
        if(sample<3)assert(!social.active);
    }
}
static void test_company(void){
    walking_party(4);
    int party=civil_member(2);
    assert(party && social.active==1 && social.pairs==1 && social.trios==1);
    assert(civil_together(2,3) && civil_together(3,4) && !civil_member(5));
    assert(civil_parties[party].count==3 && !civil_together(2,2));
    pool[2].U.UPerson.Within=1;env_tick++;civil_turn();
    assert(!civil_member(2) && civil_together(3,4) && civil_parties[party].count==2);
    pool[3].Flag|=TngF_Persuaded;env_tick++;civil_turn();
    assert(!social.active && !civil_member(4) && !social.losses);
    walking_party(2);
    pool[3].U.UPerson.UniqueID++;pool[3].State=PerSt_DEAD;
    assert(!civil_together(2,3));
    env_tick++;civil_turn();assert(!social.active && !social.losses && !runs);
    walking_party(2);reset_civilians();
    assert(!social.active && !civil_member(2) && !civil_member(3));
    puts("PASS civil pairs and trios after sustained walking, cap, succession, persuasion, slot reuse and mission reset");
    for(int mode=0;mode<6;mode++){
        clean_street();
        struct Thing *a=passer(2,8192,8220),*b=passer(3,8192,8420);
        a->U.UPerson.Angle=b->U.UPerson.Angle=2;
        if(mode==1)b->U.UPerson.Angle=6;
        if(mode==2)b->U.UPerson.Within=1;
        if(mode==3){
            obstacles[1]=(struct ColVect){.X1=8000,.X2=9200,.Z1=8300,.Z2=8300};
            links[1]=(struct ColVectList){.Object=1,.Vect=1};
            for(int i=0;i<4;i++)test_map[city_index(8192+256*i,8300)].ColHead=1;
        }
        if(mode==4)civil_protect_person(2);
        for(int i=0;i<7;i++){
            env_tick=120+4*i;
            if(mode)a->X+=64*256;
            if(mode)b->X+=(mode==1?-64:64)*256;
            if(mode==5 && !(i%2))b->U.UPerson.UniqueID++;
            civil_turn();
            assert(!social.active);
        }
    }
    puts("PASS civil stationary queues, opposite walkers, restricted area, wall, objective and changing identity cannot bond");
}
static void test_party_alarm(void){
    walking_party(2);
    struct Thing *a=pool+2,*b=pool+3;
    int x=a->X>>8,z=a->Z>>8;
    passer(4,x+48,z);passer(5,x-80,z);
    assert(civil_begin(2,x-640,z,CIV_IMPACT,NULL));
    env_tick+=4;civil_turn();
    assert(civil_flights[3].running && civil_flights[4].running && !civil_flights[5].running);
    assert(social.alerts==1 && runs==3);
    env_tick+=4;civil_turn();assert(runs==3);
    walking_party(2);
    b->Flag|=TngF_Destroyed;b->State=PerSt_DIEING;
    passer(4,x+64,z);
    env_tick++;civil_turn();
    assert(!social.active && social.losses==1 && runs==1 && civil_flights[2].cause==CIV_WITNESS);
    assert(civil_memories[2].place[0].p.z==b->Z/256.f);
    b->State=PerSt_DEAD;env_tick+=4;civil_turn();
    assert(social.losses==1 && runs==1 && !civil_flights[4].running);
    walking_party(2);
    b->Flag2|=TgF2_KnockedOut;env_tick++;civil_turn();
    assert(!social.active && !social.losses && !runs);
    puts("PASS civil companions get one existing alarm slot, a witnessed loss is remembered once and cannot relay");

    walking_party(3);
    pool[4].X=a->X+800*256;
    a->Flag|=TngF_Destroyed;a->State=PerSt_DEAD;
    env_tick++;civil_turn();
    assert(social.losses==1 && civil_together(3,4) && !civil_member(2));
    assert(civil_flights[3].running && !civil_flights[4].running);
    assert(civil_memories[3].place[0].seen==env_tick && !civil_memories[4].place[0].seen);
    assert(!civil_links[4].seen && civil_parties[civil_member(4)].id[0]==3);
    env_tick+=4;civil_turn();assert(runs==1 && social.losses==1);
    puts("PASS civil trio loses its leader, only the close witness reacts and the other pair forgets the old trail");
}
static void test_party_reunion(void){
    walking_party(2);
    struct Thing *a=pool+2,*b=pool+3;
    b->X=a->X-560*256;b->Z=a->Z;b->U.UPerson.Angle=6;
    a->Flag|=TngF_DangerFlee;
    env_tick+=4;civil_turn();
    assert(social.splits==1 && !social.turns && b->U.UPerson.Angle==6);
    a->Flag&=~TngF_DangerFlee;env_tick+=4;civil_turn();
    assert(social.turns==1 && b->U.UPerson.Angle==2);
    int dx=32*256,dz=0;
    civil_group_stride(a,&dx,&dz);
    assert(dx==24*256 && !dz);
    b->X=a->X-200*256;
    env_tick+=4;civil_turn();
    assert(social.reunions==1 && social.returns==1 && !civil_links[3].apart);
    dx=32*256;civil_group_stride(a,&dx,&dz);
    assert(dx==32*256);
    b->X=a->X-560*256;
    env_tick+=4;civil_turn();
    NavPoint seen=civil_links[3].last;
    a->X+=1600*256;b->U.UPerson.Angle=6;
    env_tick+=4;civil_turn();
    assert(civil_links[3].last.x==seen.x && b->U.UPerson.Angle==2);
    b->U.UPerson.Angle=6;
    env_tick+=24;civil_turn();
    assert(b->U.UPerson.Angle==6 && civil_together(2,3));
    env_tick+=68;civil_turn();
    assert(!civil_member(2) && !civil_member(3) && social.expired==1 && !social.losses);
    puts("PASS civil flight wins, safe reunion, temporary pace, last visible position, 24-turn search and 96-turn separation");

    walking_party(2);
    b->X=a->X-560*256;b->Z=a->Z;
    for(int age=0;age<=144;age+=4){
        env_tick+=4;civil_turn();
        dx=32*256;civil_group_stride(a,&dx,&dz);
        assert(dx==(age<24?24:32)*256);
        assert(civil_together(2,3)==(age<144));
    }
    assert(social.expired==1 && !social.active && !social.reunions);
    b->X=a->X;b->Z+=144*256;
    for(int age=4;age<=60;age+=4){
        a->X+=64*256;b->X+=64*256;env_tick+=4;civil_turn();
        assert(civil_together(2,3)==(age==60));
    }
    puts("PASS civil visible separation expires at 144 turns, pace recovers after 24 and new bonds require rest and fresh steps");
}
