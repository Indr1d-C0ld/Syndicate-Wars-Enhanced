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
    clinic_click(SDL_BUTTON_LEFT,467,312);CHECK(!bus[0].standby);
    arc_key(SDLK_u);CHECK(!bus[0].one_pulse);
    arc_key(SDLK_s);CHECK(!bus[0].standby);
    arc_key(SDLK_b);CHECK(!bus[0].reserve_mode);
    arc_key(SDLK_i);CHECK(!bus[0].solo);
    arc_key(SDLK_m);clinic_click(SDL_BUTTON_LEFT,479,46);CHECK(!bus[0].monitor);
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
    {
        PlayerInfo *player=&players[local_player_no];
        int direct=player->DirectControl[0];
        player->DirectControl[0]=agent->ThingOffset;
        Bus original=bus[0];
        int energy=agent->U.UPerson.Energy;
        arc_key(SDLK_o);CHECK(!bus[0].plain_view && !field_vision());
        SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F10,.mod=KMOD_LSHIFT}};
        CHECK(!field_visor_key(&key) && !bus[0].plain_view);
        for(int mode=1;mode<=3;mode++){
            body_of(0)->fitted[EYES]=mode;
            CHECK(field_vision()==mode);
            int draw=pulse_plan(0,agent).cost;
            arc_agent=1;
            int mods[]={0,KMOD_CTRL,KMOD_SHIFT|KMOD_ALT,KMOD_SHIFT|KMOD_CTRL,KMOD_SHIFT|KMOD_GUI,KMOD_SHIFT|KMOD_MODE};
            for(unsigned i=0;i<SDL_arraysize(mods);i++){
                key.keysym.mod=mods[i];CHECK(!field_visor_key(&key) && field_vision()==mode);
            }
            key.keysym.mod=KMOD_RSHIFT|KMOD_NUM;
            key.type=SDL_KEYUP;CHECK(!field_visor_key(&key) && field_vision()==mode);
            key.type=SDL_KEYDOWN;key.keysym.sym=SDLK_F9;CHECK(!field_visor_key(&key));
            key.keysym.sym=SDLK_F10;
            agent->Health=0;CHECK(!field_visor_key(&key) && !field_vision());
            agent->Health=60;
            ingame.DisplayMode=DpM_PURPLEMNU;CHECK(!field_visor_key(&key));
            ingame.DisplayMode=DpM_ENGINEPLY;
            CHECK(field_visor_key(&key) && !field_vision() && bus[0].plain_view);
            key.repeat=1;CHECK(field_visor_key(&key) && bus[0].plain_view);
            key.repeat=0;key.keysym.mod=KMOD_LSHIFT;
            bus[0].online=0;CHECK(field_visor_key(&key) && !bus[0].plain_view && !field_vision());
            bus[0].online=original.online;
            CHECK(arc_agent==1 && !bus[1].plain_view && field_vision()==mode);
            CHECK(!memcmp(&bus[0],&original,sizeof original) && agent->U.UPerson.Energy==energy);
            arc_agent=0;
            clinic_click(SDL_BUTTON_RIGHT,382,47);clinic_click(SDL_BUTTON_LEFT,474,66);
            clinic_click(SDL_BUTTON_LEFT,381,47);clinic_click(SDL_BUTTON_LEFT,382,67);
            CHECK(field_vision()==mode);
            arc_key(SDLK_o);
            CHECK(!field_vision() && bus[0].plain_view && !bus[1].plain_view);
            CHECK(pulse_plan(0,agent).cost==draw && agent->U.UPerson.Energy==energy);
            if(mode==1)CHECK(thermal_equipped());
            clinic_click(SDL_BUTTON_LEFT,473,66);
            CHECK(field_vision()==mode && !memcmp(&bus[0],&original,sizeof original));
            bus[0].online=0;CHECK(!field_vision());
            clinic_click(SDL_BUTTON_LEFT,382,47);
            bus[0].online=original.online;CHECK(!field_vision());
            arc_key(SDLK_o);CHECK(field_vision()==mode);
            player->DirectControl[0]=0;CHECK(!field_vision());
            CHECK(!field_visor_key(&key));
            if(mode==1)CHECK(thermal_equipped());
            player->DirectControl[0]=agent->ThingOffset;
        }
        body_of(0)->fitted[EYES]=0;
        player->DirectControl[0]=direct;
        CHECK(!memcmp(&bus[0],&original,sizeof original));
        fprintf(stderr,"GL cyber three visor modes, control switch, inactive power, mouse and unchanged energy checked\n");
        fprintf(stderr,"GL cyber quick visor, direct control, modifiers, repeat, standby and energy checked\n");
    }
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
    {
        struct Thing original=*agent;
        Bus previous=bus[0];
        int id=staff_id(0),saved_lab=clinic_lab,saved_zone=clinic_zone;
        Augment requests=aug[id];
        Anatomy prior=*body;
        *body=(Anatomy){0};
        body->fitted[EYES]=2;
        aug[id]=(Augment){.enabled=31};
        const char *saved_message=arc_msg;
        // Every ordered pair, with and without a chest battery. Use known
        // draws rather than the live discount routine as the reference.
        int trials=0;
        for(int battery=0;battery<=1;battery++){
            body->fitted[CORE]=battery?2:0;
            const int cost[]={7,8,10+battery,9,10};
            int full=battery?39:44;
            for(int i=0;i<5;i++)for(int j=0;j<5;j++)if(i!=j){
                int pair=cost[i]+cost[j];
                if(battery && (i==2 || j==2))pair-=(pair-cost[2])/5;
                for(int budget=0;budget<=45;budget++){
                    agent->U.UPerson.Energy=100+budget;
                    bus[0]=(Bus){.priority=i+1,.secondary=j+1};
                    int mask=0,draw=0;
                    if(budget>=full){mask=31;draw=full;}
                    else if(budget>=pair){mask=(1<<i)|(1<<j);draw=pair;}
                    else if(budget>=cost[i]){mask=1<<i;draw=cost[i];}
                    else if(budget>=cost[j]){mask=1<<j;draw=cost[j];}
                    PulsePlan p=plan_after_ticks(0,agent,ticks_to_pulse(0));
                    drive_pulse(0,agent);
                    CHECK(p.demand==full && p.mask==mask && p.cost==draw &&
                        bus[0].online==(unsigned)mask && agent->U.UPerson.Energy==100+budget-draw);
                    trials++;
                }
            }
        }
        bus[0]=(Bus){0};clinic_lab=0;clinic_zone=MODGRP_CHEST;
        arc_key(SDLK_2);CHECK(!bus[0].secondary);
        arc_key(SDLK_p);arc_key(SDLK_2);CHECK(bus[0].priority==3 && !bus[0].secondary);
        clinic_zone=MODGRP_BRAIN;
        clinic_click(SDL_BUTTON_RIGHT,306,312);CHECK(!bus[0].secondary);
        clinic_click(SDL_BUTTON_RIGHT,230,312);CHECK(bus[0].secondary==4);
        clinic_click(SDL_BUTTON_RIGHT,305,326);CHECK(!bus[0].secondary);
        arc_key(SDLK_KP_2);CHECK(bus[0].secondary==4 && !bus[1].secondary);
        agent->U.UPerson.Energy=119;
        CHECK(!field_rows(0) && !bus[0].monitor);
        clinic_click(SDL_BUTTON_LEFT,478,46);clinic_click(SDL_BUTTON_LEFT,623,46);
        clinic_click(SDL_BUTTON_LEFT,479,45);clinic_click(SDL_BUTTON_LEFT,479,70);
        clinic_click(SDL_BUTTON_RIGHT,479,46);CHECK(!bus[0].monitor);
        clinic_click(SDL_BUTTON_LEFT,479,46);CHECK(bus[0].monitor);
        clinic_click(SDL_BUTTON_LEFT,622,69);CHECK(!bus[0].monitor);
        arc_key(SDLK_m);arc_key(SDLK_RIGHT);
        CHECK(arc_agent==1 && bus[0].monitor && !bus[1].monitor);
        arc_key(SDLK_m);CHECK(!bus[0].monitor && bus[1].monitor);
        arc_key(SDLK_LEFT);clinic_zone=MODGRP_BRAIN;
        arc_key(SDLK_m);CHECK(bus[0].monitor && !bus[1].monitor);
        Bus pinned=bus[0];
        CHECK(field_rows(0)==1 && arc_buf[32][399]==arc_rgb[254]);
        CHECK(arc_buf[50][411]==arc_rgb[222] && arc_buf[50][501]==arc_rgb[142] &&
              arc_buf[50][546]==arc_rgb[142] && arc_buf[50][591]==arc_rgb[222]);
        CHECK(!memcmp(&bus[0],&pinned,sizeof pinned) && agent->U.UPerson.Energy==119);
        agent->U.UPerson.Energy=100;
        CHECK(field_rows(0)==1 && arc_buf[32][399]==arc_rgb[222]);
        agent->U.UPerson.Energy=139;
        CHECK(field_rows(0)==1 && arc_buf[32][399]==arc_rgb[142]);
        agent->U.UPerson.Energy=119;
        arc_key(SDLK_s);CHECK(field_rows(0)==1 && arc_buf[32][399]==arc_rgb[43]);
        arc_key(SDLK_u);
        CHECK(field_rows(0)==1 && arc_buf[32][399]==arc_rgb[254] && bus[0].one_pulse);
        arc_key(SDLK_s);
        int hp=agent->Health;agent->Health=0;CHECK(!field_rows(0));agent->Health=hp;
        CHECK(!memcmp(&bus[0],&pinned,sizeof pinned) && agent->U.UPerson.Energy==119);
        arc_key(SDLK_m);CHECK(!field_rows(0));
        arc_key(SDLK_m);
        {
            PlayerInfo *player=players+local_player_no;
            int direct=player->DirectControl[0],selected=arc_agent;
            struct Thing *peer=arc_person(1);
            Bus other=bus[1];
            SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F1,.mod=KMOD_LSHIFT}};
            player->DirectControl[0]=agent->ThingOffset;
            CHECK(field_power_key(&key) && monitored_agent()<0);
            key.keysym.sym=SDLK_F2;CHECK(!field_power_key(&key) && !bus[0].standby);
            key.keysym.sym=SDLK_F3;CHECK(!field_power_key(&key));
            key.keysym.sym=SDLK_F1;
            CHECK(field_power_key(&key) && monitored_agent()==0);
            key.repeat=1;CHECK(field_power_key(&key) && monitored_agent()==0);key.repeat=0;
            CHECK(peer && peer->Health>0);
            if(peer){
                player->DirectControl[0]=peer->ThingOffset;
                CHECK(controlled_agent()==1 && monitored_agent()==0);
                CHECK(field_power_key(&key) && monitored_agent()==1 && !bus[0].monitor);
                player->DirectControl[0]=agent->ThingOffset;
                CHECK(field_power_key(&key) && monitored_agent()==0 && !bus[1].monitor);
                player->DirectControl[0]=peer->ThingOffset;
            }
            arc_agent=1;
            key.keysym.sym=SDLK_F3;CHECK(!field_power_key(&key) && !bus[0].one_pulse);
            key.keysym.sym=SDLK_F2;
            int mods[]={0,KMOD_CTRL,KMOD_SHIFT|KMOD_CTRL,KMOD_SHIFT|KMOD_ALT,KMOD_SHIFT|KMOD_GUI,KMOD_SHIFT|KMOD_MODE};
            for(unsigned k=0;k<SDL_arraysize(mods);k++){
                key.keysym.mod=mods[k];CHECK(!field_power_key(&key));
            }
            key.keysym.mod=KMOD_RSHIFT|KMOD_NUM;
            key.type=SDL_KEYUP;CHECK(!field_power_key(&key));key.type=SDL_KEYDOWN;
            in_network_game=1;CHECK(!field_power_key(&key));in_network_game=0;
            pktrec_mode=PktR_PLAYBACK;CHECK(!field_power_key(&key));pktrec_mode=PktR_NONE;
            ingame.Flags&=~TngF_ProgressAction;CHECK(!field_power_key(&key));ingame.Flags|=TngF_ProgressAction;
            agent->Health=0;CHECK(!field_power_key(&key) && monitored_agent()<0);agent->Health=hp;
            CHECK(!memcmp(&bus[0],&pinned,sizeof pinned));
            CHECK(field_power_key(&key) && bus[0].standby && !pulse_plan(0,agent).cost);
            key.repeat=1;CHECK(field_power_key(&key) && bus[0].standby);key.repeat=0;
            key.keysym.sym=SDLK_F3;
            CHECK(field_power_key(&key) && bus[0].one_pulse && pulse_plan(0,agent).cost==19);
            key.repeat=1;CHECK(field_power_key(&key) && bus[0].one_pulse);key.repeat=0;
            CHECK(field_power_key(&key) && !bus[0].one_pulse && !pulse_plan(0,agent).cost);
            CHECK(field_power_key(&key) && bus[0].one_pulse && agent->U.UPerson.Energy==119);
            key.keysym.sym=SDLK_F2;
            CHECK(field_power_key(&key) && !bus[0].standby && !bus[0].one_pulse);
            CHECK(arc_agent==1 && !memcmp(&bus[1],&other,sizeof other) && !memcmp(&bus[0],&pinned,sizeof pinned));
            CHECK(field_power_key(&key));key.keysym.sym=SDLK_F3;CHECK(field_power_key(&key));
            drive_pulse(0,agent);
            CHECK(bus[0].online==12 && agent->U.UPerson.Energy==100 && !bus[0].one_pulse && bus[0].standby);
            agent->U.UPerson.Energy=119;drive_pulse(0,agent);
            CHECK(!bus[0].online && agent->U.UPerson.Energy==119);
            bus[0]=pinned;arc_agent=selected;player->DirectControl[0]=direct;
            fprintf(stderr,"GL cyber remote control, pin, transfer, standby, single pulse and cancellation checked\n");
        }
        fprintf(stderr,"GL cyber field monitor, input bounds, transfer, pulse states and overlay order checked\n");
        arc_draw();
        CHECK(arc_buf[134][349]==arc_rgb[254] && arc_buf[161][349]==arc_rgb[142]);
        SDL_Surface *pair_view=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
        CHECK(pair_view && SDL_SaveBMP(pair_view,"clinica-priorita.bmp")==0);
        SDL_FreeSurface(pair_view);
        arc_key(SDLK_m);
        arc_key(SDLK_p);CHECK(bus[0].priority==4 && bus[0].secondary==3);
        clinic_zone=MODGRP_CHEST;arc_key(SDLK_p);
        CHECK(bus[0].priority==3 && bus[0].secondary==4);
        bus[0].fault[2]=2;
        CHECK(plan_after_ticks(0,agent,1).mask==8 && plan_after_ticks(0,agent,2).mask==12);
        bus[0].fault[2]=0;aug[id].recovery[3]=3;
        CHECK(plan_after_ticks(0,agent,2).mask==4 && plan_after_ticks(0,agent,3).mask==12);
        aug[id].recovery[3]=0;body->wear[2]=100;
        CHECK(pulse_plan(0,agent).mask==8);
        body->wear[2]=0;
        arc_key(SDLK_i);CHECK(pulse_plan(0,agent).mask==4);
        arc_key(SDLK_i);arc_key(SDLK_s);
        CHECK(!pulse_plan(0,agent).mask && active_plan_after_ticks(0,agent,1).mask==12);
        arc_key(SDLK_u);drive_pulse(0,agent);
        CHECK(agent->U.UPerson.Energy==100 && bus[0].online==12 && !bus[0].one_pulse && bus[0].standby);
        arc_key(SDLK_s);clinic_zone=MODGRP_BRAIN;
        arc_key(SDLK_SPACE);arc_key(SDLK_2);
        CHECK(!bus[0].secondary && bus[0].priority==3);
        arc_key(SDLK_SPACE);arc_key(SDLK_2);clinic_zone=MODGRP_CHEST;
        arc_key(SDLK_SPACE);CHECK(!bus[0].priority && !bus[0].secondary);
        arc_key(SDLK_SPACE);arc_key(SDLK_p);clinic_zone=MODGRP_BRAIN;arc_key(SDLK_2);
        clinic_zone=MODGRP_CHEST;arc_key(SDLK_p);
        CHECK(!bus[0].priority && !bus[0].secondary);
        *agent=original;*body=prior;aug[id]=requests;bus[0]=previous;
        clinic_zone=saved_zone;clinic_lab=saved_lab;arc_msg=saved_message;
        fprintf(stderr,"GL cyber priority pairs=%d battery, fallback, isolation, standby and controls checked\n",trials);
    }
    {
        struct Thing original=*agent;
        Bus previous=bus[0];
        int id=staff_id(0),saved_lab=clinic_lab,saved_zone=clinic_zone;
        Augment requests=aug[id];
        Anatomy prior=*body_of(0);
        *body_of(0)=(Anatomy){0};
        clinic_lab=0;clinic_zone=MODGRP_CHEST;
        const int caps[]={1000,1536,2048,2560,32255};
        for(int i=0;i<5;i++)for(int mode=0;mode<3;mode++){
            bus[0]=(Bus){.reserve_mode=mode};
            agent->U.UPerson.MaxEnergy=caps[i];
            int minimum=drive_reserve(0,agent),target=caps[i]*reserve_pct[mode];
            CHECK(minimum*100>=target && (minimum-1)*100<target);
            agent->U.UPerson.Energy=minimum-1;
            CHECK(!drive_margin(0,agent));
        }
        agent->U.UPerson.MaxEnergy=1536;
        agent->U.UPerson.UMod.Mods=1<<6;
        aug[id]=(Augment){.enabled=4};
        bus[0]=(Bus){0};
        agent->U.UPerson.Energy=161;
        preview=plan_after_ticks(0,agent,ticks_to_pulse(0));
        CHECK(drive_reserve(0,agent)==154 && drive_margin(0,agent)==7);
        CHECK(!preview.mask && !preview.cost && preview.demand==8);
        arc_draw();
        CHECK(arc_buf[60][483]==arc_rgb[254]);
        SDL_Surface *reserve=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
        CHECK(reserve && !SDL_SaveBMP(reserve,"clinica-riserva.bmp"));
        SDL_FreeSurface(reserve);
        drive_pulse(0,agent);
        CHECK(!bus[0].online && agent->U.UPerson.Energy==161);
        agent->U.UPerson.Energy=162;
        drive_pulse(0,agent);
        CHECK(bus[0].online==4 && agent->U.UPerson.Energy==154);
        // Chest priority, isolation and a one-shot restart share the same floor.
        agent->U.UPerson.UMod.Mods|=1;
        aug[id].enabled=5;
        for(int mode=0;mode<3;mode++){
            for(int enough=0;enough<=1;enough++){
                bus[0]=(Bus){.priority=mode==0?3:0,.solo=mode?3:0,.standby=mode==2,.one_pulse=mode==2};
                agent->U.UPerson.Energy=161+enough;
                preview=pulse_plan(0,agent);
                CHECK(preview.cost==8*enough && preview.mask==4*enough);
                drive_pulse(0,agent);
                CHECK(bus[0].online==4u*enough && agent->U.UPerson.Energy==(enough?154:161));
                CHECK(!bus[0].one_pulse && bus[0].standby==(mode==2));
            }
        }
        agent->U.UPerson.Energy=153;
        clinic_lab=1;arc_draw();
        CHECK(arc_buf[60][483]==arc_rgb[222] && agent->U.UPerson.Energy==153);
        *agent=original;bus[0]=previous;aug[id]=requests;*body_of(0)=prior;
        clinic_lab=saved_lab;clinic_zone=saved_zone;
        fprintf(stderr,"GL cyber whole-unit reserves, threshold, priority, isolation and single pulse checked\n");
    }
    clinic_zone=MODGRP_LEGS;
    {
        int tab=arc_tab,slot=staff_fault_slot,dirty=arc_dirty;
        Uint32 footer[17][AW],alert[13][AW];
        CHECK(!staff_fault && !arc_fault);
        for(arc_tab=0;arc_tab<5;arc_tab++){
            staff_fault=arc_fault=arc_dirty=0;
            arc_draw();
            memcpy(footer,arc_buf[312],sizeof footer);
            staff_fault=STAFF_READ_FAILED;staff_fault_slot=6;arc_fault=1;
            arc_draw();
            CHECK(!memcmp(footer,arc_buf[312],sizeof footer));
            if(!arc_tab)memcpy(alert,arc_buf[32],sizeof alert);
            else CHECK(!memcmp(alert,arc_buf[32],sizeof alert));
            if(arc_tab==3){
                SDL_Surface *warning=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(warning && !SDL_SaveBMP(warning,"avviso-carriera.bmp"));
                SDL_FreeSurface(warning);
            }
            staff_fault=STAFF_WRITE_FAILED;staff_fault_slot=0;arc_fault=0;arc_dirty=1;
            arc_draw();
            CHECK(memcmp(alert,arc_buf[32],sizeof alert) && !memcmp(footer,arc_buf[312],sizeof footer));
        }
        arc_tab=tab;
        CHECK(power_controls(0));
        clinic_click(SDL_BUTTON_LEFT,467,312);CHECK(bus[0].standby);
        clinic_click(SDL_BUTTON_LEFT,467,312);CHECK(!bus[0].standby);
        staff_fault=0;staff_fault_slot=slot;arc_dirty=dirty;
        fprintf(stderr,"GL dossier save alerts across five tabs, independent profile state and field controls checked\n");
    }
    CHECK(power_controls(0));
    clinic_click(SDL_BUTTON_LEFT,230,312);CHECK(bus[0].priority==1);
    clinic_zone=MODGRP_BRAIN;
    clinic_click(SDL_BUTTON_LEFT,305,326);CHECK(bus[0].priority==4);
    clinic_zone=MODGRP_LEGS;
    clinic_click(SDL_BUTTON_LEFT,306,312);clinic_click(SDL_BUTTON_RIGHT,309,312);
    clinic_click(SDL_BUTTON_LEFT,309,327);CHECK(!bus[0].solo && bus[0].priority==4);
    clinic_click(SDL_BUTTON_LEFT,388,312);CHECK(bus[0].reserve_mode==1);
    arc_key(SDLK_b);arc_key(SDLK_b);
    clinic_click(SDL_BUTTON_LEFT,546,312);CHECK(!bus[0].one_pulse);
    clinic_click(SDL_BUTTON_LEFT,467,312);CHECK(bus[0].standby);
    clinic_click(SDL_BUTTON_LEFT,621,326);CHECK(bus[0].one_pulse);
    clinic_click(SDL_BUTTON_LEFT,622,326);CHECK(bus[0].one_pulse);
    clinic_click(SDL_BUTTON_LEFT,546,312);CHECK(!bus[0].one_pulse);
    clinic_click(SDL_BUTTON_LEFT,467,312);CHECK(!bus[0].standby && bus[0].online==31 && agent->U.UPerson.Energy==500);
    clinic_click(SDL_BUTTON_LEFT,309,312);
    CHECK(bus[0].solo==1 && !bus[1].solo && bus[0].online==31 && bus[0].priority==4);
    int leg_cost=circuit_cost(0,0,implant_level(0,0));
    preview=pulse_plan(0,agent);
    CHECK(preview.mask==1 && preview.cost==leg_cost && preview.demand==leg_cost);
    drive_pulse(0,agent);
    CHECK(bus[0].online==1 && agent->U.UPerson.Energy==500-leg_cost);
    arc_key(SDLK_s);
    CHECK(bus[0].standby && !bus[1].standby && bus[0].online==1);
    preview=plan_after_ticks(0,agent,ticks_to_pulse(0));
    CHECK(!preview.mask && !preview.cost && !preview.demand);
    int resume_ticks=ticks_to_pulse(0);
    preview=active_plan_after_ticks(0,agent,resume_ticks);
    CHECK(preview.mask==1 && preview.cost==leg_cost && preview.demand==leg_cost);
    bus[0].fault[0]=resume_ticks+1;
    CHECK(!active_plan_after_ticks(0,agent,resume_ticks).mask);
    bus[0].fault[0]=resume_ticks;
    CHECK(active_plan_after_ticks(0,agent,resume_ticks).mask==1);
    bus[0].fault[0]=0;
    arc_key(SDLK_i);
    agent->U.UPerson.Energy=100+single;
    preview=active_plan_after_ticks(0,agent,resume_ticks);
    CHECK(preview.mask==8 && preview.cost==single && preview.demand==44);
    arc_key(SDLK_b);
    preview=active_plan_after_ticks(0,agent,resume_ticks);
    CHECK(!preview.mask && !preview.cost && preview.demand==44);
    CHECK(bus[0].standby && bus[0].online==1 && agent->U.UPerson.Energy==100+single);
    arc_key(SDLK_b);arc_key(SDLK_b);arc_key(SDLK_i);
    agent->U.UPerson.Energy=500-leg_cost;
    drive_pulse(0,agent);drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==500-leg_cost);
    CHECK(bus[0].solo==1 && bus[0].priority==4 && aug[staff_id(0)].enabled==31);
    arc_key(SDLK_u);
    CHECK(bus[0].one_pulse && !bus[1].one_pulse && !bus[0].online && pulse_plan(0,agent).mask==1);
    arc_key(SDLK_u);CHECK(!bus[0].one_pulse && !pulse_plan(0,agent).mask);
    arc_key(SDLK_u);drive_pulse(0,agent);
    CHECK(bus[0].standby && !bus[0].one_pulse && bus[0].online==1 && agent->U.UPerson.Energy==500-2*leg_cost);
    drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==500-2*leg_cost);
    agent->U.UPerson.Energy=100;arc_key(SDLK_u);drive_pulse(0,agent);
    CHECK(!bus[0].one_pulse && !bus[0].online && agent->U.UPerson.Energy==100);
    agent->U.UPerson.Energy=500-leg_cost;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==500-leg_cost);
    arc_key(SDLK_u);arc_key(SDLK_b);arc_key(SDLK_s);
    CHECK(!bus[0].one_pulse);
    arc_key(SDLK_u);CHECK(!bus[0].one_pulse && !bus[0].standby);
    CHECK(!bus[0].standby && !bus[0].online && bus[0].reserve_mode==1);
    CHECK(pulse_plan(0,agent).mask==1 && pulse_plan(0,agent).cost==leg_cost);
    arc_key(SDLK_b);arc_key(SDLK_b);
    bus[0].fault[0]=1;drive_pulse(0,agent);
    CHECK(!bus[0].online && agent->U.UPerson.Energy==500-leg_cost);
    bus[0].fault[0]=0;
    clinic_zone=MODGRP_BRAIN;arc_key(SDLK_i);CHECK(bus[0].solo==4);
    agent->U.UPerson.Energy=99+single;CHECK(!pulse_plan(0,agent).mask);
    arc_key(SDLK_i);CHECK(!bus[0].solo && aug[staff_id(0)].enabled==31 && bus[0].priority==4);
    agent->U.UPerson.Energy=500;CHECK(pulse_plan(0,agent).mask==31);
    arc_key(SDLK_i);
    clinic_click(SDL_BUTTON_RIGHT,230,98);
    clinic_click(SDL_BUTTON_RIGHT,623,74);
    CHECK(aug[staff_id(0)].enabled==31 && bus[0].solo==4);
    clinic_click(SDL_BUTTON_RIGHT,622,74+27*MODGRP_BRAIN+23);
    CHECK(clinic_zone==MODGRP_BRAIN && aug[staff_id(0)].enabled==23);
    CHECK(!bus[0].solo && !bus[0].priority && !powered(0,EYES,2));
    arc_key(SDLK_l);
    clinic_click(SDL_BUTTON_RIGHT,230,84+16*EYES+15);
    CHECK(aug[staff_id(0)].enabled==23);
    clinic_click(SDL_BUTTON_RIGHT,230,84+16*EYES);
    CHECK(branch==EYES && clinic_zone==MODGRP_BRAIN && aug[staff_id(0)].enabled==31);
    CHECK(!bus[0].online && pulse_plan(0,agent).mask==31 && agent->U.UPerson.Energy==500);
    clinic_click(SDL_BUTTON_RIGHT,230,84+16*MIND);
    CHECK(branch==MIND && clinic_zone==MODGRP_BRAIN && aug[staff_id(0)].enabled==23);
    arc_key(SDLK_l);branch=0;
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
