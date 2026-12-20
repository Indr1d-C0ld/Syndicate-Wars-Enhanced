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
