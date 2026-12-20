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
    int w=WEP_MINIGUN;
    draft.amount[w]=1;
    ingame.Credits=10000000;
    research.WeaponsCompleted=0;
    CHECK(arc_shop() && kit_plan(1) && !arm_amount(0,w));
    research.WeaponsCompleted=GUN(w);
    ingame.Credits=0;
    CHECK(kit_plan(1) && !arm_amount(0,w));
    ingame.Credits=10000000;
    cryo_agents.Weapons[0]=0x7d;
    CHECK(kit_plan(1) && ingame.Credits==10000000);
    cryo_agents.Weapons[0]=0;
    arc_key(SDLK_RETURN);
    CHECK(arc_confirm && !arm_amount(0,w) && ingame.Credits==10000000);
    arc_key(SDLK_RETURN);
    CHECK(arm_amount(0,w)==1 && players[local_player_no].Weapons[0]==GUN(w) && archive.date[79]);
    CHECK(kit_plan(1) && ingame.Credits==10000000-100*weapon_defs[w].Cost);
    arc_key(SDLK_r);arc_key(SDLK_p);
    CHECK(draft.amount[8] && !arm_amount(0,8));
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
