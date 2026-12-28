// Runs inside arc_selftest's temporary directory, before state restoration.
{
    int old_playable=playable_agents;
    playable_agents=4;
    for(int i=0;i<32;i++)cryo_agents.RandomName[i]=i+1;
    career_clear();arc_tab=2;
    arc_key(SDLK_n);arc_key(SDLK_a);arc_key(SDLK_7);arc_key(SDLK_RETURN);
    CHECK(!strcmp(callsign(0),"A7") && archive.date[80]);
    arc_key(SDLK_n);arc_key(SDLK_x);arc_key(SDLK_ESCAPE);
    CHECK(!strcmp(callsign(0),"A7"));
    arc_key(SDLK_r);arc_key(SDLK_m);arc_key(SDLK_v);arc_key(SDLK_t);
    CHECK(member(0)->role==1 && member(0)->module==1 && !career_power(0,DMG_UZI,0));
    arc_key(SDLK_d);CHECK(staff_damage);
    arc_key(SDLK_n);arc_key(SDLK_d);
    CHECK(staff_damage && staff_edit && !strcmp(staff_text,"A7D"));
    arc_key(SDLK_ESCAPE);arc_key(SDLK_RIGHT);
    CHECK(arc_agent==1 && staff_damage);
    arc_key(SDLK_LEFT);arc_key(SDLK_d);
    CHECK(!arc_agent && !staff_damage && !strcmp(callsign(0),"A7"));
    int face=visage(0);
    cryo_agents.RandomName[0]=2;cryo_agents.RandomName[1]=1;
    CHECK(!strcmp(callsign(1),"A7") && visage(1)==face && !*member(0)->alias);
    cryo_agents.RandomName[0]=1;cryo_agents.RandomName[1]=2;
    ingame.DisplayMode=DpM_ENGINEPLY;
    struct Thing *agent=arc_person(0);
    struct Thing target={.Type=TT_PERSON,.SubType=SubTT_PERS_AGENT};
    target.U.UPerson.Group=(ingame.MyGroup+1)&PEOPLE_GROUPS_INDEX_MASK;
    target.U.UPerson.EffectiveGroup=ingame.MyGroup;
    target.SubType=SubTT_PERS_BRIEFCASE_M;
    career_action(agent,&target,1);
    CHECK(duty[0].voices==1 && !duty_parts(0));
    target.SubType=SubTT_PERS_AGENT;
    target.U.UPerson.Group=ingame.MyGroup;
    career_action(agent,&target,1);
    CHECK(duty[0].voices==2 && !duty_parts(0));
    target.U.UPerson.Group=(ingame.MyGroup+1)&PEOPLE_GROUPS_INDEX_MASK;
    career_action(agent,&target,1);
    CHECK(duty[0].voices==3 && duty_parts(0)==1 && !duty[0].kills);
    duty[0].kills=4;
    CHECK(duty_parts(0)==4 && !duty_parts(1));
    duty[0]=(Sortie){0};
    target.U.UPerson.EffectiveGroup=ingame.MyGroup+1;
    career_action(agent,&target,0);career_action(agent,&target,1);
    CHECK(duty[0].kills==1 && duty[0].voices==1);
    career_finish(&pl,0);
    CHECK(!member(0)->xp && !duty[0].kills && !duty_parts(0) && !laboratory.parts);
    {
        Career original=*member(0);
        for(int rank=1;rank<=5;rank++){
            member(0)->xp=levels[rank]-100;
            CHECK(grade(member(0))==rank-1 && victory_xp(0)==levels[rank]);
            CHECK(grade_for_xp(victory_xp(0))==rank && career_bar(rank-1,victory_xp(0))==392);
            if(rank>1){
                member(0)->xp--;
                CHECK(grade_for_xp(victory_xp(0))==rank-1 && career_bar(rank-1,victory_xp(0))<392);
            }
        }
        duty[0]=(Sortie){.kills=7,.voices=9};
        member(0)->xp=974;
        CHECK(victory_xp(0)==1164 && grade_for_xp(victory_xp(0))==4 && career_bar(3,1164)==392);
        CHECK(member(0)->xp==974 && grade(member(0))==3 && duty[0].kills==7 && duty[0].voices==9);
        member(0)->xp=9999999;
        CHECK(victory_xp(0)==10000000 && career_bar(5,victory_xp(0))==392);
        *member(0)=original;duty[0]=(Sortie){0};
    }
    laboratory.parts=9994;
    for(int i=0;i<3;i++){
        career_action(agent,&target,0);career_action(agent,&target,1);
        Uint32 forecast=victory_xp(0);
        career_finish(&pl,1);
        CHECK(member(0)->xp==forecast);
        CHECK(laboratory.parts==(i?9999u:9997u) && !duty_parts(0));
    }
    fprintf(stderr,"GL career victory XP forecast, five promotions, action and XP caps checked\n");
    laboratory.parts=0;
    fprintf(stderr,"GL career faction persuasion, civilian exclusion, shared salvage cap and reset checked\n");
    CHECK(member(0)->xp==354 && grade(member(0))==2 && member(1)->xp==300);
    CHECK(career_hit(agent,&target,100,DMG_UZI)==118 && career_hit(&target,agent,100,DMG_UZI)==104);
    CHECK(career_hit(agent,agent,100,DMG_UZI)==100);
    {
        Career original=*member(0);
        arc_key(SDLK_d);
        CHECK(staff_damage && !memcmp(&original,member(0),sizeof original));
        // In the absence of powered implants and trauma the panel should
        // match both directions of an actual 100-point hit.
        for(int r=0;r<6;r++)for(int role=0;role<6;role++)for(int m=0;m<4;m++){
            member(0)->xp=levels[r];member(0)->role=role;member(0)->module=m;
            for(unsigned c=0;c<SDL_arraysize(damage_columns);c++){
                int type=damage_columns[c].type;
                CHECK(100+career_power(0,type,0)==career_hit(agent,&target,100,type));
                CHECK(100+career_power(0,type,1)==career_hit(&target,agent,100,type));
            }
            for(int in=0;in<2;in++){
                CHECK(career_power(0,DMG_MINIGUN,in)==career_power(0,damage_columns[0].type,in));
                CHECK(career_power(0,DMG_BEAM,in)==career_power(0,damage_columns[2].type,in));
                CHECK(career_power(0,DMG_ELLASER,in)==career_power(0,damage_columns[2].type,in));
            }
        }
        member(0)->xp=974;member(0)->role=4;member(0)->module=2;
        CHECK(career_power(0,damage_columns[1].type,0)==25 && career_power(0,damage_columns[0].type,1)==5);
        CHECK(career_power(0,damage_columns[3].type,0)==-4 && career_power(0,damage_columns[4].type,1)==0);
        *member(0)=original;arc_key(SDLK_d);CHECK(!staff_damage);
        fprintf(stderr,"GL career damage table, 144 rank, role and module combinations checked against hits\n");
    }
    arc_key(SDLK_r);CHECK(member(0)->role==1);
    member(0)->role=2;CHECK(career_persuasion(agent,100)==85);
    member(0)->role=1;CHECK(career_persuasion(agent,100)==100);
    career_badges();CHECK(archive.date[82] && archive.date[87]);
    {
        struct Thing patient={.Type=TT_PERSON,.Health=25};
        patient.U.UPerson.MaxHealth=100;
        PlayerInfo sortie={0};sortie.MyAgent[0]=&patient;
        Career initial=*member(0);
        CHECK(squad_care(&sortie)==1 && projected_wounds(&sortie,0,1)==2);
        patient.Health=26;CHECK(projected_wounds(&sortie,0,1)==1);
        patient.Health=50;CHECK(projected_wounds(&sortie,0,1)==1);
        patient.Health=51;CHECK(!projected_wounds(&sortie,0,1) && !wounds[staff_id(0)]);
        patient.Health=25;
        recovery_step(&sortie);
        CHECK(stride_penalty(0)==12);
        career_file(6,1);career_file(6,0);
        CHECK(!staff_fault && wounds[staff_id(0)]==2);
        cryo_agents.RandomName[0]=2;cryo_agents.RandomName[1]=1;
        CHECK(stride_penalty(1)==12 && !stride_penalty(0));
        cryo_agents.RandomName[0]=1;cryo_agents.RandomName[1]=2;
        member(0)->xp=650;member(0)->role=2;
        CHECK(stride_penalty(0)==6);
        // Compare both clinic scenarios to real mission settlement, including
        // a reserve agent. A fresh hit prevents healing only in its own zone.
        body_of(0)->trauma[0]=3;body_of(0)->trauma[1]=2;
        bus[0].injured=1u<<1;
        CareRemainder ordinary=care_after_win(care_start(0,0),0,1);
        patient.Health=100;recovery_step(&sortie);
        CHECK(wounds[staff_id(0)]==1);
        CHECK(ordinary.grade==body_of(0)->trauma[0] && ordinary.left==wounds[staff_id(0)] &&
              ordinary.cost==2100 && body_of(0)->trauma[1]==2);
        bus[0].injured=0;
        member(0)->role=3;wounds[staff_id(1)]=2;
        body_of(1)->trauma[0]=3;
        CareRemainder supported=care_after_win(care_start(1,0),0,2);
        CHECK(squad_care(&sortie)==2 && !projected_wounds(&sortie,1,2));
        patient.Health=25;CHECK(projected_wounds(&sortie,0,2)==2);
        patient.Health=0;CHECK(squad_care(&sortie)==1 && projected_wounds(&sortie,1,1)==1);
        patient.Health=100;
        recovery_step(&sortie);
        CHECK(!stride_penalty(0) && !stride_penalty(1));
        CHECK(!body_of(0)->trauma[0] && !body_of(0)->trauma[1] &&
              supported.grade==body_of(1)->trauma[0] && supported.left==wounds[staff_id(1)] &&
              supported.cost==600);
        body_of(1)->trauma[0]=0;
        member(0)->role=1;cycle_gun[0][0].heat=50;workshop_step(0);
        CHECK(cycle_gun[0][0].heat==36);
        cycle_gun[0][0]=(GunCycle){0};
        int original=agent->U.UPerson.CurrentWeapon;
        member(0)->role=4;agent->U.UPerson.CurrentWeapon=WEP_LONGRANGE;
        tuning(0,2)->wear=600;workshop_fired(agent,WEP_LONGRANGE);
        CHECK(!cycle_gun[0][2].jam);
        cycle_gun[0][2]=(GunCycle){0};*tuning(0,2)=(Tuning){0};
        member(0)->role=5;agent->U.UPerson.CurrentWeapon=WEP_UZI;
        tuning(0,0)->load=1;workshop_fired(agent,WEP_UZI);
        CHECK(tuning(0,0)->wear==2);
        cycle_gun[0][0]=(GunCycle){0};*tuning(0,0)=(Tuning){0};
        agent->U.UPerson.CurrentWeapon=original;*member(0)=initial;
        fprintf(stderr,"GL career wounds, reserve, recovery and five veteran roles checked\n");
    }
    #include "workshop_test.inc"
    ingame.DisplayMode=DpM_PURPLEMNU;
    #include "cyber_test.inc"
    career_file(6,1);career_clear();career_file(6,0);
    CHECK(!staff_fault && member(0)->xp==354 && !strcmp(member(0)->alias,"A7"));
    cryo_agents.RandomName[1]=77;career_file(6,0);
    CHECK(staff_fault==STAFF_READ_FAILED && staff_fault_slot==6 && !member(0)->xp);
    {
        size_t length=strlen(arc_file);
        // arc_file is a regular file, so a save beneath it cannot succeed.
        strcat(arc_file,"/nested");
        career_file(0,1);
        CHECK(staff_fault==STAFF_WRITE_FAILED && !staff_fault_slot && staff_rejected[6]);
        arc_file[length]=0;
        char path[1100],backup[1120],prior[1120],other[1100];
        snprintf(path,sizeof path,"%s.agents-6",arc_file);
        snprintf(other,sizeof other,"%s.agents-0",arc_file);
        snprintf(prior,sizeof prior,"%s.rejected-1",path);
        snprintf(backup,sizeof backup,"%s.rejected-2",path);
        CHECK(staff_rejected[6] && access(prior,F_OK)!=0);
        FILE *old=fopen(prior,"wb");
        CHECK(old!=NULL);
        if(old){fputc(42,old);fclose(old);}
        career_file(0,1);
        CHECK(!staff_fault && staff_rejected[6] && !staff_rejected[0]);
        career_file(6,1);
        CHECK(!staff_fault && !staff_rejected[6]);
        career_file(6,0);
        CHECK(!staff_fault && !member(0)->xp);
        old=fopen(prior,"rb");
        CHECK(old && fgetc(old)==42 && fgetc(old)==EOF);
        if(old)fclose(old);
        CHECK(!rename(backup,path));
        remove(prior);remove(other);
    }
    cryo_agents.RandomName[1]=2;career_file(6,0);
    CHECK(!staff_fault && member(0)->xp==354 && !strcmp(member(0)->alias,"A7"));
    fprintf(stderr,"GL career rejected sidecar preserved across slot changes, previous backup intact, recovery checked\n");
    char side[1100];snprintf(side,sizeof side,"%s.agents-6",arc_file);remove(side);
    struct Thing sample[4]={0};
    PlayerInfo testplayer=pl;
    for(int i=0;i<4;i++){
        testplayer.MyAgent[i]=sample+i;sample[i].Type=TT_PERSON;sample[i].SubType=SubTT_PERS_AGENT;
        if(i==0 || i==2)sample[i].Flag|=TngF_Destroyed;
    }
    career_finish(&testplayer,1);
    __real_cryo_update_agents_from_player(&testplayer);
    CHECK(cryo_agents.NumAgents==2 && staff_id(0)==2 && staff_id(1)==4);
    CHECK(member(0)->xp==400 && member(1)->xp==400 && !staff[1].xp && !staff[3].xp);
    career_clear();playable_agents=old_playable;
    struct {char tag[8];Uint32 date[80];Kit kits[4][3];} legacy={.tag="SWAR001"};
    legacy.date[79]=123;legacy.kits[3][2].role=5;
    FILE *prev=fopen(arc_file,"wb");
    if(prev){fwrite(&legacy,sizeof legacy,1,prev);fclose(prev);}
    arc_read_file();
    CHECK(!arc_fault && archive.date[79]==123 && !archive.date[80] && archive.kits[3][2].role==5);
    archive=copy;
    fprintf(stderr,"GL career validated identity, transfer, XP, modifiers, losses, sidecar and legacy archive\n");
}
