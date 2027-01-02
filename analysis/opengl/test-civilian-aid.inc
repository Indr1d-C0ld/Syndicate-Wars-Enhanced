// SPDX-License-Identifier: GPL-2.0-or-later
static void test_civil_aid(void){
    clean_street();
    struct Thing *a=passer(2,9000,8300),*b=passer(5,8780,8300);
    struct Thing *near=passer(3,9064,8300);
    passer(4,9112,8300);
    // Both nearest observers are healthy. Choose profiles independent of
    // the ID assignment so that neither witness hesitates in this test.
    while(civil_profile(a)!=CIV_HELPFUL)a->U.UPerson.UniqueID++;
    while(civil_profile(b)!=CIV_HELPFUL)b->U.UPerson.UniqueID++;
    while(civil_profile(near)!=CIV_HELPFUL)near->U.UPerson.UniqueID++;
    assert(!civil_aid_priority(a,b));
    b->U.UPerson.MaxHealth=70;assert(!civil_aid_priority(a,b));
    b->Health=0;assert(!civil_aid_priority(a,b));
    b->Health=35;assert(civil_aid_priority(a,b));
    while(civil_profile(&pool[4])==CIV_HELPFUL)pool[4].U.UPerson.UniqueID++;
    assert(!civil_aid_priority(&pool[4],b));
    assert(civil_begin(2,8000,8300,CIV_IMPACT,NULL));
    env_tick+=CIV_WAVE_DELAY;civil_turn();
    CivilFlight *f=civil_flights+2;
    assert(f->peer==5 && civil_stats.aids==1 && civil_stats.starts[CIV_WITNESS]==2);
    assert(civil_flights[3].running && !civil_flights[4].running);
    struct Thing saved_a=*a,saved_b=*b;
    int x=32*256,z=0;
    civil_stride(a,&x,&z);
    assert(x==24*256 && !z && civil_stats.paced==1);
    assert(!memcmp(a,&saved_a,sizeof *a) && !memcmp(b,&saved_b,sizeof *b));
    puts("PASS civil helpful runner warns an injured witness first, shares pace without editing either actor");

    x=-32*256;civil_aid_stride(a,&x,&z);assert(x==-32*256);
    x=32*256;b->U.UPerson.RecoilDir^=128;
    civil_aid_stride(a,&x,&z);assert(x==32*256);
    *b=saved_b;b->X=9120*256;
    civil_aid_stride(a,&x,&z);assert(x==32*256);
    *b=saved_b;f->x=8600;
    civil_aid_stride(a,&x,&z);assert(x==32*256);
    f->x=8000;
    int k=city_index(9000,8300);
    light_street(k,0);
    civil_aid_stride(a,&x,&z);assert(x==32*256 && f->peer==5);
    street[k].fire=0;env_live=0;
    x=1;civil_aid_stride(a,&x,&z);assert(x==1 && !z && civil_stats.paced==1);
    x=32*256;
    for(int i=0;i<8;i++){
        *b=saved_b;f->peer=5;
        switch(i){
        case 0:b->U.UPerson.UniqueID++;break;
        case 1:b->Flag|=TngF_Persuaded;break;
        case 2:b->Flag&=~TngF_DangerFlee;break;
        case 3:b->Health=b->U.UPerson.MaxHealth;break;
        case 4:b->U.UPerson.Within=1;break;
        case 5:b->X=(9000-384)*256;break;
        case 6:env_tick=f->born+24;break;
        case 7:
            env_tick=f->born+CIV_WAVE_DELAY;
            obstacles[1]=(struct ColVect){.X1=8880,.X2=8880,.Z1=8100,.Z2=8500};
            links[1]=(struct ColVectList){.Object=1,.Vect=1};
            test_map[city_index(8880,8300)].ColHead=1;
            break;
        }
        civil_aid_stride(a,&x,&z);
        assert(!f->peer && x==32*256 && !z && civil_stats.paced==1);
    }
    puts("PASS civil aid keeps full speed near danger and ends on wall, separation, timeout, recovery or slot reuse");
    clean_street();
}
