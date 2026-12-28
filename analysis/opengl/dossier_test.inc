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
    arc_tab=1;draft=(Kit){0};
    {
        long credits=ingame.Credits;
        arc_confirm=1;
        kit_click(SDL_BUTTON_LEFT,19,153);kit_click(SDL_BUTTON_RIGHT,20,167);
        kit_click(SDL_BUTTON_MIDDLE,20,153);kit_click(SDL_BUTTON_LEFT,20,288);
        CHECK(arc_confirm && arc_gun==1 && !draft.amount[1]);
        kit_click(SDL_BUTTON_LEFT,20,153);
        CHECK(!arc_confirm && draft.amount[1]==1 && ingame.Credits==credits && !arc_guns(0));
        kit_click(SDL_BUTTON_RIGHT,341,166);
        CHECK(!draft.amount[1]);
        for(int i=0;i<5;i++)kit_click(SDL_BUTTON_LEFT,30,153+15*(WEP_NUCLGREN-1));
        CHECK(kit_first==1 && arc_gun==WEP_NUCLGREN && draft.amount[arc_gun]==WEAPONS_FOURPACK_MAX_COUNT);
        kit_click(SDL_BUTTON_RIGHT,30,153+15*(WEP_NUCLGREN-1));
        CHECK(draft.amount[arc_gun]==WEAPONS_FOURPACK_MAX_COUNT-1);
        arc_gun=1;arc_key(SDLK_UP);
        CHECK(kit_first==KIT_LIMIT-8 && arc_gun==KIT_LIMIT);
        kit_click(SDL_BUTTON_LEFT,341,286);CHECK(arc_gun==KIT_LIMIT);
        kit_click(SDL_BUTTON_LEFT,25,153+(WEP_ENERGYSHLD-kit_first)*15);
        CHECK(arc_gun==WEP_ENERGYSHLD && !draft.amount[arc_gun]);
        arc_gun=KIT_LIMIT;arc_key(SDLK_DOWN);
        CHECK(kit_first==1 && arc_gun==1);
        draft=(Kit){0};
    }
    int w=WEP_MINIGUN;
    draft.amount[w]=1;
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
    arc_key(SDLK_f);CHECK(!draft.amount[w] && cryo_agents.Weapons[0]==0x7d);
    arc_key(SDLK_z);CHECK(draft.amount[w]==1);
    cryo_agents.Weapons[0]=0;
    draft.amount[WEP_UZI]=1;
    research.WeaponsCompleted=GUN(w)|GUN(WEP_UZI);
    ingame.Credits=100*weapon_defs[w].Cost;
    arc_gun=w;arc_confirm=1;arc_key(SDLK_f);
    CHECK(!arc_confirm && draft.amount[w] && !draft.amount[WEP_UZI]);
    CHECK(!kit_plan(0) && !kit_balance && !arc_guns(0) && ingame.Credits==100*weapon_defs[w].Cost);
    arc_key(SDLK_z);arc_gun=WEP_UZI;arc_key(SDLK_f);
    CHECK(!draft.amount[w] && draft.amount[WEP_UZI]);
    arc_key(SDLK_z);research.WeaponsCompleted=GUN(w);
    ingame.Credits=10000000;
    arc_key(SDLK_f);CHECK(draft.amount[w] && !draft.amount[WEP_UZI]);
    arc_key(SDLK_RETURN);
    CHECK(arc_confirm && !arm_amount(0,w) && ingame.Credits==10000000);
    arc_key(SDLK_RETURN);
    CHECK(arm_amount(0,w)==1 && players[local_player_no].Weapons[0]==GUN(w) && archive.date[79]);
    CHECK(kit_plan(1) && ingame.Credits==10000000-100*weapon_defs[w].Cost);
    CHECK(kit_slots==1 && kit_balance==ingame.Credits && !kit_units);
    research.WeaponsCompleted=0;arc_key(SDLK_f);
    CHECK(draft.amount[w] && arm_amount(0,w)==1);
    research.WeaponsCompleted=GUN(w);
    draft.amount[w]=0;kit_plan(0);
    CHECK(kit_slots==1 && kit_balance==ingame.Credits && !kit_cost);
    arc_key(SDLK_r);arc_key(SDLK_p);
    CHECK(draft.amount[8] && !arm_amount(0,8));
    {
        Kit source=draft,previous=archive.kits[1][1];
        long balance=ingame.Credits;
        kit_source=0;arc_key(SDLK_v);CHECK(!memcmp(&source,&draft,sizeof draft));
        arc_key(SDLK_b);CHECK(kit_source==1);
        arc_key(SDLK_RIGHT);arc_key(SDLK_2);arc_confirm=1;
        CHECK(!kit_cursor && !kit_end);
        Kit original=draft;
        arc_key(SDLK_v);
        CHECK(arc_agent==1 && arc_slot==1 && !arc_confirm && draft.role==source.role);
        CHECK(!memcmp(draft.amount+1,source.amount+1,KIT_LIMIT) && !draft.amount[0]);
        CHECK(!memcmp(&previous,&archive.kits[1][1],sizeof previous) && ingame.Credits==balance);
        CHECK(!arm_amount(1,w) && arm_amount(0,w)==1);
        arc_confirm=1;arc_key(SDLK_z);
        CHECK(!arc_confirm && !memcmp(&draft,&original,sizeof draft));
        arc_key(SDLK_y);CHECK(draft.amount[8] && kit_cursor==1);
        arc_key(SDLK_v);CHECK(kit_cursor==1);
        arc_key(SDLK_z);arc_key(SDLK_r);arc_key(SDLK_y);
        CHECK(kit_cursor==1 && kit_end==1 && draft.role==(original.role+1)%6 && !draft.amount[8]);
        for(int i=0;i<20;i++)arc_key(SDLK_r);
        CHECK(kit_cursor==16 && kit_end==16);
        for(int i=0;i<17;i++)arc_key(SDLK_z);
        CHECK(!kit_cursor && draft.role==(original.role+5)%6);
        for(int i=0;i<17;i++)arc_key(SDLK_y);
        CHECK(kit_cursor==16 && draft.role==(original.role+21)%6);
        CHECK(!memcmp(&previous,&archive.kits[1][1],sizeof previous) && ingame.Credits==balance);
        arc_key(SDLK_r);arc_key(SDLK_v);CHECK(draft.role==source.role);
        arc_key(SDLK_LEFT);arc_key(SDLK_1);arc_key(SDLK_v);kit_source=0;
        CHECK(!arc_agent && !arc_slot && draft.amount[8]);
    }
    char dir[]="arc-test-XXXXXX";
    if(mkdtemp(dir)){
        snprintf(arc_file,sizeof arc_file,"%s/test.dat",dir);
        arc_key(SDLK_s);
        Archive copy=archive;
        archive=(Archive){.tag="SWAR002"};
        arc_read_file();
        CHECK(archive.date[76] && !memcmp(&archive,&copy,sizeof copy));
        #include "career_test.inc"
        FILE *f=fopen(arc_file,"wb");
        if(f)fclose(f);
        arc_read_file();CHECK(arc_fault && !arc_save());
        remove(arc_file);rmdir(dir);
    }else CHECK(0);
    cryo_agents=ca;players[local_player_no]=pl;ingame=ig;research=re;
    screentype=st;refresh_equip_list=refresh;
    arc_file[0]=0;archive=(Archive){.tag="SWAR002"};
    arc_read=arc_write=arc_start=arc_dirty=arc_confirm=arc_fault=arc_tab=0;
    arc_select();
    fprintf(stderr,"GL dossier checks=%d failures=%d\n",checks,errors);
#undef CHECK
}
