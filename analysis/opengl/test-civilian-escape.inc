// SPDX-License-Identifier: GPL-2.0-or-later
static void test_civil_exits(void){
    unsigned tick=env_tick;
    env_tick=100;
    int x=8320,z=8320,k=city_index(x,z),via;
    struct Thing walker={.Type=TT_PERSON,.SubType=SubTT_PERS_BRIEFCASE_M,.Health=70,
        .X=x<<8,.Z=z<<8,.Radius=28};
    walker.U.UPerson.UniqueID=17;
    struct Thing before=walker;
    NavPoint start=nav_pos(&walker);
    CivilExit run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx==384 && !run.dz && !run.cover);
    // At this distance the straight ray ends beyond the dangerous cell.
    // Check both the interior and the endpoint, not just the destination.
    Uint8 risk[128*128]={0};
    for(int i=1;i<=2;i++){
        risk[k+i]=1;
        run=civil_exit(&walker,x-768,z,risk);
        assert(run.dx>0 && run.dz && !run.cover && risk[k+i]);
        risk[k+i]=0;
    }
    street[k+1].rubble=env_tick;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx>0 && run.dz && !run.cover);
    street[k+1].rubble=0;
    test_map[k+1].Texture=1;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx>0 && run.dz && !run.cover);
    test_map[k+1].Texture=0;
    street[k+1].fire=env_tick;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx>0 && run.dz && !run.cover);
    street[k+1].fire=0;
    city_stats.groups=1;
    wrecks[0]=(Wreck){.born=env_tick,.count=1,.chip={{x+160,z,0,0}}};
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx>0 && run.dz && !run.cover);
    assert(nav_edge(&walker,start,(NavPoint){x+run.dx,z+run.dz},&via)>0);
    wrecks[0]=(Wreck){0};city_stats.groups=0;
    puts("PASS civil exits clear street, projected fire inside and at end, rubble, water, flames, solid debris");

    // The walker is east of a wall. Continuing east leaves them exposed,
    // whereas heading diagonally puts solid masonry between them and danger.
    struct Thing owner=pool[1];
    pool[1]=(struct Thing){.Type=TT_BUILDING};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    obstacles[1]=(struct ColVect){.X1=x-384,.X2=x-384,.Z1=z+50,.Z2=z+280};
    test_map[city_index(x-384,z+50)].ColHead=1;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx>0 && run.dz>0 && run.cover);
    struct Thing other=walker;
    while(civil_profile(&other)!=CIV_CAUTIOUS)other.U.UPerson.UniqueID++;
    assert(civil_exit(&other,x-768,z,NULL).cover);
    while(civil_profile(&other)!=CIV_IMPULSIVE)other.U.UPerson.UniqueID++;
    CivilExit fast=civil_exit(&other,x-768,z,NULL);
    assert(!fast.cover && fast.dx==384 && !fast.dz);
    puts("PASS civil same corner, cautious pedestrian takes shelter and impulsive pedestrian gains distance");
    NavPoint end={x+run.dx,z+run.dz};
    assert(nav_edge(&walker,start,end,&via)>0 && !via);
    assert(wall_passage((NavPoint){x-768,z},end,0,0)<0);
    obstacles[1].Y1=208;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx==384 && !run.dz && !run.cover);
    obstacles[1].Y1=0;
    gaps[0]=(Gap){.owner=1,.vector=1,.p={x-384,0,z+150},.half=150,.uz=1,.ready=env_tick+1};
    gap_count=1;
    assert(civil_exit(&walker,x-768,z,NULL).cover);
    env_tick++;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(run.dx==384 && !run.dz && !run.cover);
    gaps[0]=(Gap){0};gap_count=0;
    test_map[city_index(x-384,z+50)].ColHead=0;
    // A solid wall in the walker's way is not a reachable shelter.
    obstacles[1]=(struct ColVect){.X1=x+48,.X2=x+48,.Z1=z-512,.Z2=z+512};
    test_map[k].ColHead=1;
    run=civil_exit(&walker,x-768,z,NULL);
    assert(!run.dx && run.dz && !run.cover);
    test_map[k].ColHead=0;links[1]=(struct ColVectList){0};
    obstacles[1]=(struct ColVect){0};pool[1]=owner;
    puts("PASS civil shelter reachable corner, height, scheduled breach and blocked approach");

    // Leave a burning start through every possible pattern of open
    // neighbours. A backward escape is a last resort, never a shortcut.
    static const int tiles[]={1,129,128,127,-1,-129,-128,-127};
    street[k].fire=env_tick;
    for(int mask=0;mask<256;mask++){
        for(int i=0;i<8;i++)street[k+tiles[i]].fire=(mask&(1<<i))?0:env_tick;
        run=civil_exit(&walker,x-768,z,NULL);
        CivilExit again=civil_exit(&walker,x-768,z,NULL);
        assert(run.dx==again.dx && run.dz==again.dz && !run.cover);
        assert(!!(run.dx || run.dz)==!!mask);
        if(!mask)continue;
        if(mask&0xc7)assert(run.dx>=0);
        assert(nav_edge(&walker,start,(NavPoint){x+run.dx,z+run.dz},&via)>0);
    }
    run=civil_exit(&walker,x,z,NULL);
    assert((run.dx || run.dz) && !run.cover);
    assert(!memcmp(&walker,&before,sizeof walker));
    street[k].fire=0;env_tick=tick;
    puts("PASS civil escape 256 burning starts, rear exit only when trapped, deterministic and no actor edits");
}
