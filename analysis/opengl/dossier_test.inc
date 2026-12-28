// SPDX-License-Identifier: GPL-2.0-or-later
// Called exclusively by the hidden GL verification fixture.
static void arc_selftest(void){
    int checks=0,errors=0;
#define CHECK(expr) do{checks++;if(!(expr)){errors++;fprintf(stderr,"GL dossier FAIL %d %s\n",__LINE__,#expr);}}while(0)
    arc_scan();
    fprintf(stderr,"GL dossier active=%d mode=%d field=%d mission=%d roster=%d guns=%x awards=%d\n",
        arc_active(),ingame.DisplayMode,!!execute_commands,ingame.CurrentMission,
        !!arc_person(0)+!!arc_person(1)+!!arc_person(2)+!!arc_person(3),arc_guns(0),arc_write);
    CHECK(arc_person(0) && !arc_shop());
    CHECK(archive.date[64]);
    int before=arc_write;
    arc_scan();CHECK(arc_write==before);
    {
        Archive saved=archive;
        int tab=arc_tab,group=arc_group,choice=arc_choice;
        arc_tab=0;arc_group=3;arc_choice=2;
        memset(archive.date,0,sizeof archive.date);
        arc_key(SDLK_u);CHECK(arc_group==3 && arc_choice==2);
        archive.date[0]=100;archive.date[87]=archive.date[9]=200;
        arc_key(SDLK_j);CHECK(arc_group==10 && arc_choice==7);
        arc_key(SDLK_k);CHECK(arc_group==10 && arc_choice==7);
        arc_key(SDLK_j);CHECK(arc_group==1 && arc_choice==1);
        arc_key(SDLK_j);arc_key(SDLK_j);CHECK(!arc_group && !arc_choice);
        arc_key(SDLK_k);CHECK(arc_group==1 && arc_choice==1);
        arc_key(SDLK_u);CHECK(arc_group==10 && arc_choice==7);
        CHECK(arc_count(0,BADGES)==3 && arc_write==before && !archive.date[26]);
        int read=arc_read,queue[BADGES];
        memcpy(queue,arc_queue,sizeof queue);
        arc_write=arc_read=0;
        arc_key(SDLK_n);CHECK(arc_group==10 && arc_choice==7);
        arc_queue[0]=87;arc_queue[1]=9;arc_write=arc_read=2;
        arc_group=0;arc_choice=0;
        arc_key(SDLK_n);CHECK(arc_group==1 && arc_choice==1 && session_index(0)<0);
        arc_key(SDLK_n);CHECK(arc_group==10 && arc_choice==7);
        arc_key(SDLK_n);CHECK(arc_group==1 && arc_choice==1 && arc_read==2 && arc_write==2);
        arc_write=1;arc_read=0;
        arc_key(SDLK_n);arc_key(SDLK_n);CHECK(arc_group==10 && arc_choice==7 && arc_read==0);
        Uint32 old_start=arc_start;
        arc_write=2;arc_start=123;
        arc_key(SDLK_d);CHECK(arc_read==2 && arc_write==2 && !arc_start);
        arc_key(SDLK_d);CHECK(arc_read==2 && arc_count(0,BADGES)==3);
        arc_key(SDLK_n);CHECK(arc_group==1 && arc_choice==1 && arc_read==2);
        arc_queue[arc_write++]=0;
        CHECK(arc_read<arc_write && arc_queue[arc_read]==0 && session_index(87)==0);
        arc_start=old_start;
        memcpy(arc_queue,queue,sizeof queue);arc_write=before;arc_read=read;
        for(int i=0;i<5;i++){
            int x=150+97*i;
            arc_tab=(i+1)%5;
            arc_confirm=bench_confirm=clinic_confirm=1;
            arc_click(SDL_BUTTON_RIGHT,x,9);
            arc_click(SDL_BUTTON_LEFT,x,8);arc_click(SDL_BUTTON_LEFT,x,32);
            for(int gap=94;gap<97;gap++)arc_click(SDL_BUTTON_LEFT,x+gap,9);
            CHECK(arc_tab==(i+1)%5 && arc_confirm && bench_confirm && clinic_confirm);
            arc_click(SDL_BUTTON_LEFT,x,9);
            CHECK(arc_tab==i && !arc_confirm && !bench_confirm && !clinic_confirm);
            arc_confirm=bench_confirm=clinic_confirm=1;
            arc_click(SDL_BUTTON_LEFT,x+93,31);arc_wheel(0);
            CHECK(arc_tab==i && arc_confirm && bench_confirm && clinic_confirm);
            arc_keydown(SDLK_TAB,KMOD_LSHIFT);
            CHECK(arc_tab==(i+4)%5 && !arc_confirm && !bench_confirm && !clinic_confirm);
            arc_keydown(SDLK_TAB,0);CHECK(arc_tab==i);
            arc_keydown(SDLK_TAB,KMOD_RSHIFT);CHECK(arc_tab==(i+4)%5);
        }
        arc_tab=2;staff_edit=1;
        arc_keydown(SDLK_TAB,KMOD_SHIFT);arc_click(SDL_BUTTON_LEFT,150,9);
        CHECK(arc_tab==2 && staff_edit);
        staff_edit=0;arc_tab=0;
        for(int i=0;i<11;i++){
            int y=87+20*i;
            arc_group=(i+1)%11;
            arc_click(SDL_BUTTON_LEFT,16,y+19);arc_click(SDL_BUTTON_LEFT,170,y);
            CHECK(arc_group==(i+1)%11);
            arc_click(SDL_BUTTON_LEFT,169,y+18);CHECK(arc_group==i);
        }
        arc_wheel(0);CHECK(arc_group==10);
        arc_wheel(-1);CHECK(!arc_group);
        arc_wheel(1);CHECK(arc_group==10);
        for(int i=0;i<8;i++){
            int x=184+110*(i%4),y=87+75*(i/4);
            arc_choice=(i+1)%8;
            for(int gap=104;gap<110;gap++)arc_click(SDL_BUTTON_LEFT,x+gap,y);
            for(int gap=70;gap<75;gap++)arc_click(SDL_BUTTON_LEFT,x,y+gap);
            CHECK(arc_choice==(i+1)%8);
            arc_click(SDL_BUTTON_LEFT,x+103,y+69);CHECK(arc_choice==i);
        }
        // Check the corners of the visible panel, including odd letterbox margins.
        SDL_Point pt;
        const int views[][5]={{960,540,160,90,1},{1280,720,0,0,2},{1920,1080,0,0,3},
                              {1365,769,42,25,2},{641,361,0,1,1}};
        for(int i=0;i<5;i++){
            int w=views[i][0],h=views[i][1],x=views[i][2],y=views[i][3],s=views[i][4];
            CHECK(!arc_pointer(&pt,x-1,y,w,h,w,h) && !arc_pointer(&pt,x,y-1,w,h,w,h));
            CHECK(arc_pointer(&pt,x,y,w,h,w,h) && !pt.x && !pt.y);
            CHECK(arc_pointer(&pt,x+640*s-1,y+360*s-1,w,h,w,h) && pt.x==639 && pt.y==359);
            CHECK(!arc_pointer(&pt,x+640*s,y,w,h,w,h) && !arc_pointer(&pt,x,y+360*s,w,h,w,h));
            CHECK(arc_pointer(&pt,x+150*s,y+9*s,w,h,w,h) && pt.x==150 && pt.y==9);
        }
        CHECK(arc_pointer(&pt,150,9,640,360,1280,720) && pt.x==150 && pt.y==9);
        CHECK(arc_pointer(&pt,75,4,320,180,320,180) && pt.x==151 && pt.y==9);
        CHECK(!arc_pointer(&pt,0,0,0,360,640,360) && !arc_pointer(&pt,0,0,640,360,640,0));
        arc_tab=3;clinic_confirm=1;
        int zone=clinic_zone,oldbranch=branch;
        for(int i=0;i<5;i++)arc_click(SDL_BUTTON_LEFT,230,74+27*i+24);
        CHECK(clinic_confirm && clinic_zone==zone);
        clinic_lab=1;
        for(int i=0;i<8;i++)arc_click(SDL_BUTTON_LEFT,622,84+16*i+15);
        CHECK(clinic_confirm && branch==oldbranch);
        clinic_lab=clinic_confirm=0;
        arc_tab=4;bench_confirm=1;
        int cursor=bench_cursor;
        for(int i=0;i<BENCH_COUNT;i++)arc_click(SDL_BUTTON_LEFT,18,75+36*i+33);
        CHECK(bench_confirm && cursor==bench_cursor);
        bench_confirm=0;
        fprintf(stderr,"GL dossier tab navigation, row gaps, wheel, name editing and viewport mapping checked\n");
        archive=saved;arc_tab=tab;arc_group=group;arc_choice=choice;
    }
    {
        struct Thing *actor=arc_person(0);
        int weapon=actor->U.UPerson.CurrentWeapon;
        GunCycle saved=cycle_gun[0][0];
        actor->U.UPerson.CurrentWeapon=bench_types[0];
        cycle_gun[0][0]=(GunCycle){.reason=VENT_GUN,.period=32,.delay=16};
        memset(arc_buf,0,sizeof arc_buf);arc_buf[32][399]=arc_rgb[15];
        CHECK(bench_rows(1)==1 && arc_buf[32][399]==arc_rgb[15] && arc_buf[82][399]==arc_rgb[253]);
        CHECK(bench_rows(0)==1 && arc_buf[32][399]==arc_rgb[253] && !arc_buf[82][399]);
        Bus before_pin=bus[0];
        bus[0].monitor=1;
        CHECK(field_rows(0)==2 && arc_buf[32][399]==arc_rgb[253] && arc_buf[50][399]);
        memset(arc_buf,0,sizeof arc_buf);arc_buf[32][399]=arc_rgb[15];
        CHECK(field_rows(1)==2 && arc_buf[32][399]==arc_rgb[15] &&
            arc_buf[82][399]==arc_rgb[253] && arc_buf[100][399] && !arc_buf[128][399]);
        bus[0]=before_pin;
        CHECK(cycle_gun[0][0].delay==16);
        Uint32 time_pixels[7][30];
        for(int y=0;y<7;y++)memcpy(time_pixels[y],&arc_buf[35+y][592],sizeof time_pixels[y]);
        cycle_gun[0][0].feed_after_vent=1;
        CHECK(bench_rows(0)==1 && burst_estimate(0,0).steps==16+feed_time(0,*tuning(0,0)));
        int changed=0;
        for(int y=0;y<7;y++)changed+=memcmp(time_pixels[y],&arc_buf[35+y][592],sizeof time_pixels[y])!=0;
        CHECK(changed && arc_buf[45][515]==arc_rgb[253] && arc_buf[45][516]==arc_rgb[17]);
        CHECK(cycle_gun[0][0].delay==16 && cycle_gun[0][0].feed_after_vent);
        cycle_gun[0][0].feed_after_vent=0;
        cycle_gun[0][0].delay=0;CHECK(!bench_rows(1));
        cycle_gun[0][0]=saved;actor->U.UPerson.CurrentWeapon=weapon;
    }
    Uint32 hashes[BADGES],lock=0;
    for(int show=0;show<2;show++)for(int id=0;id<BADGES;id++){
        memset(arc_buf,0,sizeof arc_buf);
        arc_tick=80-id*3+312;
        badge(0,0,1,id,show);
        Uint32 sig=2166136261u;
        for(int v=0;v<32;v++)for(int u=0;u<32;u++)sig=(sig^arc_buf[v][u])*16777619u;
        if(!show){if(!id)lock=sig;CHECK(lock==sig);}
        else {for(int j=0;j<id;j++)CHECK(sig!=hashes[j]);hashes[id]=sig;}
    }
    struct AgentInfo ca=cryo_agents;
    PlayerInfo pl=players[local_player_no];
    __typeof__(ingame) ig=ingame;
    struct ResearchInfo re=research;
    int st=screentype,refresh=refresh_equip_list;
    ingame.DisplayMode=DpM_PURPLEMNU;screentype=SCRT_EQUIP;
    cryo_agents=(struct AgentInfo){.NumAgents=4};
    players[local_player_no].Weapons[0]=0;
    arc_tab=1;kit_begin();
    {
        long credits=ingame.Credits,spent=ingame.Expenditure;
        int zone=clinic_zone,cursor=bench_cursor,level=clinic_level;
        Anatomy saved[4];Uint8 recovery[4];
        for(int a=0;a<4;a++){
            saved[a]=*body_of(a);recovery[a]=wounds[staff_id(a)];
            *body_of(a)=(Anatomy){0};
            wounds[staff_id(a)]=a>=2;
        }
        body_of(1)->trauma[3]=2;
        *body_of(3)=(Anatomy){.trauma={1,3,3,0,2}};
        CHECK(worst_trauma(0)==-1 && worst_trauma(1)==3 && worst_trauma(3)==1);
        for(int tab=1;tab<=4;tab++){
            arc_switch_tab(tab);
            for(int i=0;i<4;i++){
                int a=(i+2)%4;
                SDL_Rect r=agent_rect(a);
                arc_confirm=clinic_confirm=bench_confirm=1;
                arc_click(SDL_BUTTON_LEFT,r.x-1,r.y);arc_click(SDL_BUTTON_LEFT,r.x+r.w,r.y);
                arc_click(SDL_BUTTON_LEFT,r.x,r.y-1);arc_click(SDL_BUTTON_LEFT,r.x,r.y+r.h);
                arc_click(SDL_BUTTON_MIDDLE,r.x,r.y);
                CHECK(arc_agent!=a && arc_tab==tab && arc_confirm && clinic_confirm && bench_confirm);
                arc_click(SDL_BUTTON_LEFT,r.x,r.y);
                CHECK(arc_agent==a && arc_tab==tab && !arc_confirm && !clinic_confirm && !bench_confirm);
                arc_confirm=clinic_confirm=bench_confirm=1;
                arc_click(SDL_BUTTON_LEFT,r.x+r.w-1,r.y+r.h-1);
                CHECK(arc_agent==a && arc_confirm && clinic_confirm && bench_confirm);
                arc_key(SDLK_LEFT);
                CHECK(arc_agent==(a+3)%4 && !arc_confirm && !clinic_confirm && !bench_confirm);
                arc_click(SDL_BUTTON_LEFT,r.x+r.w-1,r.y+r.h-1);
                CHECK(arc_agent==a);
            }
            arc_confirm=clinic_confirm=bench_confirm=clinic_lab=1;
            SDL_Rect r=agent_rect(3);
            arc_click(SDL_BUTTON_RIGHT,r.x+r.w-1,r.y+r.h-1);
            CHECK(arc_tab==3 && arc_agent==3 && !clinic_lab && clinic_zone==1);
            CHECK(!arc_confirm && !clinic_confirm && !bench_confirm && !clinic_compare);
            clinic_compare=1;
            arc_click(SDL_BUTTON_RIGHT,r.x,r.y);
            CHECK(!clinic_compare && clinic_zone==1 && !clinic_confirm);
            r=agent_rect(0);
            arc_click(SDL_BUTTON_RIGHT,r.x,r.y);
            CHECK(arc_tab==3 && !arc_agent && clinic_zone==MODGRP_CHEST);
        }
        arc_draw();
        CHECK(arc_buf[46][61]==arc_rgb[174] && arc_buf[54][125]==arc_rgb[222]);
        CHECK(arc_buf[50][164]==arc_rgb[254] && arc_buf[54][199]==arc_rgb[222] && arc_buf[50][208]==arc_rgb[254]);
        SDL_Rect r=agent_rect(3);
        arc_switch_tab(0);arc_click(SDL_BUTTON_RIGHT,r.x,r.y);arc_click(SDL_BUTTON_LEFT,r.x,r.y);
        CHECK(!arc_tab && !arc_agent);
        arc_switch_tab(2);staff_edit=1;
        arc_click(SDL_BUTTON_RIGHT,r.x,r.y);arc_click(SDL_BUTTON_LEFT,r.x,r.y);
        CHECK(arc_tab==2 && !arc_agent && staff_edit);
        staff_edit=0;cryo_agents.NumAgents=3;
        arc_click(SDL_BUTTON_RIGHT,r.x,r.y);
        CHECK(arc_tab==2 && !arc_agent);
        arc_click(SDL_BUTTON_LEFT,r.x,r.y);
        CHECK(arc_agent==3 && !arc_roster(3));
        arc_click(SDL_BUTTON_RIGHT,61,46);
        CHECK(!arc_agent && arc_tab==3);
        cryo_agents.NumAgents=4;
        for(int a=0;a<4;a++){*body_of(a)=saved[a];wounds[staff_id(a)]=recovery[a];}
        arc_switch_tab(1);clinic_zone=zone;clinic_level=level;
        CHECK(ingame.Credits==credits && ingame.Expenditure==spent && cursor==bench_cursor && !arc_slot);
        fprintf(stderr,"GL dossier agent picker, four pages, trauma priority, vacant slots and quotes checked\n");
    }
    {
        Archive saved=archive;
        long credits=ingame.Credits;
        arc_key(SDLK_r);arc_key(SDLK_b);arc_confirm=1;
        for(int x=124;x<128;x++){
            kit_click(SDL_BUTTON_LEFT,x,84);kit_click(SDL_BUTTON_LEFT,x+112,105);
        }
        kit_click(SDL_BUTTON_LEFT,15,84);kit_click(SDL_BUTTON_LEFT,348,105);
        kit_click(SDL_BUTTON_LEFT,128,83);kit_click(SDL_BUTTON_LEFT,128,106);
        kit_click(SDL_BUTTON_RIGHT,128,84);kit_click(SDL_BUTTON_MIDDLE,240,84);
        kit_click(SDL_BUTTON_LEFT,123,105);arc_key(SDLK_1);
        CHECK(!arc_slot && arc_confirm && kit_edit()->plan.role==1 && kit_edit()->cursor==1);
        kit_click(SDL_BUTTON_LEFT,128,84);
        CHECK(arc_slot==1 && !arc_confirm && !kit_edit()->end);
        kit_click(SDL_BUTTON_LEFT,347,105);CHECK(arc_slot==2);
        kit_click(SDL_BUTTON_LEFT,16,84);CHECK(!arc_slot && kit_edit()->plan.role==1);
        arc_key(SDLK_l);CHECK(!kit_changes() && !kit_edit()->plan.role);
        arc_key(SDLK_l);CHECK(kit_edit()->cursor==2 && !strcmp(arc_msg,"PIANO GIA RIPRISTINATO"));
        arc_key(SDLK_z);CHECK(kit_changes()==1 && kit_edit()->plan.role==1);
        arc_key(SDLK_z);arc_key(SDLK_3);arc_key(SDLK_1);
        CHECK(!kit_changes() && !kit_edit()->cursor && kit_edit()->end==2);
        arc_key(SDLK_y);CHECK(kit_edit()->plan.role==1);
        kit_begin();
        CHECK(!kit_changes() && !kit_source && !kit_edit()->end);
        // Give every position and profile its own mix of edits, undo and redo.
        for(int a=0;a<4;a++){
            for(int j=0;j<3;j++){
                arc_key(SDLK_1+j);
                for(int k=0;k<=a;k++)arc_key(SDLK_r);
                kit_click(SDL_BUTTON_LEFT,20,153+15*j);
                arc_key(SDLK_z);
                CHECK(arc_agent==a && arc_slot==j && kit_changes()==3*a+j+1);
            }
            arc_key(SDLK_RIGHT);
        }
        for(int a=0;a<4;a++){
            for(int j=0;j<3;j++){
                kit_click(SDL_BUTTON_LEFT,16+112*j,84);
                KitEditor *ed=kit_edit();
                CHECK(ed->cursor==a+1 && ed->end==a+2 && ed->plan.role==a+1 && !ed->plan.amount[j+1]);
                arc_key(SDLK_y);CHECK(ed->plan.amount[j+1]==1);
                arc_key(SDLK_l);CHECK(!kit_changed(ed) && !ed->plan.role && !ed->plan.amount[j+1]);
                arc_key(SDLK_z);CHECK(kit_changes()==12 && ed->plan.amount[j+1]==1);
            }
            arc_key(SDLK_RIGHT);
        }
        arc_key(SDLK_1);
        for(int tab=2;tab<=4;tab++){
            arc_key(SDLK_TAB);arc_key(SDLK_RIGHT);
            CHECK(arc_tab==tab && arc_agent==1 && kit_edit()->plan.role==2);
            arc_key(SDLK_LEFT);CHECK(!arc_agent && kit_edit()->plan.role==1);
        }
        arc_key(SDLK_TAB);arc_key(SDLK_TAB);
        arc_click(SDL_BUTTON_RIGHT,agent_rect(3).x,46);
        CHECK(arc_tab==3 && arc_agent==3 && kit_edit()->plan.role==4);
        arc_click(SDL_BUTTON_LEFT,agent_rect(0).x,46);
        arc_switch_tab(1);
        CHECK(!arc_agent && kit_edit()->plan.role==1);
        CHECK(arc_tab==1 && kit_changes()==12 && !memcmp(&saved,&archive,sizeof saved));
        CHECK(ingame.Credits==credits && !arc_guns(0));
        kit_begin();arc_gun=1;
        CHECK(!kit_changes() && !kit_edit()->end && !kit_edit()->plan.role);
        fprintf(stderr,"GL dossier twelve independent drafts, profile edges, cross-tab history and reset checked\n");
    }
    KitEditor *first=kit_edit();
    {
        long credits=ingame.Credits;
        arc_confirm=1;
        kit_click(SDL_BUTTON_LEFT,19,153);kit_click(SDL_BUTTON_RIGHT,20,167);
        kit_click(SDL_BUTTON_MIDDLE,20,153);kit_click(SDL_BUTTON_LEFT,20,288);
        CHECK(arc_confirm && arc_gun==1 && !first->plan.amount[1]);
        kit_click(SDL_BUTTON_LEFT,20,153);
        CHECK(!arc_confirm && first->plan.amount[1]==1 && ingame.Credits==credits && !arc_guns(0));
        kit_click(SDL_BUTTON_RIGHT,341,166);
        CHECK(!first->plan.amount[1]);
        for(int i=0;i<5;i++)kit_click(SDL_BUTTON_LEFT,30,153+15*(WEP_NUCLGREN-1));
        CHECK(kit_first==1 && arc_gun==WEP_NUCLGREN && first->plan.amount[arc_gun]==WEAPONS_FOURPACK_MAX_COUNT);
        kit_click(SDL_BUTTON_RIGHT,30,153+15*(WEP_NUCLGREN-1));
        CHECK(first->plan.amount[arc_gun]==WEAPONS_FOURPACK_MAX_COUNT-1);
        arc_gun=1;arc_key(SDLK_UP);
        CHECK(kit_first==KIT_LIMIT-8 && arc_gun==KIT_LIMIT);
        kit_click(SDL_BUTTON_LEFT,341,286);CHECK(arc_gun==KIT_LIMIT);
        kit_click(SDL_BUTTON_LEFT,25,153+(WEP_ENERGYSHLD-kit_first)*15);
        CHECK(arc_gun==WEP_ENERGYSHLD && !first->plan.amount[arc_gun]);
        arc_gun=KIT_LIMIT;arc_key(SDLK_DOWN);
        CHECK(kit_first==1 && arc_gun==1);
        kit_begin();
    }
    int w=WEP_MINIGUN;
    first->plan.amount[w]=1;
    ingame.Credits=10000000;
    research.WeaponsCompleted=0;
    CHECK(arc_shop() && kit_plan(1) && !arm_amount(0,w));
    research.WeaponsCompleted=GUN(w);
    ingame.Credits=0;
    CHECK(kit_plan(1) && !arm_amount(0,w));
    CHECK(kit_slots==1 && kit_balance==-100LL*weapon_defs[w].Cost);
    ingame.Credits=100*weapon_defs[w].Cost;
    CHECK(!kit_plan(0) && !kit_balance && !arm_amount(0,w));
    ingame.Credits=10000000;
    cryo_agents.Weapons[0]=0x7d;
    CHECK(kit_plan(1) && ingame.Credits==10000000);
    CHECK(kit_slots==7 && cryo_agents.Weapons[0]==0x7d);
    arc_key(SDLK_f);CHECK(!first->plan.amount[w] && cryo_agents.Weapons[0]==0x7d);
    arc_key(SDLK_z);CHECK(first->plan.amount[w]==1);
    cryo_agents.Weapons[0]=0;
    first->plan.amount[WEP_UZI]=1;
    research.WeaponsCompleted=GUN(w)|GUN(WEP_UZI);
    ingame.Credits=100*weapon_defs[w].Cost;
    arc_gun=w;arc_confirm=1;arc_key(SDLK_f);
    CHECK(!arc_confirm && first->plan.amount[w] && !first->plan.amount[WEP_UZI]);
    CHECK(!kit_plan(0) && !kit_balance && !arc_guns(0) && ingame.Credits==100*weapon_defs[w].Cost);
    arc_key(SDLK_z);arc_gun=WEP_UZI;arc_key(SDLK_f);
    CHECK(!first->plan.amount[w] && first->plan.amount[WEP_UZI]);
    arc_key(SDLK_z);research.WeaponsCompleted=GUN(w);
    ingame.Credits=10000000;
    arc_key(SDLK_f);CHECK(first->plan.amount[w] && !first->plan.amount[WEP_UZI]);
    arc_key(SDLK_RETURN);
    CHECK(arc_confirm && !arm_amount(0,w) && ingame.Credits==10000000);
    arc_key(SDLK_3);arc_key(SDLK_1);
    CHECK(!arc_confirm && first->plan.amount[w] && !arm_amount(0,w));
    arc_key(SDLK_RETURN);CHECK(arc_confirm && ingame.Credits==10000000);
    arc_key(SDLK_RETURN);
    CHECK(arm_amount(0,w)==1 && players[local_player_no].Weapons[0]==GUN(w) && archive.date[79]);
    arc_key(SDLK_3);CHECK(kit_edit()->plan.amount[w]==1 && !kit_changed(kit_edit()));
    arc_key(SDLK_1);
    CHECK(kit_plan(1) && ingame.Credits==10000000-100*weapon_defs[w].Cost);
    CHECK(kit_slots==1 && kit_balance==ingame.Credits && !kit_units);
    research.WeaponsCompleted=0;arc_key(SDLK_f);
    CHECK(first->plan.amount[w] && arm_amount(0,w)==1);
    research.WeaponsCompleted=GUN(w);
    first->plan.amount[w]=0;kit_plan(0);
    CHECK(kit_slots==1 && kit_balance==ingame.Credits && !kit_cost);
    arc_key(SDLK_r);arc_key(SDLK_p);
    CHECK(first->plan.amount[8] && !arm_amount(0,8));
    {
        Kit source=first->plan,previous=archive.kits[1][1];
        long balance=ingame.Credits;
        kit_source=0;arc_key(SDLK_v);CHECK(!memcmp(&source,&first->plan,sizeof first->plan));
        arc_key(SDLK_b);CHECK(kit_source==1);
        arc_key(SDLK_RIGHT);arc_key(SDLK_2);arc_confirm=1;
        KitEditor *dest=kit_edit();
        CHECK(!dest->cursor && !dest->end);
        Kit original=dest->plan;
        arc_key(SDLK_v);
        CHECK(arc_agent==1 && arc_slot==1 && !arc_confirm && dest->plan.role==source.role);
        CHECK(!memcmp(dest->plan.amount+1,source.amount+1,KIT_LIMIT) && !dest->plan.amount[0]);
        CHECK(!memcmp(&previous,&archive.kits[1][1],sizeof previous) && ingame.Credits==balance);
        CHECK(!arm_amount(1,w) && arm_amount(0,w)==1);
        arc_confirm=1;arc_key(SDLK_z);
        CHECK(!arc_confirm && !memcmp(&dest->plan,&original,sizeof dest->plan));
        arc_key(SDLK_y);CHECK(dest->plan.amount[8] && dest->cursor==1);
        arc_key(SDLK_v);CHECK(dest->cursor==1);
        arc_key(SDLK_z);arc_key(SDLK_r);arc_key(SDLK_y);
        CHECK(dest->cursor==1 && dest->end==1 && dest->plan.role==(original.role+1)%6 && !dest->plan.amount[8]);
        for(int i=0;i<20;i++)arc_key(SDLK_r);
        CHECK(dest->cursor==16 && dest->end==16);
        for(int i=0;i<17;i++)arc_key(SDLK_z);
        CHECK(!dest->cursor && dest->plan.role==(original.role+5)%6);
        for(int i=0;i<17;i++)arc_key(SDLK_y);
        CHECK(dest->cursor==16 && dest->plan.role==(original.role+21)%6);
        CHECK(!memcmp(&previous,&archive.kits[1][1],sizeof previous) && ingame.Credits==balance);
        arc_key(SDLK_r);arc_key(SDLK_v);CHECK(dest->plan.role==source.role);
        arc_key(SDLK_LEFT);arc_key(SDLK_1);arc_key(SDLK_v);kit_source=0;
        CHECK(!arc_agent && !arc_slot && kit_edit()->plan.amount[8]);
    }
    char dir[]="arc-test-XXXXXX";
    if(mkdtemp(dir)){
        snprintf(arc_file,sizeof arc_file,"%s/test.dat",dir);
        arc_key(SDLK_s);
        CHECK(!kit_changed(kit_edit()) && kit_changes()==1 && !archive.kits[1][1].amount[0]);
        arc_key(SDLK_r);arc_key(SDLK_l);
        CHECK(!kit_changed(kit_edit()) && !memcmp(&first->plan,&archive.kits[0][0],sizeof first->plan));
        arc_key(SDLK_z);CHECK(kit_changed(first));
        arc_key(SDLK_y);CHECK(!kit_changed(first));
        kit_begin();CHECK(!kit_changes() && first->plan.amount[8] && first->plan.amount[0]);
        Archive copy=archive;
        archive=(Archive){.tag="SWAR002"};
        arc_read_file();
        CHECK(archive.date[76] && !memcmp(&archive,&copy,sizeof copy));
        #include "career_test.inc"
        FILE *f=fopen(arc_file,"wb");
        if(f)fclose(f);
        arc_read_file();CHECK(arc_fault && !arc_save());
        arc_tab=1;kit_begin();arc_key(SDLK_r);
        Archive blocked=archive;
        arc_key(SDLK_s);CHECK(kit_changed(kit_edit()) && !memcmp(&blocked,&archive,sizeof blocked));
        remove(arc_file);rmdir(dir);
    }else CHECK(0);
    cryo_agents=ca;players[local_player_no]=pl;ingame=ig;research=re;
    screentype=st;refresh_equip_list=refresh;
    arc_file[0]=0;archive=(Archive){.tag="SWAR002"};
    arc_read=arc_write=arc_start=arc_dirty=arc_confirm=arc_fault=arc_tab=0;
    kit_begin();
    fprintf(stderr,"GL dossier checks=%d failures=%d\n",checks,errors);
#undef CHECK
}
