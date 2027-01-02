// SPDX-License-Identifier: GPL-2.0-or-later
struct Objective *game_used_objectives;
ushort next_used_objective;
struct Objective *game_used_lvl_objectives;
ushort next_used_lvl_objective;
struct Command *game_commands;
ushort next_command;
short current_level;

static void test_civil_objectives(void){
    int mission=env_mission,map=env_map,level=current_level;
    struct Mission saved=mission_list[1];
    struct Objective *previous=game_used_objectives;
    ushort count=next_used_objective;
    struct Objective *old_goals=game_used_lvl_objectives;
    struct Command *old_commands=game_commands;
    ushort old_count=next_used_lvl_objective,old_next=next_command;
    struct Thing actors[12];
    memcpy(actors,pool,sizeof actors);
    for(int i=1;i<12;i++){
        pool[i]=(struct Thing){.ThingOffset=i,.Type=TT_PERSON};
        pool[i].U.UPerson.Group=10+i;
        pool[i].U.UPerson.UniqueID=i-1;
    }
    // Both heads matter, including hidden failure conditions. Numeric
    // counts and coordinates coincide with a bystander's slot or group.
    pool[6].U.UPerson.Group=0x9f;
    pool[7].U.UPerson.Group=0;
    pool[8].U.UPerson.Group=3;
    pool[8].U.UPerson.EffectiveGroup=31;
    pool[10].Type=TT_VEHICLE;
    struct Objective goals[]={
        {0},
        {.Type=GAME_OBJ_P_NEAR,.Thing=1,.Y=2,.Next=2},
        {.Type=GAME_OBJ_P_PERS_G,.Thing=14,.Arg2=3,.Next=3},
        {.Type=GAME_OBJ_MEM_G_USE_V,.Thing=10,.Arg2=15,.Y=8,.Next=4},
        {.Type=GAME_OBJ_TIME,.Thing=8,.Next=65535},
        {.Type=GAME_OBJ_PROTECT_G,.Thing=31,.Flags=GObjF_HIDDEN,.Next=6},
        {.Type=GAME_OBJ_MEM_G_DEAD,.Thing=0,.Arg2=3,.Next=7},
        {.Type=GAME_OBJ_P_ARRIVES,.Thing=9,.Y=8,.Next=7},
        {.Type=GAME_OBJ_P_DEAD,.Thing=8}, // unrelated mission
    };
    env_mission=1;env_map=12;current_level=17;
    game_commands=NULL;
    mission_list[1]=(struct Mission){.SuccessHead=1,.FailHead=5};
    game_used_objectives=goals;
    next_used_objective=sizeof goals/sizeof goals[0];
    civil_protect_mission();
    for(int i=1;i<=7;i++)assert(civil_protected(&pool[i]));
    assert(civil_protected(&pool[9]) && !civil_protected(&pool[8]));
    pool[1].U.UPerson.UniqueID++;
    pool[10].Type=TT_PERSON;
    assert(!civil_protected(&pool[1]) && !civil_protected(&pool[10]));

    goals[1]=(struct Objective){.Type=GAME_OBJ_MEM_G_NEAR,.Thing=8,.Arg2=21,.Y=3,.Map=12,.Level=2,.Next=2};
    goals[2]=(struct Objective){.Type=GAME_OBJ_P_DEAD,.Thing=1,.Map=11,.Next=3};
    goals[3]=(struct Objective){.Type=GAME_OBJ_P_DEAD,.Thing=2,.Level=3,.Next=4};
    goals[4]=(struct Objective){.Type=GAME_OBJ_ALL_G_USE_V,.Thing=10,.Arg2=0};
    mission_list[1].FailHead=0;
    civil_protect_mission();
    for(int i=1;i<12;i++)assert(!!civil_protected(&pool[i])==(i==8 || i==11));

    struct Objective level_goals[]={
        {0},
        {.Type=GAME_OBJ_P_DEAD,.Thing=5},
        {.Type=GAME_OBJ_PROTECT_G,.Thing=31},
        {.Type=GAME_OBJ_PERSUADE_P,.Thing=7},
        {.Type=GAME_OBJ_PROTECT_G,.Thing=3},
    };
    struct Command commands[]={
        {0},
        {.Type=PCmd_WAIT_OBJV,.OtherThing=1},
        {.Type=PCmd_WAND_OBJV,.OtherThing=2},
        {.Type=PCmd_UNTIL_OBJV,.OtherThing=3},
        {.Type=PCmd_WAIT_OBJV,.OtherThing=-1},
        {.Type=PCmd_UNTIL_OBJV,.OtherThing=5},
        {.Type=PCmd_WAIT_TIME,.OtherThing=4},
    };
    game_used_objectives=NULL;
    game_used_lvl_objectives=level_goals;
    next_used_lvl_objective=sizeof level_goals/sizeof level_goals[0];
    game_commands=commands;next_command=sizeof commands/sizeof commands[0];
    civil_protect_mission();
    for(int i=1;i<12;i++)assert(!!civil_protected(&pool[i])==(i>=5 && i<=7));
    puts("PASS civil level goals WAIT/WAND/UNTIL_OBJV, invalid indices and unrelated commands");
    env_mission=-1;
    civil_protect_mission();
    for(int i=1;i<12;i++)assert(!civil_protected(&pool[i]));
    puts("PASS civil objectives success, failure, hidden goals, group fields, slot reuse and mission reset");

    struct TngUPerson *p=&pool[8].U.UPerson;
    p->ComHead=1;assert(civil_protected(&pool[8]));p->ComHead=0;
    p->ComCur=2;assert(civil_protected(&pool[8]));p->ComCur=0;
    p->Within=3;assert(civil_protected(&pool[8]));p->Within=0;
    assert(!civil_protected(&pool[8]));
    puts("PASS civil scripts command queue, active command and movement limits");
    pool[8].State=PerSt_WANDER;
    p->ComHead=1;p->ComCur=2;
    pool[8].SubState=PCmd_WAND_OBJV;assert(civil_protected(&pool[8]));
    pool[8].SubState=PCmd_WAND_TIME;assert(!civil_protected(&pool[8]));
    p->Within=3;assert(civil_protected(&pool[8]));p->Within=0;
    civil_protect_person(8);assert(civil_protected(&pool[8]));
    assert(p->ComHead==1 && p->ComCur==2);
    puts("PASS civil timed wander, conditional wander, restricted area and protected pedestrian");
    memcpy(pool,actors,sizeof actors);
    env_mission=mission;env_map=map;current_level=level;mission_list[1]=saved;
    game_used_objectives=previous;next_used_objective=count;
    game_used_lvl_objectives=old_goals;next_used_lvl_objective=old_count;
    game_commands=old_commands;next_command=old_next;
    civil_protect_mission();
}
