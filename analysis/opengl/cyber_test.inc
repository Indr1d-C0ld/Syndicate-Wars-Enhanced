{
    int old_screen=screentype;
    arc_key(SDLK_TAB);
    CHECK(arc_tab==3 && clinic_order(1));
    scanner_click(SDL_BUTTON_LEFT,21,68);CHECK(!clinic_zoom);
    scanner_click(SDL_BUTTON_LEFT,22,68);CHECK(clinic_zoom);
    scanner_click(SDL_BUTTON_LEFT,213,307);CHECK(!clinic_zoom);
    for(int view=0;view<3;view++){
        clinic_view=view;
        for(int z=0;z<5;z++){
            clinic_confirm=1;
            scanner_click(SDL_BUTTON_RIGHT,22+scan_x(z),68+scan_y[z]);
            CHECK(clinic_zone==z && !clinic_confirm);
        }
    }
    clinic_view=0;
    scanner_click(SDL_BUTTON_RIGHT,22+47,68+103);CHECK(clinic_zone==1);
    scanner_click(SDL_BUTTON_RIGHT,23,69);CHECK(clinic_zone==1);
    clinic_lab=1;branch=SPINE;clinic_select();clinic_zoom=1;
    scanner_click(SDL_BUTTON_RIGHT,212,68+2*(103-40));CHECK(branch==ARMS && clinic_zone==1);
    clinic_view=2;branch=SPINE;clinic_select();
    scanner_click(SDL_BUTTON_RIGHT,118,68+2*(79-40));CHECK(branch==SPINE && clinic_zone==2);
    scanner_click(SDL_BUTTON_RIGHT,118,68+2*(143-40));CHECK(branch==SHELL && clinic_zone==4);
    clinic_zoom=clinic_view=clinic_lab=branch=0;
    screentype=SCRT_CRYO;research.ModsCompleted=0;
    clinic_zone=2;clinic_select();
    CHECK(clinic_order(1) && !implant_level(0,2));
    research.ModsCompleted=0xffff;
    clinic_zone=0;clinic_select();
    CHECK(clinic_order(1) && !implant_level(0,0));
    clinic_zone=2;clinic_select();
    ingame.Credits=0;CHECK(clinic_order(1) && !implant_level(0,2));
    ingame.Credits=999999;
    arc_key(SDLK_RETURN);CHECK(clinic_confirm && !implant_level(0,2));
    arc_key(SDLK_RETURN);
    CHECK(implant_level(0,2)==1 && ingame.Credits==999999-10*mod_defs[7].Cost);
    CHECK(cybmod_chest_level(&players[local_player_no].Mods[0])==1);
    arc_key(SDLK_SPACE);CHECK(aug[staff_id(0)].enabled==4 && drive_state(0,2)==1);
    #include "bionics_test.inc"
    clinic_zone=0;clinic_level=3;CHECK(clinic_order(1) && !implant_level(0,0));
    career_file(6,1);career_clear();career_file(6,0);
    CHECK(aug[staff_id(0)].recovery[2]==96 && aug[staff_id(0)].enabled==4);
    arc_key(SDLK_b);CHECK(!bus[0].reserve_mode);
    arc_key(SDLK_i);CHECK(!bus[0].solo);
    ingame.DisplayMode=DpM_ENGINEPLY;
    struct Thing keep=*agent;
    agent->U.UPerson.UMod.Mods=0x46db;
    agent->U.UPerson.MaxEnergy=1000;agent->U.UPerson.Energy=500;
    agent->U.UPerson.MaxHealth=100;agent->Health=60;
    agent->Flag|=TngF_PlayerAgent;
    bus[0]=(Bus){0};
    for(int i=0;i<95;i++)cyber_step();
    CHECK(aug[staff_id(0)].recovery[2]==1 && !drive_level(0,2));
    cyber_step();drive_pulse(0,agent);
    CHECK(drive_level(0,2)==3 && agent->U.UPerson.Energy==490);
    aug[staff_id(0)].enabled=31;drive_pulse(0,agent);
    CHECK(bus[0].online==31 && agent->U.UPerson.Energy==449);
    PulsePlan preview=pulse_plan(0,agent);
    CHECK(preview.mask==31 && preview.cost==41 && preview.demand==41);
    body_of(0)->fitted[CORE]=2;
    int chest_draw=circuit_cost(0,2,3);
    int rest=41-10;
    preview=pulse_plan(0,agent);
    CHECK(preview.cost==chest_draw+rest-rest/5 && preview.mask==31);
    bus[0].fault[2]=1;
    preview=pulse_plan(0,agent);
    CHECK(preview.cost==rest && preview.mask==27 && preview.demand==rest);
    CHECK(bus[0].online==31 && agent->U.UPerson.Energy==449 && bus[0].fault[2]==1);
    CHECK(ticks_to_pulse(0)==1);
    preview=plan_after_ticks(0,agent,ticks_to_pulse(0));
    CHECK(preview.mask==31 && preview.cost==chest_draw+rest-rest/5);
    bus[0].clock=1;bus[0].fault[2]=16;
    aug[staff_id(0)].recovery[3]=17;
    CHECK(ticks_to_pulse(0)==16);
    preview=plan_after_ticks(0,agent,ticks_to_pulse(0));
    CHECK(preview.mask==23 && bus[0].fault[2]==16 && aug[staff_id(0)].recovery[3]==17);
    for(int i=0;i<15;i++)cyber_step();
    CHECK(ticks_to_pulse(0)==1 && bus[0].online==31 && agent->U.UPerson.Energy==449);
    cyber_step();
    CHECK(bus[0].online==(unsigned)preview.mask && agent->U.UPerson.Energy==449-preview.cost);
    CHECK(!bus[0].fault[2] && aug[staff_id(0)].recovery[3]==1);
    aug[staff_id(0)].recovery[3]=0;bus[0].online=31;
    agent->U.UPerson.Energy=449;
    body_of(0)->fitted[CORE]=0;
    int dx=100,dz=-100;cyber_stride(agent,&dx,&dz);
    CHECK(dx==115 && dz==-115);
    CHECK(career_persuasion(agent,100)==82);
    CHECK(career_hit(&target,agent,100,DMG_LASER)==79);
    CHECK(career_hit(agent,&target,100,DMG_UZI)==127);
    Anatomy *body=body_of(0);
    body->fitted[CORE]=1;body->fitted[BLOOD]=1;
    body->wear[1]=11;bus[0].clock=63;agent->Health=42;
    cyber_step();CHECK(agent->Health==43 && body->wear[1]==10);
    body->fitted[SPINE]=2;body->fitted[MOTOR]=2;
    agent->U.UPerson.Energy=700;dx=100;dz=100;cyber_stride(agent,&dx,&dz);
    CHECK(dx==132 && dz==132);
    body->fitted[ARMS]=2;CHECK(career_hit(agent,&target,100,DMG_UZI)==135);
    body->fitted[MIND]=1;CHECK(career_persuasion(agent,100)==72);
    *body=(Anatomy){0};agent->Health=60;
    for(int grade=0;grade<=3;grade++){
        ink(239,74,63,24,19);trauma_marker(74,grade);
        int color=grade==1?254:222;
        CHECK(arc_buf[93][242]==arc_rgb[grade?color:19]);
        for(int i=0;i<3;i++)CHECK(arc_buf[93][248+12*i]==arc_rgb[i<grade?color:19]);
        for(int z=0;z<5;z++){
            body->trauma[z]=grade;
            CHECK(trauma_penalty(0,z)==(z<2?2*grade:0));
            body->trauma[z]=0;
        }
    }
    CHECK(stress_limit(1)==12 && stress_limit(2)==15 && stress_limit(3)==18 && stress_limit(4)==21);
    CHECK(stress_color(8,18)==142 && stress_color(9,18)==254);
    CHECK(stress_color(13,18)==254 && stress_color(14,18)==222);
    agent->U.UPerson.Angle=0;
    cyber_trauma(agent,75,DMG_UZI,0,0,100);
    CHECK(bus[0].stress[2]==16 && !bus[0].fault[2] && !body->wear[2]);
    cyber_trauma(agent,61,DMG_UZI,0,0,100);
    CHECK(!bus[0].stress[2] && bus[0].fault[2]==51 && body->wear[2]==2);
    *body=(Anatomy){0};bus[0]=(Bus){.online=31};
    for(int z=0;z<5;z++){
        int type=z==3?DMG_ELLASER:z==4?DMG_LASER:DMG_UZI;
        agent->U.UPerson.Angle=0;
        cyber_trauma(agent,100,type,z==1?100:0,z==0?-100:0,z==1?0:100);
        CHECK(body->wear[z]==12 && body->trauma[z]==1);
        if(z==3)CHECK(bus[0].fault[2]==16);
        CHECK(bus[0].fault[z] && drive_state(0,z)==2 && !drive_level(0,z));
        CHECK(bus[0].online==(z==MODGRP_BRAIN?0u:31u&~(1u<<z)));
        for(int i=0;i<160;i++)cyber_step();
        agent->U.UPerson.Energy=500;drive_pulse(0,agent);
        CHECK(drive_state(0,z)==5 && !bus[0].fault[z]);
    }
    agent->U.UPerson.Energy=105;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==105);
    clinic_zone=MODGRP_BRAIN;
    body->fitted[EYES]=2;
    arc_key(SDLK_p);CHECK(bus[0].priority==4 && !bus[1].priority);
    int single=circuit_cost(0,3,implant_level(0,3));
    agent->U.UPerson.Energy=99+single;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==99+single);
    preview=pulse_plan(0,agent);
    CHECK(!preview.mask && !preview.cost && preview.demand>single);
    agent->U.UPerson.Energy=100+single;
    preview=pulse_plan(0,agent);
    CHECK(preview.mask==8 && preview.cost==single && preview.demand>single && !bus[0].online);
    drive_pulse(0,agent);
    CHECK(bus[0].online==8 && agent->U.UPerson.Energy==100 && powered(0,EYES,2));
    agent->U.UPerson.Energy=100+single;bus[0].fault[3]=3;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==100+single);
    bus[0].fault[3]=0;agent->U.UPerson.Energy=500;drive_pulse(0,agent);
    CHECK(bus[0].online==31 && agent->U.UPerson.Energy==456);
    arc_key(SDLK_b);
    CHECK(drive_margin(0,agent)==206 && !bus[1].reserve_mode && bus[0].priority==4);
    agent->U.UPerson.Energy=250+single;
    CHECK(pulse_plan(0,agent).mask==8 && bus[0].online==31);
    drive_pulse(0,agent);
    CHECK(bus[0].online==8 && agent->U.UPerson.Energy==250);
    arc_key(SDLK_b);
    CHECK(!drive_margin(0,agent) && !pulse_plan(0,agent).mask && bus[0].online==8);
    agent->U.UPerson.Energy=499+single;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==499+single);
    agent->U.UPerson.Energy=544;drive_pulse(0,agent);
    CHECK(bus[0].online==31 && agent->U.UPerson.Energy==500);
    arc_key(SDLK_b);CHECK(!bus[0].reserve_mode && drive_margin(0,agent)==400);
    clinic_zone=MODGRP_LEGS;arc_key(SDLK_i);
    CHECK(bus[0].solo==1 && !bus[1].solo && bus[0].online==31 && bus[0].priority==4);
    int leg_cost=circuit_cost(0,0,implant_level(0,0));
    preview=pulse_plan(0,agent);
    CHECK(preview.mask==1 && preview.cost==leg_cost && preview.demand==leg_cost);
    drive_pulse(0,agent);
    CHECK(bus[0].online==1 && agent->U.UPerson.Energy==500-leg_cost);
    bus[0].fault[0]=1;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==500-leg_cost);
    bus[0].fault[0]=0;
    clinic_zone=MODGRP_BRAIN;arc_key(SDLK_i);CHECK(bus[0].solo==4);
    agent->U.UPerson.Energy=99+single;CHECK(!pulse_plan(0,agent).mask);
    arc_key(SDLK_i);CHECK(!bus[0].solo && aug[staff_id(0)].enabled==31 && bus[0].priority==4);
    agent->U.UPerson.Energy=500;CHECK(pulse_plan(0,agent).mask==31);
    arc_key(SDLK_i);arc_key(SDLK_SPACE);CHECK(!bus[0].solo && !bus[0].priority && !powered(0,EYES,2));
    arc_key(SDLK_i);CHECK(!bus[0].solo);
    arc_key(SDLK_p);CHECK(!bus[0].priority);
    body->fitted[EYES]=0;
    *agent=keep;
    ingame.DisplayMode=DpM_PURPLEMNU;screentype=old_screen;
    StaffFile v1={.tag="SWID001",.faction=background_type,.count=cryo_agents.NumAgents};
    memcpy(v1.names,cryo_agents.RandomName,32);v1.team[0]=*member(0);
    char path[1100];snprintf(path,sizeof path,"%s.agents-6",arc_file);
    Career others[3]={*member(1),*member(2),*member(3)};
    StaffFile invalid=v1;
    memcpy(invalid.tag,"SWID005",8);invalid.bodies[0].wear[1]=101;
    FILE *bad=fopen(path,"wb");
    if(bad){CHECK(fwrite(&invalid,sizeof invalid,1,bad)==1);fclose(bad);}
    career_file(6,0);CHECK(staff_fault && !wounds[staff_id(0)]);
    for(int b=0;b<BRANCHES;b++){
        for(unsigned bits=0;bits<8;bits++){
            Laboratory lab={.plans=bits<<(3*b),.parts=9999};
            int legal=bits==0 || bits==1 || bits==3 || (bits==7 && branch_count(b)==3);
            CHECK(valid_laboratory(lab)==legal);
        }
    }
    invalid.bodies[0].wear[1]=0;
    Laboratory cases[]={
        {.parts=10000}, {.plans=1u<<31}, {.plans=design_bit(CORE,2)},
        {.plans=7u<<(3*ARMS)}, {.plans=3u<<(3*CORE),.parts=9999}
    };
    for(int i=0;i<5;i++){
        invalid.lab=cases[i];
        bad=fopen(path,"wb");
        CHECK(bad!=NULL);
        if(bad){CHECK(fwrite(&invalid,sizeof invalid,1,bad)==1);fclose(bad);}
        career_file(6,0);
        if(i<4)CHECK(staff_fault && !laboratory.plans && !laboratory.parts && !member(0)->xp);
        else CHECK(!staff_fault && laboratory.plans==invalid.lab.plans && laboratory.parts==9999 && member(0)->xp==354);
    }
    fprintf(stderr,"GL bionics checked 64 research masks, invalid sidecars and valid reload\n");
    for(int version=2;version<=4;version++){
        StaffFile old=v1;
        old.tag[6]='0'+version;old.drives[0].enabled=3;old.guns[0][0].wear=625;
        old.recovery[0]=1;
        size_t length=version==2?offsetof(StaffFile,guns):version==3?offsetof(StaffFile,recovery):offsetof(StaffFile,lab);
        FILE *legacy=fopen(path,"wb");
        if(legacy){CHECK(fwrite(&old,length,1,legacy)==1);fclose(legacy);}
        wounds[staff_id(0)]=2;career_file(6,0);
        CHECK(!staff_fault && wounds[staff_id(0)]==(version==4) && aug[staff_id(0)].enabled==3);
        CHECK(tuning(0,0)->wear==(version>=3?625:0));
    }
    FILE *fixture=fopen(path,"wb");
    if(fixture){fwrite(&v1,offsetof(StaffFile,drives),1,fixture);fclose(fixture);}

    career_file(6,0);
    CHECK(!staff_fault && member(0)->xp==354 && !aug[staff_id(0)].enabled);
    for(int i=0;i<3;i++)*member(i+1)=others[i];
    arc_tab=2;clinic_zone=2;
    fprintf(stderr,"GL cyber clinic, recovery, five faults, energy, stride, hit, persuasion and migration checked\n");
}
