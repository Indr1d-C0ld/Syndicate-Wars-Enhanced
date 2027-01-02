// SPDX-License-Identifier: GPL-2.0-or-later
static void test_civil_meet(void){
    clean_street();
    int x=8320,z=8320,k=city_index(x,z);
    struct Thing *t=passer(2,x,z);
    struct Thing before=*t;
    NavPoint here=nav_pos(t),east={x+512,z};
    for(int dir=0;dir<8;dir++){
        NavPoint b=civil_ahead(here,dir);
        NavPoint goal={x+3*(b.x-x),z+3*(b.z-z)};
        assert(civil_meet_angle(t,goal,NULL)==dir);
    }
    assert(civil_meet_angle(t,(NavPoint){x+240,z},NULL)==-1);
    assert(civil_meet_angle(t,(NavPoint){x+1280,z},NULL)==2);
    assert(civil_meet_angle(t,(NavPoint){x+1281,z},NULL)==-1);
    // Both diagonals keep enough space. Prefer the smaller turn.
    assert(civil_meet_angle(t,(NavPoint){x+260,z},NULL)==1);
    assert(!memcmp(&before,t,sizeof before));
    t->U.UPerson.Angle=4;
    assert(civil_meet_angle(t,(NavPoint){x+260,z},NULL)==3);
    civil_remember(2,x+600,z);
    assert(civil_meet_angle(t,east,NULL)==-1);
    env_tick+=civil_duration(t);
    assert(civil_meet_angle(t,east,NULL)==2);
    puts("PASS civil reunion headings, range, personal space, heading continuity, memory and no actor edits");

    clean_street();
    t=passer(2,x,z);
    Uint8 forecast[128*128]={0};
    forecast[k+1]=1;
    assert(civil_meet_angle(t,east,forecast)==1);
    forecast[k+129]=forecast[k-127]=1;
    assert(civil_meet_angle(t,east,forecast)==-1);
    // A three-unit offset clips the east tile before entering the diagonal.
    forecast[k+129]=forecast[k-127]=0;
    t->X=(x+3)*256;
    NavPoint diagonal={x+515,z+512};
    assert(civil_meet_angle(t,diagonal,NULL)==1);
    assert(civil_meet_angle(t,diagonal,forecast)==0 && forecast[k+1]);
    street[k+1].rubble=env_tick;
    assert(civil_meet_angle(t,diagonal,NULL)==0);
    street[k+1].rubble=0;
    test_map[k+1].Texture=1;
    assert(civil_meet_angle(t,diagonal,NULL)==0);
    test_map[k+1].Texture=0;
    t->X=x*256;
    light_street(k+2,0);
    assert(civil_meet_angle(t,(NavPoint){x+768,z},NULL)==-1);
    assert(civil_meet_angle(t,(NavPoint){x-768,z},NULL)==6);
    light_street(k-1,0);
    assert(civil_meet_angle(t,(NavPoint){x-768,z},NULL)==-1);
    puts("PASS civil reunion declines forecast, clipped rubble, water and visible fire at either end");

    clean_street();
    t=passer(2,x,z);
    city_stats.groups=1;
    wrecks[0]=(Wreck){.born=env_tick,.count=1,.chip={{x+160,z,0,0}}};
    assert(civil_meet_angle(t,east,NULL)==1);
    wrecks[0]=(Wreck){0};city_stats.groups=0;
    obstacles[1]=(struct ColVect){.X1=x+70,.X2=x+70,.Z1=z-300,.Z2=z+300};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    test_map[k].ColHead=1;
    assert(civil_meet_angle(t,east,NULL)==-1);
    puts("PASS civil reunion skirts debris and declines a solid wall");
    clean_street();
}
