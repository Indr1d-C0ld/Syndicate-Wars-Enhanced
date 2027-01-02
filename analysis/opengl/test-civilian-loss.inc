// SPDX-License-Identifier: GPL-2.0-or-later
static void test_civil_loss(void){
    clean_street();
    struct Thing *a=passer(2,8192,8192),*b=passer(3,8448,8192);
    int uid=b->U.UPerson.UniqueID;
    b->Flag=TngF_DangerFlee;
    assert(!civil_loss_confirmed(b,uid));
    b->Health=0;b->Flag=TngF_Destroyed;
    assert(!civil_loss_confirmed(b,uid));
    b->State=PerSt_PERSON_BURNING;assert(!civil_loss_confirmed(b,uid));
    b->State=PerSt_DIEING;b->Flag=0;assert(!civil_loss_confirmed(b,uid));
    b->Flag=TngF_Destroyed;assert(civil_loss_confirmed(b,uid));
    b->State=PerSt_DEAD;assert(civil_loss_confirmed(b,uid));
    assert(!civil_witness_loss(2,3,uid+1));
    struct Thing body=*b;
    for(int n=0;n<9;n++){
        *b=body;
        switch(n){
        case 0:b->Type=TT_VEHICLE;break;
        case 1:b->Flag2=TgF2_KnockedOut;break;
        case 2:b->Flag2=TgF2_ExistsOffMap;break;
        case 3:b->Flag|=TngF_Persuaded;break;
        case 4:b->Flag|=TngF_InVehicle;break;
        case 5:b->Y=151*32;break;
        case 6:b->U.UPerson.OnFace=1;break;
        case 7:b->X=(8192+641)*256;break;
        case 8:b->SubType=SubTT_PERS_AGENT;break;
        }
        assert(!civil_witness_loss(2,3,uid));
    }
    *b=body;
    a->U.UPerson.Within=1;assert(!civil_witness_loss(2,3,uid));a->U.UPerson.Within=0;
    obstacles[1]=(struct ColVect){.X1=8330,.X2=8330,.Z1=7900,.Z2=8450};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    test_map[city_index(8330,8192)].ColHead=1;
    assert(!civil_witness_loss(2,3,uid) && !runs && !civil_last_seen);
    puts("PASS civil loss identity, confirmed death, reversible burning, unavailable actors, range, height and walls");
    clean_street();
    a=passer(2,8192,8192);*b=body;
    b->X=(8192+640)*256;
    passer(4,8096,8192);
    assert(civil_witness_loss(2,3,uid) && runs==1);
    assert(civil_flights[2].cause==CIV_WITNESS && civil_memories[2].place[0].p.x==8832);
    env_tick+=CIV_WAVE_DELAY;civil_turn();assert(runs==1);
    a->Flag&=~TngF_DangerFlee;env_tick++;civil_turn();
    assert(civil_witness_loss(2,3,uid) && runs==1 && !civil_running);
    assert(civil_memories[2].place[0].seen==env_tick);
    clean_street();
    a=passer(2,8192,8192);*b=body;
    a->Flag=TngF_DangerFlee;a->U.UPerson.RecoilTimer=28;
    assert(civil_witness_loss(2,3,uid) && !runs && !civil_running);
    assert(a->U.UPerson.RecoilTimer==28 && civil_memories[2].place[0].seen==env_tick);
    a->Flag=0;a->U.UPerson.RecoilTimer=0;env_tick++;
    light_street(city_index(8192,8192),0);
    assert(civil_witness_loss(2,3,uid) && !runs);
    civil_turn();assert(runs==1 && civil_flights[2].cause==CIV_FIRE);
    puts("PASS civil loss remembered without relay, cooldown bypass or replacement of native flight and direct threats");
    clean_street();
}
