// SPDX-License-Identifier: GPL-2.0-or-later
static void test_route_corners(struct Thing *a){
    // Both endpoints are safe. The diagonal enters the cell east of the
    // start for just one unit along X, between two terrain samples.
    NavPoint start={4009,4008},end={4201,4200};
    int k=city_index(4096,4095),via;
    Street prior=street[k];
    struct Thing walker=*a;
    walker.X=4009<<8;walker.Z=4008<<8;
    Route direct={0},detour={0};
    assert(plan_path(&walker,end,&direct,0) && direct.count==1);
    street[k].fire=env_tick;
    env_live++;
    assert(fire_ahead(start,&direct)==k); // Both endpoints are safe.
    direct.target=4;assert(!fire_ahead(start,&direct));direct.target=0;
    direct.next=0;assert(!fire_ahead(start,&direct));direct.next=1;
    env_live--;
    assert(nav_edge(&walker,start,end,&via)<0);
    assert(nav_edge(&walker,end,start,&via)<0);
    assert(plan_path(&walker,end,&detour,0) && detour.count==2);
    int dx=1,dz=1;
    assert(route_step(&walker,&direct,&dx,&dz,0) && !dx && !dz && !direct.count);
    // A unit already on fire must be able to leave in either direction.
    NavPoint exit={4100,4090};
    assert(nav_edge(&walker,exit,start,&via)>0 && nav_edge(&walker,exit,end,&via)>0);
    assert(nav_edge(&walker,start,exit,&via)<0);
    unsigned now=env_tick;
    env_tick+=burn_time();
    assert(nav_edge(&walker,start,end,&via)>0);
    env_tick=now;
    street[k]=prior;
    test_map[k].Flags2|=MEF2_Unkn04;
    assert(nav_edge(&walker,start,end,&via)<0);
    assert(!nav_cells_clear((NavPoint){4032,4000},(NavPoint){4608,4000}));
    assert(!nav_cells_clear((NavPoint){4150,4400},(NavPoint){4150,3630}));
    assert(!nav_cells_clear((NavPoint){255,4000},start));
    assert(!nav_cells_clear(start,(NavPoint){32512,4000}));
    assert(!nav_cells_clear(exit,exit) && nav_cells_clear(start,start));
    test_map[k].Flags2=0;
    // Touching only a vertex must not count as entering either side cell,
    // even if an elevation sample falls on the vertex itself.
    int corner=city_index(4096,4096);
    test_map[corner].Flags2|=MEF2_Unkn01;
    NavPoint west={4000,4192},east={4192,4000};
    assert(nav_edge(&walker,west,east,&via)>0 && nav_edge(&walker,east,west,&via)>0);
    west.z+=1.f/256;
    assert(nav_edge(&walker,west,east,&via)<0 && nav_edge(&walker,east,west,&via)<0);
    test_map[corner].Flags2=0;
    puts("PASS diagonal detour, live interruption, escape, burnout, closed corner and vertex contact");
}
static void test_guide_layout(void){
    // All four 3x5 glyphs must survive conversion through the GL parameter.
    const int digit[]={072232,071747,074747,044755};
    for(int focus=0;focus<=4;focus++){
        int selected=0;
        for(int slot=0;slot<4;slot++){
            float value=guide_badge(slot,focus);
            assert(((int)value&0x7fff)==digit[slot]);
            assert(((int)value>>15)==(slot+1==focus));
            selected+=value>=32768;
        }
        assert(selected==!!focus);
    }
    puts("PASS squad badge 20 slot/focus pairs, 15 glyph bits unchanged, one highlighted endpoint at most");
    int cases=0;
    for(int r=10;r<=15;r+=5){
        struct ShEnginePoint p[4]={0};
        for(int i=0;i<4;i++){p[i].X=480;p[i].Y=270;}
        guide_layout(p,15,r,960,540);
        for(int i=0;i<4;i++)assert(p[i].X==480+(2*i-3)*r);
        // A 3:4:5 triangle is already tangent. Increasing the vertical
        // separation should never push the two destinations farther apart.
        p[0].X=350;p[1].X=350+6*r/5;p[1].Y=270+8*r/5;
        guide_layout(p,3,r,960,540);
        assert(p[0].X==350 && p[1].X==350+6*r/5);
        p[1].X=350;p[1].Y=270+2*r;
        guide_layout(p,3,r,960,540);
        assert(p[0].X==350 && p[1].X==350);
        // Slots 1 and 3 arrive in reverse screen order. The other
        // two are absent, even though their coordinates coincide.
        p[0].X=352;p[2].X=350;p[1].X=p[3].X=351;
        guide_layout(p,5,r,960,540);
        assert(p[0].X==351+r && p[2].X==351-r && p[1].X==351 && p[3].X==351);
        // Dense clusters at both edges and mid-screen. Include broken
        // chains, vertical separation and all 15 active slot masks.
        unsigned seed=37;
        for(int mask=1;mask<16;mask++)for(int k=0;k<1024;k++){
            struct ShEnginePoint original[4]={0};
            int width=k%2?960:1920;
            int start=k%3==0?0:k%3==1?width-3*r:width/2;
            for(int i=0;i<4;i++){
                seed=1664525u*seed+1013904223u;
                original[i].X=start+((seed>>8)%(3*r));
                original[i].Y=240+((seed>>20)%(3*r));
                original[i].Depth=100+i;
            }
            memcpy(p,original,sizeof p);
            guide_layout(p,mask,r,width,width*9/16);
            for(int i=0;i<4;i++){
                assert(p[i].Y==original[i].Y && p[i].Depth==original[i].Depth);
                if(!(mask&(1<<i))){assert(p[i].X==original[i].X);continue;}
                assert(p[i].X>=r && p[i].X<=width-r);
                for(int j=0;j<i;j++)if(mask&(1<<j)){
                    int dx=p[i].X-p[j].X,dy=p[i].Y-p[j].Y;
                    assert(dx*dx+dy*dy>=4*r*r);
                    if(abs(dy)<2*r)assert((dx>0)==(original[i].X>=original[j].X));
                }
            }
            cases++;
        }
    }
    printf("PASS badge layout %d clusters, both radii, all slot masks, edges, shared goals, tangency and unchanged depth\n",cases);
    // Re-check separation after clipping Y. Include off-screen slots,
    // a non-byte-aligned viewport, empty masks and two touching pairs.
    int edges=0,panels=0;
    for(int r=10;r<=15;r+=5){
        enum { W=323,H=241,PITCH=(W+7)/8 };
        Uint8 hud[PITCH*H];
        for(int mask=0;mask<16;mask++)for(int k=0;k<1024;k++){
            struct ShEnginePoint p[4]={0};
            for(int i=0;i<4;i++){
                p[i].X=k%3==0?i:k%3==1?W-1-i:W/2+i;
                int y=(k*(i+1)+7*i)%(3*r);
                p[i].Y=k&(1<<(i+3))?y:H-y-1;
                p[i].Depth=100+i;
            }
            struct ShEnginePoint orig[4];memcpy(orig,p,sizeof orig);
            guide_layout(p,mask,r,W,H);
            for(int i=0;i<4;i++){
                assert(p[i].Depth==orig[i].Depth);
                if(!(mask&(1<<i))){assert(!memcmp(p+i,orig+i,sizeof *p));continue;}
                assert(p[i].X>=r && p[i].X<=W-r);
                int y=orig[i].Y;
                assert(p[i].Y==(y<r?r:y>H-r?H-r:y));
                for(int j=0;j<i;j++)if(mask&(1<<j)){
                    int dx=p[i].X-p[j].X,dy=p[i].Y-p[j].Y;
                    assert(dx*dx+dy*dy>=4*r*r);
                }
            }
            edges++;
        }
        for(int step=-1;step<=1;step+=2)for(int depth=0;depth<=6*r+1;depth++){
            memset(hud,0,sizeof hud);
            for(int j=0;j<depth;j++)memset(hud+PITCH*(step>0?j:H-1-j),255,PITCH);
            Billboard b[6]={0};
            int y=step>0?r:H-r;
            for(int i=0;i<6;i++){
                b[i].xywh[0]=r+i*2*r;b[i].xywh[1]=y;
                b[i].xywh[2]=b[i].xywh[3]=r;
                b[i].effect[0]=i==4?42:43;
                b[i].effect[2]=i==5?0:guide_badge(i%4,2);
                b[i].effect[3]=111+i;
            }
            Billboard expected[6];memcpy(expected,b,sizeof b);
            if(depth<=6*r)for(int i=0;i<4;i++)expected[i].xywh[1]+=step*depth;
            guide_clear_panels(b,6,hud,W,H);
            assert(!memcmp(expected,b,sizeof b));
            panels++;
        }
        // A panel shifts the first badge but it cannot cover its
        // neighbour. A one-pixel obstruction on the right counts too.
        memset(hud,0,sizeof hud);
        hud[(2*r-1)*PITCH+(2*r-1)/8]=1u<<((2*r-1)%8);
        Billboard close[2]={0};
        for(int i=0;i<2;i++){
            close[i].xywh[0]=close[i].xywh[2]=close[i].xywh[3]=r;
            close[i].xywh[1]=r+i*2*r;
            close[i].effect[0]=43;close[i].effect[2]=guide_badge(i,0);
        }
        guide_clear_panels(close,2,hud,W,H);
        assert(close[0].xywh[1]==5*r && close[1].xywh[1]==3*r);
    }
    printf("PASS badge edges %d layouts, %d panel depths, clipping before packing, two radii, no new overlap\n",edges,panels);
    // Deliberately use an odd pitch. Four adjacent numbers can be in
    // reverse slot order and one can be the inverted preview endpoint.
    int margins=0;
    for(int r=10;r<=15;r+=5){
        enum { W=647,H=363,P=(W+7)/8 };
        Uint8 hud[P*H];
        for(int reverse=0;reverse<2;reverse++)for(int depth=0;depth<=6*r;depth++){
            memset(hud,0,sizeof hud);
            for(int y=0;y<H;y++)for(int x=0;x<depth;x++)hud[y*P+x/8]|=1u<<(x&7);
            Billboard b[4]={0};
            for(int i=0;i<4;i++){
                b[i].xywh[0]=r+2*r*(reverse?3-i:i);
                b[i].xywh[1]=H*2/3;b[i].xywh[2]=b[i].xywh[3]=r;
                b[i].effect[0]=43;b[i].effect[2]=guide_badge(i,3);
                b[i].effect[3]=109+i;
            }
            Billboard expected[4];memcpy(expected,b,sizeof b);
            for(int i=0;i<4;i++)expected[i].xywh[0]+=depth;
            guide_clear_panels(b,4,hud,W,H);
            assert(!memcmp(expected,b,sizeof b));
            margins++;
        }
        // A later marker cannot advance into the panel at its right.
        // Neither the first marker nor its neighbour may cross the other.
        memset(hud,0,sizeof hud);
        Billboard b[4]={0};
        for(int j=0;j<4;j++){
            b[j].xywh[0]=j<2?r+2*r*j:W/5-8+(j==2?-r:r);
            b[j].xywh[1]=j<2?H/3:H-100;
            b[j].xywh[2]=b[j].xywh[3]=r;
            b[j].effect[0]=43;b[j].effect[2]=guide_badge(j,0);
        }
        for(int x=0;x<W/5;x++){
            hud[(H-100)*P+x/8]|=1u<<(x&7);
            if(x<r || x>=4*r)hud[(H/3)*P+x/8]|=1u<<(x&7);
        }
        guide_clear_panels(b,4,hud,W,H);
        assert(b[0].xywh[0]==r && b[1].xywh[0]==3*r);
        assert(b[2].xywh[0]==W/5+r && b[3].xywh[0]==W/5+3*r);
        // No jump across the whole radar, even with ample room beyond it.
        b[0].xywh[1]=H-100;
        guide_clear_panels(b,1,hud,W,H);
        assert(b[0].xywh[0]==r);
    }
    printf("PASS badge radar %d strip layouts, reversed slots, paired movement, rollback, deep panel and depth preserved\n",margins);
}
static void test_squad_guide(struct Thing *a,Route *r){
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F7,.mod=KMOD_RCTRL|KMOD_CAPS}};
    struct Thing saved[3],*team[3];
    Route prior[3],original=*r;
    int direct=players[0].DirectControl[0],cursor=nav_cursor;
    unsigned turn=nav_turn;
    for(int i=0;i<3;i++){
        struct Thing *peer=pool+3+i;
        saved[i]=*peer;prior[i]=routes[3+i];
        team[i]=players[0].MyAgent[i+1];
        players[0].MyAgent[i+1]=peer;
        *peer=*a;peer->ThingOffset=3+i;peer->U.UPerson.UniqueID+=i+1;
        routes[3+i]=original;routes[3+i].uid=peer->U.UPerson.UniqueID;
    }
    players[0].DirectControl[0]=4;
    GuideLine lines[4];
    assert(!guide_enabled && guide_key(&key) && guide_enabled==GUIDE_SQUAD);
    key.repeat=1;assert(guide_key(&key) && guide_enabled==GUIDE_SQUAD);key.repeat=0;
    assert(collect_guides(lines,1)==15 && guide_budget(lines,64)>4);
    test_guide_layout();
    // Agent 3 remains under direct control. Address every HUD slot from
    // both keyboards without assigning a new destination or running A*.
    SDL_KeyboardEvent digit={.type=SDL_KEYDOWN,.keysym={.mod=KMOD_RCTRL|KMOD_LSHIFT|KMOD_NUM}};
    for(int pad=0;pad<2;pad++)for(int slot=0;slot<4;slot++){
        struct Thing *peer=players[0].MyAgent[slot];
        Route *order=routes+peer->ThingOffset;
        Route before=*order;
        RouteReceipt receipt=guide_reports[slot];
        RouteReport pending;
        digit.keysym.sym=(pad?SDLK_KP_1:SDLK_1)+slot;
        assert(guide_key(&digit) && guide_key(&digit) && order->alternative);
        assert(guide_report(slot,&pending) && pending.state==ROUTE_QUEUED);
        for(int j=0;j<4;j++)assert(routes[players[0].MyAgent[j]->ThingOffset].alternative==(j==slot));
        assert(players[0].DirectControl[0]==4 && cursor==nav_cursor && turn==nav_turn);
        order->alternative=0;
        guide_reports[slot]=receipt;
        digit.repeat=1;assert(guide_key(&digit) && !order->alternative);
        digit.keysym.mod=0;
        assert(guide_key(&digit) && !memcmp(order,&before,sizeof before));
        digit.repeat=0;assert(!guide_key(&digit));
        digit.keysym.mod=KMOD_LCTRL|KMOD_RSHIFT|KMOD_CAPS;
    }
    assert(!guide_digits);
    digit.keysym.sym=SDLK_2;
    int extra[]={KMOD_ALT,KMOD_GUI,KMOD_MODE};
    for(unsigned i=0;i<SDL_arraysize(extra);i++){
        digit.keysym.mod=KMOD_CTRL|KMOD_SHIFT|extra[i];assert(!guide_key(&digit));
    }
    digit.keysym.mod=KMOD_CTRL;assert(!guide_key(&digit));
    digit.keysym.mod=KMOD_SHIFT;assert(!guide_key(&digit));
    digit.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
    in_network_game=1;assert(!guide_key(&digit));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&digit));pktrec_mode=PktR_NONE;
    execute_commands=0;assert(!guide_key(&digit));execute_commands=1;
    env_on=0;assert(!guide_key(&digit));env_on=1;
    digit.type=SDL_KEYUP;assert(!guide_key(&digit));digit.type=SDL_KEYDOWN;
    players[0].MyAgent[1]=NULL;
    assert(guide_key(&digit) && !routes[4].alternative && !routes[3].alternative);
    players[0].MyAgent[1]=pool+3;
    routes[3].target=1;pool[4].Flag2|=TgF2_KnockedOut;pool[5].U.UPerson.GotoZ++;
    assert(collect_guides(lines,1)==1);
    for(int i=1;i<4;i++){
        digit.keysym.sym=SDLK_1+i;
        assert(guide_key(&digit) && !routes[2+i].alternative && !r->alternative);
    }
    assert(players[0].DirectControl[0]==4);
    routes[3].target=0;pool[4].Flag2&=~TgF2_KnockedOut;pool[5].U.UPerson.GotoZ--;
    assert(collect_guides(lines,1)==15);
    key.keysym.mod=KMOD_LSHIFT;
    assert(guide_key(&key) && guide_enabled==GUIDE_SINGLE && collect_guides(lines,0)==4);
    assert(!guide_key(&digit) && !routes[5].alternative);
    key.keysym.mod=KMOD_LCTRL;
    assert(guide_key(&key) && guide_enabled==GUIDE_SQUAD);
    players[0].DirectControl[0]=0;
    assert(collect_guides(lines,1)==15 && !collect_guides(lines,0));
    int mods[]={KMOD_CTRL|KMOD_SHIFT,KMOD_CTRL|KMOD_ALT,KMOD_CTRL|KMOD_GUI,KMOD_CTRL|KMOD_MODE};
    for(unsigned i=0;i<SDL_arraysize(mods);i++){
        key.keysym.mod=mods[i];assert(!guide_key(&key) && guide_enabled==GUIDE_SQUAD);
    }
    key.keysym.mod=KMOD_LCTRL;
    in_network_game=1;assert(!guide_key(&key) && !collect_guides(lines,1));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&key) && !collect_guides(lines,1));pktrec_mode=PktR_NONE;
    assert(guide_key(&key) && !guide_enabled && !collect_guides(lines,1));
    assert(!guide_key(&digit) && !routes[5].alternative);
    assert(!memcmp(r,&original,sizeof original) && nav_turn==turn && nav_cursor==cursor);
    for(int i=0;i<3;i++){
        original.uid=pool[3+i].U.UPerson.UniqueID;
        assert(!memcmp(routes+3+i,&original,sizeof original));
        players[0].MyAgent[i+1]=team[i];pool[3+i]=saved[i];routes[3+i]=prior[i];
    }
    players[0].DirectControl[0]=direct;
    for(int n=1;n<=4;n++)for(int cap=0;cap<=70;cap++){
        for(int i=0;i<4;i++)lines[i].count=i<n?GUIDE_LIMIT:0;
        int expected=cap<n?0:SDL_min(cap,GUIDE_LIMIT);
        assert(guide_budget(lines,cap)==expected);
        for(int i=0;i<4;i++){
            int q=lines[i].quota;
            assert(q==(i<n?expected/n+(i<expected%n):0));
            if(!q)continue;
            assert(!guide_index(lines+i,0));
            for(int j=1;j<q;j++)assert(guide_index(lines+i,j)>guide_index(lines+i,j-1));
            if(q>1)assert(guide_index(lines+i,q-1)==GUIDE_LIMIT-1);
        }
    }
    lines[0].count=1;lines[1].count=2;lines[2].count=3;
    assert(guide_budget(lines,64)==64 && lines[3].quota==58);
    puts("PASS squad guide four slots, shared goal, 284 budgets, control switch, no route or search changes");
    puts("PASS remote route keys, four HUD slots, top row and keypad, held keys, no fallback or control change");
}
static void test_guide_approach(void){
    int corner=city_index(4096,4096),inside=city_index(4095,4095);
    Street saved=street[corner],near=street[inside];
    street[corner]=(Street){.rubble=env_tick};street[inside]=(Street){0};
    GuideLine line={0};
    // A diagonal just grazes one corner. No arrow stands on the debris.
    NavPoint west={4000,4192},east={4192,4000};
    assert(!guide_span(west,east,west,east) && !guide_span(east,west,east,west));
    // Rounding the two arrow centres can move this line across the
    // vertex. Both adjacent cells must be ignored, in both directions.
    street[inside].rubble=env_tick;
    for(int u=80;u<=106;u++)for(int v=80;v<=106;v++)for(int d=-1;d<=1;d+=2){
        Route tangent={.count=1,.next=1,.path={{4096+d*u,4096-d*v}}};
        NavPoint start={4096-d*u,4096+d*v};
        line.quota=line.count=guide_marks(&tangent,start,line.marks);
        assert(line.count>=3);
        for(int i=1;i<line.count;i++)assert(!guide_bars(&line,i));
    }
    street[inside].rubble=0;
    west.z+=1.f/256;
    assert(guide_span(west,east,west,east) && guide_span(east,west,east,west));
    for(int reverse=0;reverse<2;reverse++){
        Route diagonal={.count=1,.next=1};
        diagonal.path[0]=reverse?west:east;
        NavPoint here=reverse?east:west;
        line.quota=line.count=guide_marks(&diagonal,here,line.marks);
        assert(line.count==3 && !guide_bars(&line,1) && guide_bars(&line,2)==1);
        assert(!guide_rubble(line.marks[1].pos) && !guide_rubble(line.marks[2].pos));
        street[corner].fire=env_tick;
        assert(!guide_marks(&diagonal,here,line.marks));
        street[corner].fire=0;
    }
    // Two short segments enter the rubble on a bend. Their chord runs
    // through the opposite, clear tile and would report the wrong surface.
    Route turn={.count=2,.next=2,.path={{4100,3900},{4100,4100}}};
    NavPoint here={3900,4100};
    line.quota=line.count=guide_marks(&turn,here,line.marks);
    assert(line.count==5 && guide_bars(&line,3)==1);
    assert(!guide_bars(&line,1) && !guide_bars(&line,2) && !guide_bars(&line,4));
    assert(!guide_span(line.marks[2].pos,line.marks[3].pos,line.marks[2].pos,line.marks[3].pos));
    line.quota=2;
    assert(guide_bars(&line,1)==1);
    street[corner].rubble=0;street[inside].rubble=env_tick;
    line.quota=line.count=guide_marks(&turn,here,line.marks);
    assert(guide_span(line.marks[2].pos,line.marks[3].pos,line.marks[2].pos,line.marks[3].pos));
    for(int i=1;i<line.count;i++)assert(!guide_bars(&line,i));
    street[corner]=saved;street[inside]=near;
    // Every possible single warning must survive every degree of
    // thinning and be shown by exactly one retained approach arrow.
    line=(GuideLine){0};
    int cases=0;
    for(line.count=2;line.count<=GUIDE_LIMIT;line.count++){
        for(line.quota=2;line.quota<=line.count;line.quota++){
            for(int k=1;k<line.count;k++){
                line.marks[k].ahead=1;
                int shown=0;
                for(int i=1;i<line.quota;i++){
                    int bars=guide_bars(&line,i);
                    if(bars)assert(guide_index(&line,i-1)<k && k<=guide_index(&line,i));
                    shown+=bars;
                }
                assert(shown==1);cases++;
                line.marks[k].ahead=0;
            }
        }
    }
    printf("PASS rubble approach, diagonal in both directions, 1458 vertex contacts, bent paths, fire, clearance and %d thinned intervals\n",cases);
}
static void test_route_guide(struct Thing *a,Route *r){
    Route saved=*r;
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F7}};
    assert(!guide_enabled && !guided_order(a));
    assert(!guide_key(&key)); // plain F7 still resets zoom
    key.keysym.mod=KMOD_LSHIFT|KMOD_CTRL;
    assert(!guide_key(&key));
    key.keysym.mod=KMOD_RSHIFT|KMOD_NUM;
    in_network_game=1;assert(!guide_key(&key));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&key));pktrec_mode=PktR_NONE;
    env_on=0;assert(!guide_key(&key));env_on=1;
    key.type=SDL_KEYUP;assert(!guide_key(&key));key.type=SDL_KEYDOWN;
    assert(guide_key(&key) && guided_order(a)==r);
    key.repeat=1;assert(guide_key(&key) && guide_enabled);
    key.repeat=0;key.keysym.mod=KMOD_LSHIFT;
    assert(!guided_order(NULL) && !guided_order(pool+3));
    r->target=3;assert(!guided_order(a));r->target=0;
    a->U.UPerson.GotoX++;assert(!guided_order(a));a->U.UPerson.GotoX--;
    a->Flag2|=TgF2_KnockedOut;assert(!guided_order(a));a->Flag2&=~TgF2_KnockedOut;
    GuideMark marks[GUIDE_LIMIT];
    int n=guide_marks(r,nav_pos(a),marks);
    assert(n>2 && n<=GUIDE_LIMIT && !nav_dist(marks[0].pos,ordered_point(a)));
    for(int i=1;i<n;i++)assert(nav_safe(marks[i].pos) && nav_dist(marks[i].pos,nav_pos(a))>56);
    int cell=city_index(r->path[1].x,r->path[1].z);
    unsigned prior=street[cell].fire;
    street[cell].fire=env_tick;
    assert(!guide_marks(r,nav_pos(a),marks));
    street[cell].fire=prior;
    assert(!memcmp(r,&saved,sizeof saved));
    r->next=0;assert(!guided_order(a) && !guide_marks(r,nav_pos(a),marks));*r=saved;
    Route straight={.count=1,.next=1,.path={{5000,3500}}};
    int len=guide_marks(&straight,(NavPoint){4400,3500},marks);
    assert(len==7 && marks[1].pos.x==4918 && marks[1].towards.x>marks[1].pos.x);
    int patch=city_index(4918,3500);
    assert(!street[patch].rubble && !guide_rubble(marks[1].pos));
    street[patch].rubble=env_tick;
    GuideLine surface={0};
    surface.quota=surface.count=guide_marks(&straight,(NavPoint){4400,3500},surface.marks);
    assert(surface.count==len && guide_bars(&surface,1)==2 && guide_bars(&surface,2)==1);
    for(int i=3;i<len;i++)assert(!guide_bars(&surface,i));
    assert(guide_rubble(marks[1].pos) && guide_rubble((NavPoint){4864,3500}));
    assert(!guide_rubble(marks[2].pos) && !guide_rubble((NavPoint){4863,3500}));
    assert(!guide_rubble((NavPoint){-1,3500}) && guide_marks(&straight,(NavPoint){4400,3500},marks)==len);
    // At full density the first dot is on the patch, the next warns.
    // With only one slot, preserve the intervening hazard as a ring.
    straight.prior=(NavPoint){4400,3500};
    Route before=straight;
    for(int free_slots=0;free_slots<=64;free_slots++){
        int dots=sketch_line(&straight,64,64-free_slots,&surface);
        assert(dots==SDL_min(free_slots,len-1));
        int rings=0,discs=0;
        for(int i=1;i<=dots;i++){
            int kind=guide_bars(&surface,i);
            rings+=kind==1;discs+=kind==2;
        }
        assert(rings==(dots>0) && discs==(dots>=4));
    }
    street[patch].fire=env_tick;
    assert(!guide_marks(&straight,(NavPoint){4400,3500},marks));
    assert(!sketch_line(&straight,64,1,&surface) && !surface.quota);
    street[patch].fire=street[patch].rubble=0;
    assert(sketch_line(&straight,64,1,&surface)==len-1);
    for(int i=1;i<surface.quota;i++)assert(!guide_bars(&surface,i));
    assert(!memcmp(&straight,&before,sizeof straight));
    puts("PASS sketch road 65 capacities, ring, disc, fire, clearance and unchanged path");
    assert(guide_marks(&straight,(NavPoint){4400,3500},marks)==len && !guide_rubble(marks[1].pos));
    puts("PASS rubble guide live surface, adjacent cell, fire priority, clearance and unchanged spacing");
    assert(guide_marks(&straight,(NavPoint){4500,3500},marks)<len && marks[1].pos.x==4918);
    assert(guide_key(&key) && !guide_enabled && !guided_order(a));
    puts("PASS route guide toggle, native zoom, inactive modes, player order, spacing, fire and cancellation");
}
// Follow the selected route on a copied walker with the scene held fixed.
static void walk_choice(struct Thing *agent,Route path){
    struct Thing walker=*agent;
    path.last_dust=env_tick;
    int steps=0,crossed=0;
    while(path.next && steps<100){
        NavPoint start=nav_pos(&walker);
        int dx=24*256,dz=0,via;
        assert(route_step(&walker,&path,&dx,&dz,0));
        walker.X+=dx;walker.Z+=dz;
        assert(nav_edge(&walker,start,nav_pos(&walker),&via)>=0);
        if(via)crossed=via;
        steps++;
    }
    assert(!path.next && crossed==path.portal && nav_dist(nav_pos(&walker),ordered_point(agent))<10);
    printf("PASS chosen route steps=%d portal=%d remaining=%.1f\n",steps,crossed,nav_dist(nav_pos(&walker),ordered_point(agent)));
}
static void print_choice(const char *label,const Route *r){
    printf("alternative %s start=%.0f,%.0f",label,r->prior.x,r->prior.z);
    for(int i=r->next-1;i>=0;i--)printf(" via=%.0f,%.0f",r->path[i].x,r->path[i].z);
    putchar('\n');
}
// Independent reference for a single rough tile [4096,4352) squared.
// Clip the parametric line to its two slabs, including axial boundary runs.
static double test_rough_span(NavPoint a,NavPoint b){
    double lo=0,hi=1;
    double start[]={a.x,a.z},end[]={b.x,b.z};
    for(int i=0;i<2;i++){
        double d=end[i]-start[i];
        if(!d){
            if(start[i]<4096 || start[i]>=4352)return 0;
            continue;
        }
        double u=(4096-start[i])/d,v=(4352-start[i])/d;
        lo=fmax(lo,fmin(u,v));
        hi=fmin(hi,fmax(u,v));
    }
    return fmax(0,hi-lo);
}
static void test_route_time(void){
    int tile=city_index(4224,4224);
    Street saved=street[tile];
    street[tile].rubble=1;
    const float axis[]={3808,4095.75f,4096,4097,4224,4351.75f,4352,4656};
    for(unsigned i=0;i<4096;i++){
        NavPoint a={axis[i&7],axis[(i>>3)&7]};
        NavPoint b={axis[(i>>6)&7],axis[(i>>9)&7]};
        Route r={.next=1,.count=1,.path={b}};
        RouteMeasure m=route_measure(a,&r);
        assert(fabs(m.effort-m.distance*(1+test_rough_span(a,b)/3))<1e-6);
        assert(fabs(m.rubble-m.distance*test_rough_span(a,b))<1e-6);
    }
    // A previous waypoint is already behind us. A bend splits the rough
    // part into two halves. Only the two remaining legs should count.
    Route bend={.next=2,.count=3,.path={{4224,4480},{4224,4224},{3000,3000}}};
    RouteMeasure rough=route_measure((NavPoint){3968,4224},&bend);
    assert(rough.distance==512 && fabs(rough.effort-(512+256./3))<1e-6);
    street[tile].rubble=0;
    RouteMeasure clear=route_measure((NavPoint){3968,4224},&bend);
    assert(rough.rubble==256 && !clear.rubble);
    assert(route_time_pct(rough,clear)==-14 && route_time_pct(clear,rough)==17);
    assert(!route_time_pct(clear,clear) && !route_time_pct((RouteMeasure){0},clear));
    assert(route_time_pct((RouteMeasure){.effort=1},clear)==1000);
    street[tile]=saved;
    puts("PASS route time 4096 clipped legs, partial bend, zero, sign, rounding and overflow");
    puts("PASS surface units 4096 clipped legs, 256 of 512 on a bend, zero after clearing");
    const RouteReport candidates[]={
        {.state=ROUTE_QUEUED,.rough_before=999},
        {.state=ROUTE_CLEANER,.rough_before=999},
        {.state=ROUTE_PREVIEW_FLANK,.rough_before=9,.rough_after=9,.time_pct=-9},
        {.state=ROUTE_PREVIEW_FLANK,.rough_after=8,.time_pct=-12},
        {.state=ROUTE_PREVIEW_GATE,.rough_before=999,.peers_after=1},
        {.state=ROUTE_PREVIEW_FLANK,.rough_before=256,.time_pct=7},
        {.state=ROUTE_PREVIEW_GATE,.rough_before=356,.rough_after=100,.time_pct=-4,.peers_before=1},
        {.state=ROUTE_PREVIEW_GATE,.rough_before=400,.rough_after=100,.time_pct=15}};
    for(int mask=0;mask<4096;mask++){
        RouteReport views[4];
        int rank=4,slot=0;
        for(int i=0;i<4;i++){
            int k=(mask>>(3*i))&7;
            views[i]=candidates[k];
            if(k>rank){rank=k;slot=i+1;}
        }
        assert(cleaner_sketch(views)==slot);
    }
    puts("PASS surface ranking 4096 squads, rubble saved then time then slot, no busier gate");
}
static void test_alternate_fire(struct Thing *a,Route *r){
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F7,.mod=KMOD_RCTRL|KMOD_LSHIFT}};
    int direct=players[0].DirectControl[0],cursor=nav_cursor;
    players[0].DirectControl[0]=a->ThingOffset;
    Route original=*r;
    RouteAvoid first,second;
    assert(route_exclusion(a,r,&first) && first.side && !first.portal);
    assert(!guide_enabled && !guide_key(&key));
    guide_enabled=GUIDE_SINGLE;
    key.repeat=1;assert(guide_key(&key) && !r->alternative);key.repeat=0;
    key.type=SDL_KEYUP;assert(!guide_key(&key));key.type=SDL_KEYDOWN;
    key.keysym.mod|=KMOD_ALT;assert(!guide_key(&key));key.keysym.mod=KMOD_LCTRL|KMOD_RSHIFT|KMOD_NUM;
    a->Flag2|=TgF2_KnockedOut;assert(!guide_key(&key));a->Flag2&=~TgF2_KnockedOut;
    in_network_game=1;assert(!guide_key(&key));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&key));pktrec_mode=PktR_NONE;
    r->target=4;assert(!guide_key(&key));r->target=0;
    RouteReport note;
    assert(!guide_report(0,&note));
    assert(guide_key(&key) && guide_key(&key) && r->alternative && guide_enabled==GUIDE_SINGLE);
    assert(guide_report(0,&note) && note.state==ROUTE_QUEUED);
    navigation_step(); // Already simulated this tick. No search in the key handler.
    assert(r->alternative && r->until==original.until && nav_cursor==cursor);
    players[0].DirectControl[0]=0;
    // A collapse after the request leaves 256 units rough on the old side.
    int rough_tile=city_index(4224,4416);
    Street previous=street[rough_tile];
    street[rough_tile].rubble=1;
    env_tick++;navigation_step();
    street[rough_tile]=previous; // The report freezes the decision.
    assert(!r->alternative && route_valid(a,r) && !nav_dist(r->goal,original.goal));
    assert(route_exclusion(a,r,&second) && second.side==-first.side);
    assert(!guide_report(0,&note)); // No direct control in single view.
    guide_enabled=GUIDE_SQUAD;
    assert(guide_report(0,&note) && note.state==ROUTE_FLANK && note.before==1168 && note.after==1168);
    assert(note.tick==env_tick && note.time_pct==-7);
    Route frozen=*r;
    r->until++;assert(!guide_report(0,&note));r->until--;
    r->goal.x+=2;assert(!guide_report(0,&note));r->goal.x-=2;
    int slot=city_index(r->path[r->next-2].x,r->path[r->next-2].z);
    unsigned fire=street[slot].fire;
    street[slot].fire=env_tick;assert(!guide_report(0,&note));street[slot].fire=fire;
    unsigned now=env_tick;
    env_tick+=REPORT_TURNS-1;assert(guide_report(0,&note));
    env_tick++;assert(!guide_report(0,&note));env_tick=now;
    assert(!memcmp(&frozen,r,sizeof frozen));
    guide_enabled=GUIDE_SINGLE;
    print_choice("fire-original",&original);
    print_choice("fire-chosen",r);
    walk_choice(a,*r);
    GuideMark marks[GUIDE_LIMIT];
    assert(guide_marks(r,nav_pos(a),marks)>1 && !nav_dist(marks[0].pos,ordered_point(a)));
    players[0].DirectControl[0]=a->ThingOffset;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(route_exclusion(a,r,&second) && second.side==first.side);
    SDL_KeyboardEvent speed={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_0,.mod=KMOD_LCTRL|KMOD_RSHIFT}};
    guide_enabled=0;assert(!guide_key(&speed));guide_enabled=GUIDE_SINGLE;
    in_network_game=1;assert(!guide_key(&speed));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&speed));pktrec_mode=PktR_NONE;
    speed.keysym.mod|=KMOD_ALT;assert(!guide_key(&speed));speed.keysym.mod&=~KMOD_ALT;
    assert(!r->alternative);
    Route equal=*r;
    SDL_KeyboardEvent preview=speed;
    preview.keysym.sym=SDLK_9;
    guide_enabled=0;assert(!guide_key(&preview));guide_enabled=GUIDE_SINGLE;
    in_network_game=1;assert(!guide_key(&preview));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&preview));pktrec_mode=PktR_NONE;
    preview.keysym.mod=KMOD_SHIFT;assert(!guide_key(&preview));
    preview.keysym.mod=KMOD_CTRL|KMOD_SHIFT|KMOD_ALT;assert(!guide_key(&preview));
    preview.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
    assert(guide_key(&preview) && r->alternative==REQUEST_PREVIEW);
    assert(guide_report(0,&note) && note.state==ROUTE_QUEUED);
    street[rough_tile].rubble=1;env_tick++;navigation_step();
    assert(guide_report(0,&note) && note.state==ROUTE_PREVIEW_FLANK && note.time_pct==-7 && !note.revised &&
           note.before==1168 && note.after==1168);
    assert(note.rough_before==256 && !note.rough_after);
    street[rough_tile]=previous;
    assert(guide_report(0,&note) && note.time_pct==0 && note.revised && note.tick==env_tick);
    assert(!memcmp(&equal,r,sizeof equal));
    {
        // A new fire may change the result of a pending gate search.
        // Never follow a different flank on a traffic-only request.
        RouteReceipt gate_guard=guide_reports[0];
        resolve_alternative(a,r,REQUEST_QUIETER);
        assert(guide_report(0,&note) && note.state==ROUTE_UNCHANGED &&
               !note.time_pct && note.before==note.after && !memcmp(r,&equal,sizeof equal));
        guide_reports[0]=gate_guard;
        puts("PASS quieter gate ignores flanks even when a fresh search can find another side");
        const Route *ghost=guide_sketch();
        assert(ghost && ghost!=r && ghost->count==frozen.count && !nav_dist(ghost->prior,nav_pos(a)));
        assert(!memcmp(ghost->path,frozen.path,ghost->count*sizeof *ghost->path));
        assert(guide_marks(ghost,ghost->prior,marks)>1 && !nav_dist(marks[0].pos,ordered_point(a)));
        RouteReceipt copy=guide_reports[0];
        unsigned t=env_tick;
        env_tick+=REPORT_TURNS-1;assert(guide_sketch()==ghost);
        env_tick++;assert(!guide_sketch());env_tick=t;
        int other=city_index(4224,4032);
        Street old=street[other];
        street[other].rubble=env_tick;
        GuideLine detour;
        assert(sketch_line(ghost,64,1,&detour)>2);
        int disc=0,ring=0;
        for(int i=1;i<detour.quota;i++){
            int state=guide_bars(&detour,i);
            disc+=state==2;ring+=state==1;
        }
        assert(disc && ring && guide_report(0,&note) && note.time_pct==7 && note.revised);
        assert(!note.rough_before && note.rough_after==256);
        int cursor_before=nav_cursor;
        // Progress changes the live order, never the origin of the comparison.
        int old_x=a->X,old_z=a->Z;
        a->X=(int)(r->path[r->next-1].x*256);
        a->Z=(int)(r->path[r->next-1].z*256);
        assert(r->next>1);r->next--;
        assert(guide_report(0,&note) && note.time_pct==7 && note.before==1168 && note.after==1168);
        r->next++;a->X=old_x;a->Z=old_z;
        // Both approaches now cross the same amount of debris.
        street[rough_tile].rubble=1;
        assert(guide_report(0,&note) && note.time_pct==0 && note.revised);
        assert(note.rough_before==256 && note.rough_after==256);
        street[other]=old;
        assert(guide_report(0,&note) && note.time_pct==-7 && !note.revised && note.tick==t);
        {
            SDL_KeyboardEvent probe=preview;
            probe.keysym.sym=SDLK_r;
            guide_enabled=0;assert(!guide_key(&probe));guide_enabled=GUIDE_SINGLE;
            in_network_game=1;assert(!guide_key(&probe));in_network_game=0;
            pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&probe));pktrec_mode=PktR_NONE;
            probe.keysym.mod|=KMOD_ALT;assert(!guide_key(&probe));
            probe.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            probe.type=SDL_KEYUP;assert(!guide_key(&probe));probe.type=SDL_KEYDOWN;
            assert(!guide_surface && guide_key(&probe) && guide_surface);
            probe.repeat=1;probe.keysym.mod=0;
            assert(guide_key(&probe) && guide_surface);
            probe.repeat=0;probe.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            assert(guide_key(&probe) && !guide_surface);
            probe.keysym.sym=SDLK_m;
            assert(!guide_key(&probe));
            guide_enabled=GUIDE_SQUAD;
            assert(guide_key(&probe) && guide_focus==1 && guide_surface && guide_sketch()==ghost);
            street[rough_tile].rubble=0;
            assert(guide_key(&probe) && !guide_focus && guide_surface);
            street[rough_tile].rubble=1;
            probe.keysym.sym=SDLK_PLUS;
            assert(guide_key(&probe) && !r->alternative);
            guide_focus=1;env_tick+=REPORT_TURNS;
            assert(guide_key(&probe) && !guide_focus && !r->alternative);
            env_tick=t;
            assert(!memcmp(&copy,guide_reports,sizeof copy) && !memcmp(r,&equal,sizeof equal));
            puts("PASS surface controls single and squad, repeat, disabled, network, playback, expiry and empty focus");
            unsigned saved_turn=nav_turn;
            const SDL_Keycode plus[]={SDLK_PLUS,SDLK_EQUALS,SDLK_KP_PLUS};
            for(int mode=GUIDE_SINGLE;mode<=GUIDE_SQUAD;mode++)
                for(int pad=0;pad<3;pad++)for(int changed=0;changed<3;changed++){
                    guide_enabled=mode;guide_focus=mode==GUIDE_SQUAD;
                    probe.keysym.sym=plus[pad];
                    assert(guide_key(&probe) && !guide_focus && r->alternative==REQUEST_CLEANER);
                    assert(guide_request(0,0,REQUEST_FASTER) && r->alternative==REQUEST_CLEANER);
                    assert(guide_report(0,&note) && note.state==ROUTE_QUEUED && note.request==REQUEST_CLEANER);
                    assert(nav_cursor==cursor_before && nav_turn==saved_turn);
                    street[rough_tile].rubble=!changed;street[other].rubble=changed==2;
                    env_tick++;navigation_step();
                    assert(guide_report(0,&note) && note.request==REQUEST_CLEANER);
                    assert(note.state==(changed?ROUTE_NOT_CLEANER:ROUTE_CLEANER));
                    assert(note.rough_before==(changed?0:256) && note.rough_after==(changed==2?256:0));
                    if(changed)assert(!memcmp(r,&equal,sizeof equal));
                    else assert(note.time_pct==-7 && !memcmp(r->path,frozen.path,r->count*sizeof *r->path));
                    *r=equal;guide_reports[0]=copy;env_tick=t;nav_turn=saved_turn;nav_cursor=cursor_before;
                    street[rough_tile].rubble=1;street[other]=old;
                }
            probe.keysym.sym=SDLK_F7;probe.keysym.mod=KMOD_CTRL;
            assert(guide_key(&probe) && !guide_enabled && !guide_surface);
            probe.keysym.mod=KMOD_SHIFT;
            assert(guide_key(&probe) && guide_enabled==GUIDE_SINGLE);
            puts("PASS cleaner flank 18 confirmations, main plus, equals and keypad, equal or worse keep the order");
        }
        SDL_KeyboardEvent pick=preview;
        pick.keysym.sym=SDLK_6;
        assert(!guide_key(&pick)); // Squad only.
        guide_enabled=GUIDE_SQUAD;
        in_network_game=1;assert(!guide_key(&pick));in_network_game=0;
        pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&pick));pktrec_mode=PktR_NONE;
        pick.keysym.mod|=KMOD_ALT;assert(!guide_key(&pick));pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
        assert(guide_key(&pick) && guide_focus==1 && guide_sketch()==ghost);
        env_tick+=REPORT_TURNS;
        assert(guide_key(&pick) && !guide_focus);
        env_tick=t;
        street[other].fire=env_tick;
        assert(guide_key(&pick) && !guide_focus);
        street[other]=old;
        assert(guide_key(&pick) && guide_focus==1);
        street[rough_tile]=previous;
        pick.repeat=1;pick.keysym.mod=0;
        assert(guide_key(&pick) && guide_focus==1);
        pick.repeat=0;assert(!guide_key(&pick));
        pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
        assert(guide_key(&pick) && !guide_focus);
        guide_enabled=GUIDE_SINGLE;
        puts("PASS savings focus live -7% to tie, timeout, fire, repeat, modifiers and inactive modes");
        street[other].rubble=env_tick;
        assert(nav_cursor==cursor_before && nav_turn==t);
        puts("PASS live preview flank 1168 to 1168, -7%, tie, +7%, both rough, restored, progress and unchanged planner");
        assert(!memcmp(&copy,guide_reports,sizeof copy) && !memcmp(&equal,r,sizeof equal));
        street[other].fire=env_tick;
        assert(!fire_ahead(nav_pos(a),r) && !guide_sketch() && !guide_report(0,&note));
        street[other]=old;
        assert(guide_sketch()==ghost && !memcmp(&copy,guide_reports,sizeof copy));
        assert(!memcmp(&equal,r,sizeof equal));
        int trials=0;
        for(int capacity=0;capacity<=80;capacity++)for(int used=0;used<=SDL_min(capacity,64);used++)
            for(int n=0;n<=64;n++){
                int dots=sketch_quota(capacity,used,n);
                assert(dots>=0 && dots<=63 && used+dots<=capacity);
                assert(dots==(n<2?0:SDL_min(n-1,capacity-used)));
                int last=0;
                GuideLine row={.count=n,.quota=dots+1};
                for(int i=0;i<dots;i++){
                    int j=guide_index(&row,i+1);
                    assert(j>last && j<n);last=j;
                }
                assert(!dots || last==n-1);
                trials++;
            }
        // Fill every active slot, then vary spare capacity up to the
        // full effects pool. There must never be a third upload.
        for(int capacity=64;capacity<=896;capacity++)for(int n=0;n<=64;n++){
            int dots=sketch_quota(capacity,64,n);
            int want=SDL_max(0,n-1);
            if(want+64>capacity)want=capacity-64;
            assert(dots==want && dots<=63 && 64+dots<=capacity);
        }
        puts("PASS dense preview 54145 budgets, 64 active markers retained, up to 63 extra dots");
        printf("PASS sketch %d budgets, snapshot, unchanged flank, spreading fire and timeout\n",trials);
    }
    preview.repeat=1;assert(guide_key(&preview) && !r->alternative);
    preview.keysym.mod=0;assert(guide_key(&preview));preview.repeat=0;assert(!guide_key(&preview));
    preview.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
    // The rubble is gone. A new search should find no time saving.
    assert(guide_key(&preview) && guide_key(&speed) && guide_key(&preview));
    assert(r->alternative==REQUEST_FASTER && !guide_sketch());
    puts("PASS preview fire -7%, unchanged order, repeat, inactive modes, speed priority and fresh comparison");
    assert(guide_key(&speed) && r->alternative==REQUEST_FASTER);
    env_tick++;navigation_step();
    assert(guide_report(0,&note) && note.state==ROUTE_DECLINED && !note.time_pct);
    assert(!memcmp(&equal,r,sizeof equal));
    speed.repeat=1;assert(guide_key(&speed) && !r->alternative);
    speed.keysym.mod=0;assert(guide_key(&speed));speed.repeat=0;assert(!guide_key(&speed));
    speed.keysym.mod=KMOD_LCTRL|KMOD_RSHIFT;
    assert(guide_key(&speed) && r->alternative==REQUEST_FASTER);
    street[rough_tile].rubble=1;env_tick++;navigation_step();street[rough_tile]=previous;
    assert(guide_report(0,&note) && note.state==ROUTE_FLANK && note.time_pct==-7);
    assert(route_exclusion(a,r,&second) && second.side==-first.side);
    assert(guide_key(&key) && guide_key(&speed) && guide_key(&preview) && r->alternative==REQUEST_OTHER);
    env_tick++;navigation_step();
    assert(guide_report(0,&note) && note.state==ROUTE_FLANK && !note.time_pct);
    assert(route_exclusion(a,r,&second) && second.side==first.side);
    puts("PASS speed order single, fire -7%, tie declined, exact state, manual priority, key repeat and inactive modes");
    assert(guide_key(&key));
    a->Flag2|=TgF2_KnockedOut;env_tick++;navigation_step();
    assert(!r->alternative);a->Flag2&=~TgF2_KnockedOut;
    assert(guide_key(&key));
    a->U.UPerson.GotoZ+=128;env_tick++;navigation_step();
    assert(!r->alternative && !route_valid(a,&original));a->U.UPerson.GotoZ-=128;
    *r=original;guide_enabled=0;players[0].DirectControl[0]=direct;
    puts("PASS manual fire flank swap, preserved goal, repeated request, direct control, stale order and knockout");
}
static void test_fire_orders(struct Thing *a){
    struct Thing saved=*a;
    unsigned tick=env_tick;
    int live=env_live,x=4224,z=4224,k=city_index(x,z);
    Street prior=street[k];
    Route *r=routes+a->ThingOffset;
    assert(!gap_count);
    a->State=PerSt_GOTO_POINT;
    a->X=(x-512)*256;a->Z=z*256;
    a->U.UPerson.GotoX=x+512;a->U.UPerson.GotoZ=z;
    env_live=0;navigation_step();
    assert(!r->count && !r->retry);
    street[k].fire=env_tick;env_live=1;
    a->U.UPerson.GotoZ=z+1024;
    env_tick++;navigation_step();
    assert(!ordered_fire(a) && !r->retry);
    a->U.UPerson.GotoZ=z;a->U.UPerson.GotoX=x;
    env_tick++;navigation_step();
    assert(!ordered_fire(a) && !r->retry); // Explicit destination in the fire.
    a->U.UPerson.GotoX=x+3072;
    env_tick++;navigation_step();
    assert(!ordered_fire(a) && !r->retry);
    a->U.UPerson.GotoX=x+512;
    a->Flag2|=TgF2_KnockedOut;
    env_tick++;navigation_step();assert(!r->retry);
    a->Flag2&=~TgF2_KnockedOut;
    env_tick++;navigation_step();
    assert(route_valid(a,r) && !r->portal && r->next>1);
    test_route_time();
    test_rubble_stride(a);
    test_route_guide(a,r);
    test_guide_approach();
    test_squad_guide(a,r);
    test_alternate_fire(a,r);
    printf("fire detour start=%d,%d fire=%d,%d",a->X>>8,a->Z>>8,x,z);
    for(int i=r->next-1;i>=0;i--)printf(" via=%.0f,%.0f",r->path[i].x,r->path[i].z);
    putchar('\n');
    a->U.UPerson.GotoZ++;
    assert(!route_valid(a,r));
    a->U.UPerson.GotoZ--;
    // The fire reaches the side street while the first leg is still safe.
    // The agent must turn before walking all the way to the old corner.
    NavPoint turn=r->path[r->next-2];
    int spread=city_index(turn.x,turn.z);
    assert(abs(spread-k)==128 && !street[spread].fire);
    unsigned first_retry=r->retry;
    street[k+5].fire=++env_tick;env_live++;
    navigation_step();
    assert(r->retry==first_retry);
    street[k+5].fire=0;env_live--;
    street[spread].fire=++env_tick;env_live++;
    assert(nav_cells_clear(nav_pos(a),r->path[r->next-1]));
    navigation_step();
    assert(route_valid(a,r) && r->retry>first_retry && env_tick<first_retry);
    assert(r->next>1 && (r->path[r->next-2].z-z)*(turn.z-z)<0);
    GuideMark revised[GUIDE_LIMIT];
    assert(guide_marks(r,nav_pos(a),revised)>2 && !nav_dist(revised[0].pos,ordered_point(a)));
    printf("fire reroute start=%d,%d spread=%d,%d",a->X>>8,a->Z>>8,
           256*(spread%128)+128,256*(spread/128)+128);
    for(int i=r->next-1;i>=0;i--)printf(" via=%.0f,%.0f",r->path[i].x,r->path[i].z);
    putchar('\n');
    for(int i=0;i<80 && r->next;i++){
        NavPoint before=nav_pos(a);
        env_tick++;navigation_step();
        int dx=24*256,dz=0;
        assert(navigate_stride(a,&dx,&dz,0));
        a->X+=dx;a->Z+=dz;
        assert(nav_cells_clear(before,nav_pos(a)) && !street_burning(city_index(a->X>>8,a->Z>>8)));
    }
    assert(!r->count && nav_dist(nav_pos(a),ordered_point(a))<10 && street_burning(k));
    street[spread].fire=0;env_live--;
    // A failed search for a breach must not delay a new fire detour.
    a->X=(x-512)*256;a->Z=z*256;
    street[k].fire=0;env_live=0;
    *r=(Route){.uid=a->U.UPerson.UniqueID,.goal=ordered_point(a),.failed_at=env_tick,.retry=env_tick+18};
    env_tick++;street[k].fire=env_tick;env_live=1;
    navigation_step();
    assert(route_valid(a,r) && !r->portal);
    // Three simultaneous street orders share the normal two-search budget.
    struct Thing keep[2]={pool[3],pool[4]};
    struct Thing *team[2]={players[0].MyAgent[1],players[0].MyAgent[2]};
    for(int i=0;i<2;i++){
        pool[i+3]=*a;
        pool[i+3].ThingOffset=i+3;
        pool[i+3].U.UPerson.UniqueID+=i+1;
        players[0].MyAgent[i+1]=pool+i+3;
    }
    reset_navigation();env_tick++;navigation_step();
    assert(route_valid(a,r) && route_valid(pool+3,routes+3) && !routes[4].retry);
    env_tick++;navigation_step();
    assert(route_valid(pool+4,routes+4));
    {
        int direct=players[0].DirectControl[0];
        SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F7,.mod=KMOD_CTRL|KMOD_SHIFT}};
        guide_enabled=GUIDE_SQUAD;
        for(int pass=0;pass<2;pass++){
            players[0].DirectControl[0]=2;
            for(int id=2;id<=4;id++){
                if(pass)key.keysym.sym=SDLK_KP_1+id-2;
                else players[0].DirectControl[0]=id;
                assert(guide_key(&key));
            }
            env_tick++;navigation_step();
            assert(routes[2].alternative+routes[3].alternative+routes[4].alternative==1);
            int queued=0,changed=0;
            for(int i=0;i<3;i++){
                RouteReport note;
                assert(guide_report(i,&note));
                queued+=note.state==ROUTE_QUEUED;
                changed+=note.state==ROUTE_FLANK;
            }
            assert(queued==1 && changed==2);
            env_tick++;navigation_step();
            if(pass)assert(players[0].DirectControl[0]==2);
            for(int id=2;id<=4;id++){
                Route *choice=routes+id;
                assert(!choice->alternative && route_valid(pool+id,choice));
                assert((choice->path[choice->next-2].z==turn.z)==pass);
            }
        }
        key.keysym.sym=SDLK_KP_9;
        guide_enabled=GUIDE_SINGLE;
        assert(guide_key(&key) && routes[2].alternative==REQUEST_PREVIEW &&
               !routes[3].alternative && !routes[4].alternative);
        guide_enabled=GUIDE_SQUAD;
        assert(guide_key(&key));
        for(int id=2;id<=4;id++)assert(routes[id].alternative==REQUEST_PREVIEW);
        env_tick++;navigation_step();
        int delayed=0;
        for(int id=2;id<=4;id++)delayed+=routes[id].alternative==REQUEST_PREVIEW;
        assert(delayed==1);
        // Interrupt the real two-search turn. Finished previews must
        // remain selectable with their exact original expiry and geometry.
        {
            RouteReceipt reports[4];
            Route orders[3];
            memcpy(reports,guide_reports,sizeof reports);
            memcpy(orders,routes+2,sizeof orders);
            unsigned last=nav_turn,tick=env_tick;
            int pos=nav_cursor,waiting=-1;
            for(int i=0;i<3;i++)if(orders[i].alternative)waiting=i;
            assert(waiting>=0);
            SDL_KeyboardEvent cancel=key;
            cancel.keysym.sym=SDLK_BACKSPACE;
            next_sketch();
            int focus=guide_focus;
            assert(focus && focus!=waiting+1);
            assert(guide_key(&cancel) && guide_focus==focus);
            RouteReport receipt;
            for(int i=0;i<3;i++){
                Route unchanged=orders[i];
                unchanged.alternative=0;
                assert(!memcmp(routes+2+i,&unchanged,sizeof unchanged));
                if(i==waiting)assert(guide_report(i,&receipt) && receipt.state==ROUTE_CANCELLED);
                else assert(!memcmp(guide_reports+i,reports+i,sizeof *reports));
            }
            assert(nav_turn==last && nav_cursor==pos && players[0].DirectControl[0]==2);
            env_tick++;navigation_step();
            assert(guide_report(waiting,&receipt) && receipt.state==ROUTE_CANCELLED && receipt.tick==tick);
            assert(guide_key(&cancel) && guide_report(waiting,&receipt) && receipt.tick==tick);
            env_tick=tick+REPORT_TURNS;
            assert(!guide_report(waiting,&receipt));
            env_tick=tick;nav_turn=last;nav_cursor=pos;guide_focus=0;
            memcpy(routes+2,orders,sizeof orders);
            memcpy(guide_reports,reports,sizeof reports);
            puts("PASS cancel pending third request only, two completed previews and focus intact, expiry and no extra plan");
        }
        env_tick++;navigation_step();
        for(int id=2;id<=4;id++){
            RouteReport report;
            assert(guide_report(id-2,&report) && report.state==ROUTE_PREVIEW_FLANK && !report.time_pct);
            assert(routes[id].path[routes[id].next-2].z==turn.z);
        }
        assert(players[0].DirectControl[0]==2);
        puts("PASS preview squad keypad, three paths in two turns, selection and flanks unchanged");
        // Browse live reports without touching the planner or extending a
        // result. Cycle both keyboards and skip every subset of expired slots.
        {
            RouteReceipt reports[4];
            Route orders[3];
            memcpy(reports,guide_reports,sizeof reports);
            memcpy(orders,routes+2,sizeof orders);
            unsigned last=nav_turn;
            int pos=nav_cursor;
            assert(!guide_focus && !guide_sketch());
            SDL_KeyboardEvent cancel=key;
            cancel.keysym.sym=SDLK_BACKSPACE;
            guide_enabled=0;assert(!guide_key(&cancel));guide_enabled=GUIDE_SQUAD;
            in_network_game=1;assert(!guide_key(&cancel));in_network_game=0;
            pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&cancel));pktrec_mode=PktR_NONE;
            cancel.keysym.mod=KMOD_SHIFT;assert(!guide_key(&cancel));
            cancel.keysym.mod=KMOD_CTRL|KMOD_SHIFT|KMOD_ALT;assert(!guide_key(&cancel));
            cancel.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            for(int kind=REQUEST_OTHER;kind<=REQUEST_PREVIEW;kind++)for(int mask=0;mask<8;mask++){
                for(int i=0;i<3;i++)if(mask&(1<<i)){
                    RouteReport pending;
                    assert(guide_request(i,0,kind) && guide_report(i,&pending));
                    assert(pending.state==ROUTE_QUEUED && pending.request==kind);
                }
                guide_enabled=GUIDE_SINGLE;
                assert(guide_key(&cancel) && !routes[2].alternative);
                guide_enabled=GUIDE_SQUAD;
                for(int i=1;i<3;i++)assert(routes[2+i].alternative==((mask&(1<<i))?kind:0));
                if(mask&1)assert(guide_request(0,0,kind));
                cancel.repeat=1;cancel.keysym.mod=0;
                assert(guide_key(&cancel) && routes[2].alternative==((mask&1)?kind:0));
                cancel.repeat=0;assert(!guide_key(&cancel));
                cancel.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
                assert(guide_key(&cancel));
                for(int i=0;i<3;i++){
                    RouteReport outcome;
                    assert(guide_report(i,&outcome));
                    if(mask&(1<<i))assert(outcome.state==ROUTE_CANCELLED && outcome.tick==env_tick);
                    else assert(!memcmp(guide_reports+i,reports+i,sizeof *reports));
                }
                assert(!memcmp(orders,routes+2,sizeof orders));
                memcpy(guide_reports,reports,sizeof reports);
            }
            assert(nav_turn==last && nav_cursor==pos && players[0].DirectControl[0]==2);
            puts("PASS cancel pending 40 request sets, single then squad, repeated key, disabled, network and playback");
            for(int i=REQUEST_OTHER;i<=REQUEST_PREVIEW;i++)for(int j=REQUEST_OTHER;j<=REQUEST_PREVIEW;j++){
                RouteReport pending;
                assert(guide_request(0,0,i) && guide_request(0,0,j) && guide_report(0,&pending));
                assert(pending.state==ROUTE_QUEUED && pending.request==SDL_min(i,j));
                routes[2].alternative=0;
                assert(!memcmp(orders,routes+2,sizeof orders));
                memcpy(guide_reports,reports,sizeof reports);
            }
            puts("PASS queue 25 request pairs, visible winner matches priority, no route changes");
            for(int pad=0;pad<2;pad++)for(int mask=0;mask<8;mask++){
                memcpy(guide_reports,reports,sizeof reports);
                for(int a=0;a<3;a++)if(!(mask&(1<<a)))guide_reports[a].report.tick=env_tick-REPORT_TURNS;
                key.keysym.sym=pad?SDLK_KP_8:SDLK_8;
                for(int a=0;a<3;a++)if(mask&(1<<a)){
                    assert(guide_key(&key) && guide_focus==a+1 && guide_sketch()==&guide_reports[a].sketch);
                    key.repeat=1;assert(guide_key(&key) && guide_focus==a+1);
                    key.keysym.mod=0;assert(guide_key(&key) && guide_focus==a+1);
                    key.repeat=0;assert(!guide_key(&key));
                    key.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
                    assert(!memcmp(reports+a,guide_reports+a,sizeof *reports));
                }
                assert(guide_key(&key) && !guide_focus && !guide_sketch());
            }
            memcpy(guide_reports,reports,sizeof reports);
            assert(guide_key(&key) && guide_focus==1);
            pool[2].Flag2|=TgF2_KnockedOut;
            assert(!guide_sketch() && guide_key(&key) && guide_focus==2);
            pool[2].Flag2&=~TgF2_KnockedOut;
            assert(guide_key(&key) && guide_focus==3);
            key.keysym.sym=SDLK_F7;key.keysym.mod=KMOD_SHIFT;
            assert(guide_key(&key) && !guide_focus && guide_enabled==GUIDE_SINGLE);
            key.keysym.sym=SDLK_8;key.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            assert(!guide_key(&key) && !guide_focus);
            assert(!memcmp(orders,routes+2,sizeof orders) && !memcmp(reports,guide_reports,sizeof reports));
            assert(nav_turn==last && nav_cursor==pos && players[0].DirectControl[0]==2);
            puts("PASS squad focus 16 sets, skips, expiry, repeats, loss of control, no search or order change");
            // The focused speed check is squad-only and cannot fall back
            // to the controlled agent when the selected preview vanishes.
            key.keysym.sym=SDLK_7;
            assert(!guide_key(&key));
            guide_enabled=GUIDE_SQUAD;
            assert(guide_key(&key) && !memcmp(orders,routes+2,sizeof orders));
            for(int pad=0;pad<2;pad++)for(int slot=0;slot<3;slot++){
                key.keysym.sym=pad?SDLK_KP_8:SDLK_8;
                for(int j=0;j<=slot;j++)assert(guide_key(&key));
                assert(guide_focus==slot+1);
                key.keysym.sym=pad?SDLK_KP_7:SDLK_7;
                key.keysym.mod=KMOD_CTRL|KMOD_SHIFT|KMOD_ALT;
                assert(!guide_key(&key) && guide_focus==slot+1);
                key.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
                key.repeat=1;assert(guide_key(&key) && guide_focus==slot+1);
                key.repeat=0;assert(guide_key(&key) && !guide_focus);
                key.keysym.mod=0;key.repeat=1;assert(guide_key(&key));
                key.repeat=0;assert(!guide_key(&key));
                key.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
                for(int j=0;j<3;j++){
                    RouteReport outcome;
                    assert(guide_report(j,&outcome));
                    if(j==slot){
                        assert(outcome.state==ROUTE_QUEUED && routes[j+2].alternative==REQUEST_FASTER);
                        routes[j+2].alternative=0;
                        guide_reports[j]=reports[j];
                    }else assert(!memcmp(reports+j,guide_reports+j,sizeof *reports));
                }
                assert(!memcmp(orders,routes+2,sizeof orders));
            }
            key.keysym.sym=SDLK_8;
            assert(guide_key(&key) && guide_key(&key) && guide_focus==2);
            guide_reports[1].report.tick=env_tick-REPORT_TURNS;
            key.keysym.sym=SDLK_7;
            assert(guide_key(&key) && !guide_focus && !memcmp(orders,routes+2,sizeof orders));
            guide_reports[1]=reports[1];
            assert(nav_turn==last && nav_cursor==pos && players[0].DirectControl[0]==2);
            puts("PASS targeted speed 6 slot/key pairs, empty and stale focus, modifier release, queue and neighbours");
        }
        key.keysym.sym=SDLK_KP_0;
        guide_enabled=GUIDE_SINGLE;
        assert(guide_key(&key) && routes[2].alternative==REQUEST_FASTER &&
               !routes[3].alternative && !routes[4].alternative);
        guide_enabled=GUIDE_SQUAD;
        pool[4].Flag2|=TgF2_KnockedOut;
        assert(guide_key(&key) && routes[3].alternative==REQUEST_FASTER && !routes[4].alternative);
        pool[4].Flag2&=~TgF2_KnockedOut;
        key.keysym.sym=SDLK_2;
        assert(guide_key(&key) && routes[3].alternative==REQUEST_OTHER);
        key.keysym.sym=SDLK_KP_0;
        assert(guide_key(&key) && routes[3].alternative==REQUEST_OTHER &&
               routes[4].alternative==REQUEST_FASTER);
        env_tick++;navigation_step();
        int remaining=0;
        for(int id=2;id<=4;id++)remaining+=routes[id].alternative!=0;
        assert(remaining==1);
        env_tick++;navigation_step();
        for(int id=2;id<=4;id++){
            RouteReport report;
            assert(!routes[id].alternative && guide_report(id-2,&report));
            assert(report.state==(id==3?ROUTE_FLANK:ROUTE_DECLINED) && !report.time_pct);
        }
        assert(players[0].DirectControl[0]==2);
        key.keysym.sym=SDLK_2;assert(guide_key(&key));
        env_tick++;navigation_step();
        puts("PASS speed order squad, keypad, one manual override, two equal routes kept, knockout and search budget");
        guide_enabled=0;players[0].DirectControl[0]=direct;
        puts("PASS three squad route changes in two ticks, one request per agent and two searches per tick");
    }
    // Three active orders need the same side street replaced. Two can
    // switch now, and the third gets a turn before the cooldown expires.
    street[spread].fire=++env_tick;env_live++;
    for(int id=2;id<=4;id++)assert(fire_ahead(nav_pos(pool+id),routes+id)==spread);
    for(int left=1;left>=0;left--){
        navigation_step();
        int pending=0;
        for(int id=2;id<=4;id++){
            assert(route_valid(pool+id,routes+id));
            pending+=!!fire_ahead(nav_pos(pool+id),routes+id);
        }
        assert(pending==left);
        env_tick++;
    }
    street[spread].fire=0;env_live--;
    puts("PASS early reroute on a later leg, unchanged goal, updated guide and two searches per turn");
    for(int i=0;i<2;i++){pool[i+3]=keep[i];players[0].MyAgent[i+1]=team[i];}
    // Box the destination in with flames. Leave the order to the native
    // controller, and never retry the same failed search on every turn.
    int end=city_index(x+512,z);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j)street[end+j*128+i].fire=env_tick;
    env_live=9;
    assert(route_valid(a,r) && fire_ahead(nav_pos(a),r));
    env_tick++;navigation_step();
    assert(!r->count && r->failed_at==env_tick);
    unsigned retry=r->retry;
    env_tick++;navigation_step();
    assert(!r->count && r->retry==retry);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if(i||j)street[end+j*128+i].fire=0;
    env_live=1;env_tick=street[k].fire+burn_time();
    reset_navigation();navigation_step();
    assert(!ordered_fire(a) && !r->retry);
    street[k]=prior;env_tick=tick;env_live=live;*a=saved;
    reset_navigation();stepped[a->ThingOffset]=0;
    puts("PASS street detour without breaches, safe steps, ignition, native fallback, squad and retry budgets");
}
static void test_debris_flank(struct Thing *a,Route *r,int heavy){
    Route first=*r;
    RouteAvoid initial,other;
    assert(route_exclusion(a,r,&initial) && initial.side && !initial.portal);
    assert(initial.centre.x==4224 && initial.centre.z==4224 && initial.axis.x==1024);
    int direct=players[0].DirectControl[0],mode=guide_enabled;
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_KP_1,.mod=KMOD_LCTRL|KMOD_RSHIFT}};
    players[0].DirectControl[0]=0;
    guide_enabled=GUIDE_SQUAD;
    assert(guide_key(&key) && r->alternative);
    env_tick++;navigation_step();
    RouteReport note;
    assert(guide_report(0,&note) && note.state==ROUTE_FLANK);
    assert(!players[0].DirectControl[0] && !r->alternative && !nav_dist(first.goal,r->goal));
    assert(route_exclusion(a,r,&other) && other.side==-initial.side && !debris_ahead(a,r));
    assert(note.before==lrintf(route_measure(nav_pos(a),&first).distance) && note.after==lrintf(route_measure(nav_pos(a),r).distance));
    printf("debris choice heavy=%d old=%d new=%d distance=%d,%d\n",
           heavy,initial.side,other.side,note.before,note.after);
    print_choice(heavy?"object-switched":"slab-switched",r);
    walk_choice(a,*r);
    // The controlled agent can return using the single guide.
    players[0].DirectControl[0]=a->ThingOffset;
    guide_enabled=GUIDE_SINGLE;key.keysym.sym=SDLK_F7;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(route_exclusion(a,r,&other) && other.side==initial.side && !debris_ahead(a,r));
    assert(guide_report(0,&note) && note.state==ROUTE_FLANK);
    // Close only the opposite flank with a wall beyond both limits
    // of the local search. An unsuccessful command must preserve the
    // original route byte for byte, including its expiry and retry time.
    struct ColVect wall=test_edges[1];
    struct ColVectList link=links[1];
    test_edges[1]=(struct ColVect){.X1=4224,.X2=4224,.Z1=4224,.Z2=initial.side>0?800:8100};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    for(int z=3;z<=31;z++)test_map[16+128*z].ColHead=1;
    Route blocked=*r;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(guide_report(0,&note) && note.state==ROUTE_UNCHANGED);
    assert(!memcmp(&blocked,r,sizeof blocked));
    for(int z=3;z<=31;z++)test_map[16+128*z].ColHead=0;
    test_edges[1]=wall;links[1]=link;
    // No obstacle ahead after crossing its centre, or once it is removed.
    struct Thing past=*a;past.X=4400<<8;
    assert(!route_exclusion(&past,r,&other));
    Route keep=*r;
    int count=wrecks[0].count,solid=street_falls[0].solid;
    wrecks[0].count=0;street_falls[0].solid=0;
    assert(!alternate_path(a,r) && !memcmp(r,&keep,sizeof keep));
    wrecks[0].count=count;street_falls[0].solid=solid;
    if(!heavy){
        // The centre need not lie on the direct line. A grazing order
        // on either side of the slab can still switch flanks.
        for(int offset=-48;offset<=48;offset+=96){
            wrecks[0].chip[0].z=4224+offset;
            Route shifted={.prior=nav_pos(a)};
            RouteAvoid before,after;
            assert(ordered_debris(a,0) && plan_point_route(a,&shifted,1,0));
            assert(route_exclusion(a,&shifted,&before));
            assert(alternate_path(a,&shifted)==ROUTE_FLANK && !debris_ahead(a,&shifted));
            assert(route_exclusion(a,&shifted,&after) && before.side==-after.side);
        }
        wrecks[0].chip[0].z=4224;
        puts("PASS offset slab on both sides, blocked opposite flank preserves route and expiry");
        // A closer object wins even when the slab was registered first.
        StreetFall saved=street_falls[0];
        street_falls[0]=(StreetFall){.solid=1,.radius=20,.stop={4000,0,4224}};
        fallout.solid++;
        NavPoint centre;
        assert(nav_debris(a,nav_pos(a),r->goal,INT_MIN,0,&centre) && centre.x==4000);
        street_falls[0].stop.y=111;
        assert(nav_debris(a,nav_pos(a),r->goal,INT_MIN,0,&centre) && centre.x==4224);
        street_falls[0]=saved;fallout.solid--;
        int cell=city_index(4224,4224);
        Street old=street[cell];
        street[cell].fire=env_tick;env_live++;
        assert(route_exclusion(a,r,&other) && !other.axis.x && !other.axis.z);
        street[cell]=old;env_live--;
    }
    players[0].DirectControl[0]=direct;guide_enabled=mode;guide_reports[0]=(RouteReceipt){0};
    *r=first;
}
static void test_debris_orders(struct Thing *a){
    struct Thing saved=*a;
    int live=env_live;
    unsigned tick=env_tick;
    Route *r=routes+a->ThingOffset;
    assert(!gap_count && !city_stats.groups && !fallout.solid);
    reset_navigation();env_live=0;env_tick=105;
    a->State=PerSt_GOTO_POINT;
    a->X=3712<<8;a->Z=4224<<8;
    a->U.UPerson.GotoX=4736;a->U.UPerson.GotoZ=4224;
    NavPoint start=nav_pos(a),goal=ordered_point(a);
    Wreck *w=wrecks;
    *w=(Wreck){.born=env_tick,.count=1,.chip={{4224,4224,0,2}}};
    city_stats.groups=1;
    navigation_step();assert(!ordered_debris(a,0) && !r->retry);
    // A landing on another level or another street leaves the order native.
    env_tick+=2;w->chip[0].y=116;navigation_step();assert(!r->retry);
    w->chip[0].y=0;w->chip[0].z+=256;
    env_tick++;navigation_step();assert(!r->retry);
    w->chip[0].z-=256;
    a->U.UPerson.GotoX=7000;assert(!ordered_debris(a,0));
    a->U.UPerson.GotoX=4736;
    a->Flag2|=TgF2_KnockedOut;
    env_tick++;navigation_step();assert(!r->retry);
    a->Flag2&=~TgF2_KnockedOut;
    *r=(Route){.uid=a->U.UPerson.UniqueID,.goal=goal,.failed_at=env_tick,.retry=env_tick+18};
    env_tick++;navigation_step();assert(!r->next);
    // A new impact wakes the order before the previous cooldown ends.
    w->born=env_tick;w->chip[0].due=1;
    env_tick++;navigation_step();
    assert(ordered_debris(a,0) && route_valid(a,r) && !r->portal && r->next>=3);
    assert(!debris_ahead(a,r) && !nav_dist(goal,r->goal));
    test_debris_flank(a,r,0);
    print_choice("debris-initial",r);
    walk_choice(a,*r);
    Route first=*r;
    guide_enabled=GUIDE_SQUAD;
    assert(guided_order(a)==r && guide_request(0,0,REQUEST_OTHER));
    NavPoint later=r->path[r->next/2];
    StreetFall *s=street_falls;
    *s=(StreetFall){.stop={later.x,0,later.z},.rest=env_tick,.radius=30};
    assert(!debris_ahead(a,r));
    s->solid=1;fallout.solid=1;s->stop.y=111;
    assert(!debris_ahead(a,r));s->stop.y=0;
    int via;
    assert(nav_edge(a,start,r->path[r->next-1],&via)>=0);
    assert(debris_ahead(a,r) && !guided_order(a));
    RouteReport note;
    assert(!guide_report(0,&note));
    Route combat=first;combat.target=7;assert(!debris_ahead(a,&combat));
    env_tick++;navigation_step();
    assert(route_valid(a,r) && !r->alternative && !debris_ahead(a,r) && !nav_dist(r->goal,goal));
    assert(!guide_report(0,&note) && guided_order(a)==r && r->until>first.until);
    printf("debris barriers slab=4224,4224 second=%.0f,%.0f\n",later.x,later.z);
    print_choice("debris-revised",r);
    walk_choice(a,*r);
    // A solid object at the exact destination must not keep restarting A*.
    s->stop=(PanelPoint){goal.x,0,goal.z};s->rest=++env_tick;
    navigation_step();assert(!r->count && r->failed_at==env_tick);
    unsigned retry=r->retry;
    env_tick++;navigation_step();assert(!r->count && r->retry==retry);
    // A heavy street object alone needs no slab, fire or wall breach.
    env_tick=w->born+420;reset_navigation();
    s->stop=(PanelPoint){4224,0,4224};s->rest=env_tick;
    navigation_step();assert(route_valid(a,r) && !debris_ahead(a,r));
    test_debris_flank(a,r,1);
    puts("PASS manual debris flanks, both solid types, nearest centre, fire priority, expiry, passed obstacle and same goal");
    // Three ground orders encounter the same object. The third agent
    // must keep its place when the two searches for this turn run out.
    struct Thing keep[2]={pool[3],pool[4]};
    struct Thing *team[2]={players[0].MyAgent[1],players[0].MyAgent[2]};
    for(int i=0;i<2;i++){
        pool[i+3]=*a;pool[i+3].ThingOffset=i+3;
        pool[i+3].U.UPerson.UniqueID+=i+1;
        players[0].MyAgent[i+1]=pool+i+3;
    }
    reset_navigation();env_tick++;navigation_step();
    assert(route_valid(a,r) && route_valid(pool+3,routes+3) && !routes[4].retry);
    env_tick++;navigation_step();
    for(int i=2;i<=4;i++)assert(route_valid(pool+i,routes+i) && !debris_ahead(pool+i,routes+i));
    for(int i=0;i<2;i++){pool[i+3]=keep[i];players[0].MyAgent[i+1]=team[i];}
    puts("PASS three ground orders around a fallen object in two turns, no fire or breach");
    s->solid=0;fallout.solid=0;
    reset_navigation();env_tick++;navigation_step();
    assert(!r->count && !r->retry && !ordered_debris(a,0));
    *w=(Wreck){0};*s=(StreetFall){0};city_stats.groups=0;
    *a=saved;env_tick=tick;env_live=live;reset_navigation();
    puts("PASS solid debris orders, landing time, level, expiry, blocked goal, retry and early replan before next corner");
}
static void test_watch_controls(void){
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_f,.mod=KMOD_LCTRL|KMOD_RSHIFT}};
    int orders,previews,mode=guide_enabled;
    unsigned held=guide_digits;
    guide_enabled=0;
    assert(!fire_watch_mode);
    in_network_game=1;assert(!guide_key(&key));in_network_game=0;
    pktrec_mode=PktR_PLAYBACK;assert(!guide_key(&key));pktrec_mode=PktR_NONE;
    env_on=0;assert(!guide_key(&key));env_on=1;
    key.keysym.mod|=KMOD_ALT;assert(!guide_key(&key));
    key.keysym.mod=KMOD_CTRL;assert(!guide_key(&key));
    key.keysym.mod=KMOD_SHIFT;assert(!guide_key(&key));
    key.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
    key.type=SDL_KEYUP;assert(!guide_key(&key));key.type=SDL_KEYDOWN;
    assert(guide_key(&key) && fire_watch_status(&orders,&previews)==1 && !orders && !previews);
    key.repeat=1;key.keysym.mod=0;
    assert(guide_key(&key) && fire_watch_mode==1);
    key.repeat=0;key.keysym.mod=KMOD_RCTRL|KMOD_LSHIFT;
    assert(guide_key(&key) && fire_watch_mode==2 && !guide_enabled);
    assert(guide_key(&key) && !fire_watch_status(&orders,&previews));
    assert(guide_key(&key) && fire_watch_mode==1);
    guide_enabled=mode;
    // The test street crosses the short path but not the long one.
    // Present the same risk to the live orders and the opposite previews.
    RouteReceipt pair[2]={guide_reports[0],guide_reports[1]};
    unsigned t=env_tick;
    int k=city_index(3810,4026);
    watch_plan.tick=t;watch_plan.count=1;
    watch_plan.cells[k]=1;watch_plan.next[0]=(FireForecast){k,k-1,4,0};
    assert(fire_watch_status(&orders,&previews)==1 && orders==1 && previews==2);
    guide_enabled=GUIDE_SINGLE;
    assert(fire_watch_status(&orders,&previews)==1 && orders==1 && !previews);
    guide_enabled=mode;
    assert(guide_key(&key) && fire_watch_status(&orders,&previews)==2 && orders==1 && previews==2);
    guide_reports[1].report.tick-=REPORT_TURNS;
    assert(fire_watch_status(&orders,&previews)==2 && orders==1 && !previews);
    guide_reports[1]=pair[1];
    in_network_game=1;assert(!fire_watch_status(&orders,&previews) && !orders && !previews);in_network_game=0;
    assert(guide_key(&key) && !fire_watch_mode);
    watch_plan.tick=0;watch_forecast();
    assert(!watch_plan.cells[k] && !memcmp(pair,guide_reports,sizeof pair) && t==env_tick);
    guide_digits=held;
    puts("PASS watch controls 3 modes, no guide, repeats, disabled, network and playback");
    puts("PASS watch exposure order 01 vs preview 02, single and squad, expiry, no reservation or order change");
}
static void test_speed_split(struct Thing *lead,struct Thing *mate){
    Route *left=routes+lead->ThingOffset,*right=routes+mate->ThingOffset;
    Route short_path=*left,long_path=*right;
    int direct=players[0].DirectControl[0],cursor=nav_cursor,mode=guide_enabled;
    unsigned tick=env_tick,turn=nav_turn,held=guide_digits;
    RouteReceipt receipts[4];
    memcpy(receipts,guide_reports,sizeof receipts);
    guide_enabled=GUIDE_SQUAD;
    players[0].DirectControl[0]=lead->ThingOffset;
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_0,.mod=KMOD_CTRL|KMOD_SHIFT}};
    RouteReport note;
    key.keysym.sym=SDLK_9;
    assert(guide_key(&key));env_tick++;navigation_step();
    for(int i=0;i<2;i++){
        assert(guide_report(i,&note) && note.state==ROUTE_PREVIEW_GATE);
        assert(guide_reports[i].sketch.portal==(i?1:2));
        assert(note.peers_before==0 && note.peers_after==1 && note.time_pct==(i?-4:4));
        assert(note.before==(i?1507:1452) && note.after==(i?1452:1507));
    }
    assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&long_path,sizeof *right));
    assert(squad_bottleneck(lead)==2 && squad_bottleneck(mate)==1);
    key.keysym.sym=SDLK_8;
    assert(guide_key(&key) && guide_sketch()==&guide_reports[0].sketch);
    assert(guide_key(&key) && guide_sketch()==&guide_reports[1].sketch);
    assert(guide_key(&key) && !guide_sketch() && !guide_focus);
    assert(squad_bottleneck(lead)==2 && squad_bottleneck(mate)==1);
    key.keysym.sym=SDLK_9;
    puts("PASS squad focus gates 1, 2, off and reservations unchanged");
    test_watch_controls();
    assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&long_path,sizeof *right));
    // Cover every combination of equal savings, larger savings, ties,
    // pending requests, decisions and quicker but busier crossings.
    {
        const RouteReport options[]={
            {.state=ROUTE_QUEUED}, {.state=ROUTE_FLANK,.time_pct=-20},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-9,.peers_after=1},
            {.state=ROUTE_PREVIEW_FLANK}, {.state=ROUTE_PREVIEW_FLANK,.time_pct=4},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-4,.peers_before=1},
            {.state=ROUTE_PREVIEW_FLANK,.time_pct=-7},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-7,.peers_before=1,.peers_after=1}};
        for(int mask=0;mask<4096;mask++){
            RouteReport views[4];
            int large=0,small=0;
            for(int i=3;i>=0;i--){
                int k=(mask>>(3*i))&7;
                views[i]=options[k];
                if(k>=6)large=i+1;
                if(k==5)small=i+1;
            }
            assert(best_sketch(views)==(large?large:small));
        }
        puts("PASS savings focus 4096 squads, ties by slot, no queued, decided, slower or busier alternatives");
    }
    // Ascending preference by traffic reduction, then walking time.
    // The test chooses the highest-ranked entry with the lowest slot.
    {
        const RouteReport options[]={
            {.state=ROUTE_QUEUED,.peers_before=3},
            {.state=ROUTE_OPENING,.time_pct=-20,.peers_before=3},
            {.state=ROUTE_PREVIEW_FLANK,.time_pct=-7,.peers_before=3},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-9,.peers_after=1},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-4,.peers_before=1,.peers_after=1},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=4,.peers_before=1},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=-4,.peers_before=2,.peers_after=1},
            {.state=ROUTE_PREVIEW_GATE,.time_pct=7,.peers_before=2}};
        for(int mask=0;mask<4096;mask++){
            RouteReport views[4];
            int rank=4,slot=0;
            for(int i=0;i<4;i++){
                int k=(mask>>(3*i))&7;
                views[i]=options[k];
                if(k>rank){rank=k;slot=i+1;}
            }
            assert(quieter_sketch(views)==slot);
        }
        puts("PASS traffic focus 4096 squads, fewer walkers then time and slot, longer walks included");
    }
    // Search from the current street. A teammate can finish crossing
    // after the key press but before the request reaches the planner.
    {
        RouteReceipt pair[2]={guide_reports[0],guide_reports[1]};
        unsigned now=env_tick,planned=nav_turn;
        int position=nav_cursor;
        for(int clear=0;clear<=1;clear++){
            key.keysym.sym=SDLK_KP_6;
            assert(guide_key(&key) && !guide_focus); // -4% but a longer queue.
            if(clear){
                left->next=1;
                assert(guide_key(&key) && guide_focus==2 && guide_sketch()==&guide_reports[1].sketch);
                *left=short_path;
            }else{
                key.keysym.sym=SDLK_8;
                assert(guide_key(&key) && guide_key(&key) && guide_focus==2);
            }
            assert(!memcmp(pair,guide_reports,sizeof pair));
            key.keysym.sym=clear?SDLK_KP_7:SDLK_7;
            assert(guide_key(&key) && !guide_focus && right->alternative==REQUEST_FASTER);
            assert(!left->alternative && guide_report(1,&note) && note.state==ROUTE_QUEUED);
            assert(planned==nav_turn && position==nav_cursor);
            if(clear)left->next=1;
            env_tick++;navigation_step();
            assert(guide_report(1,&note) && note.time_pct==-4);
            assert(note.state==(clear?ROUTE_OPENING:ROUTE_BUSY) && right->portal==(clear?1:2));
            assert(!note.peers_before && note.peers_after==!clear);
            assert(!memcmp(pair,guide_reports,sizeof *pair));
            assert(players[0].DirectControl[0]==lead->ThingOffset);
            *left=short_path;*right=long_path;
            memcpy(guide_reports,pair,sizeof pair);
            env_tick=now;nav_turn=planned;nav_cursor=position;
        }
        key.keysym.sym=SDLK_9;
        puts("PASS savings focus gate 02 skipped at 0>1, selected at 0>0, same preview and explicit speed request");
        puts("PASS targeted speed gate 02 blocked 0>1 then accepted 0>0, -4%, first report and selection unchanged");
    }
    int debris=city_index(3810,4026);
    Street prior_road=street[debris];
    {
        RouteReceipt original=guide_reports[1];
        unsigned planned=nav_turn;
        int position=nav_cursor;
        // Agent 02 is comparing the long route with the short one.
        // A peer who has passed the opening no longer counts. Once the
        // observer has passed their own opening the comparison ends.
        left->next=1;
        assert(!guide_report(0,&note));
        assert(guide_report(1,&note) && note.revised && !note.peers_before &&
               !note.peers_after && note.time_pct==-4);
        *left=short_path;
        guide_enabled=GUIDE_SINGLE;
        players[0].DirectControl[0]=mate->ThingOffset;
        assert(guide_sketch() && guide_report(1,&note) && !note.revised);
        right->next=1;
        assert(!guide_report(1,&note) && !guide_sketch());
        *right=long_path;
        Gap saved_gap=gaps[0];
        gaps[0].half=0;
        assert(!guide_report(1,&note) && !guide_sketch());
        gaps[0]=saved_gap;
        lead->Flag2|=TgF2_KnockedOut;
        assert(guide_report(1,&note) && !note.peers_after && note.revised);
        lead->Flag2&=~TgF2_KnockedOut;
        lead->U.UPerson.EffectiveGroup++;
        assert(guide_report(1,&note) && !note.peers_after && note.revised);
        lead->U.UPerson.EffectiveGroup--;
        left->until=env_tick;
        assert(guide_report(1,&note) && !note.peers_after && note.revised);
        *left=short_path;
        lead->U.UPerson.GotoX++;
        assert(guide_report(1,&note) && !note.peers_after && note.revised);
        lead->U.UPerson.GotoX--;
        assert(guide_report(1,&note) && note.peers_after==1 && !note.revised);
        assert(nav_turn==planned && nav_cursor==position && !memcmp(&original,guide_reports+1,sizeof original));
        guide_enabled=GUIDE_SQUAD;
        players[0].DirectControl[0]=lead->ThingOffset;
        puts("PASS live gate release crossing, closure, incapacitation, group, expiry, new goal, restoration and selection");
    }
    street[debris].rubble=env_tick;
    for(int i=0;i<2;i++){
        assert(guide_report(i,&note) && note.state==ROUTE_PREVIEW_GATE && note.revised);
        assert(note.peers_before==0 && note.peers_after==1 && note.tick==env_tick);
        assert(i?note.time_pct>-4:note.time_pct<4);
        printf("PASS live preview gate %d original=%d current=%d peers=0>1\n",i+1,i?-4:4,note.time_pct);
    }
    {
        RouteReceipt pair[2];
        memcpy(pair,guide_reports,sizeof pair);
        SDL_KeyboardEvent pick=key;
        pick.keysym.sym=SDLK_m;
        assert(guide_key(&pick) && !guide_focus && !guide_surface);
        resolve_alternative(lead,left,REQUEST_CLEANER);
        assert(guide_report(0,&note) && note.state==ROUTE_BUSY && note.peers_after==1);
        assert(note.rough_before>0 && !note.rough_after && !memcmp(left,&short_path,sizeof *left));
        guide_reports[0]=pair[0];
        // A fire detour can cross the same two gates as a gate preview.
        // Still check live reservations when the reason was a flank.
        guide_reports[0].report.state=ROUTE_PREVIEW_FLANK;
        right->next=1;
        assert(guide_report(0,&note) && !note.peers_after && note.revised);
        assert(guide_key(&pick) && guide_focus==1 && guide_surface);
        *right=long_path;
        assert(guide_report(0,&note) && note.peers_after==1);
        assert(guide_key(&pick) && !guide_focus);
        guide_reports[0]=pair[0];
        right->next=1;
        assert(guide_key(&pick) && guide_focus==1);
        resolve_alternative(lead,left,REQUEST_CLEANER);
        assert(guide_report(0,&note) && note.state==ROUTE_CLEANER && left->portal==2);
        assert(note.rough_before>0 && !note.rough_after && note.time_pct==1 && !note.peers_after);
        assert(!memcmp(guide_reports+1,pair+1,sizeof *pair));
        *left=short_path;*right=long_path;
        memcpy(guide_reports,pair,sizeof pair);
        guide_surface=guide_focus=0;
        puts("PASS cleaner gate blocked 0>1, +1% accepted at 0>0, live flank release and return");
    }
    street[debris]=prior_road;
    for(int i=0;i<2;i++)assert(guide_report(i,&note) && !note.revised && note.time_pct==(i?-4:4));
    assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&long_path,sizeof *right));
    puts("PASS preview gates +4% and -4%, both 0>1, no reservation or movement change");
    // Switch another agent twice using the real remote shortcut.
    // Agent 02 keeps the same preview and its original deadline.
    RouteReceipt observer=guide_reports[1];
    key.keysym.sym=SDLK_1;
    for(int i=0;i<2;i++){
        assert(guide_key(&key));env_tick++;navigation_step();
        assert(left->portal==2-i && guide_report(1,&note) && note.state==ROUTE_PREVIEW_GATE);
        assert(note.peers_before==1-i && note.peers_after==i && note.revised==!i);
        assert(note.time_pct==-4 && note.tick==observer.report.tick);
        Route peer=*left;
        unsigned planned=nav_turn;
        int position=nav_cursor;
        SDL_KeyboardEvent pick=key;
        for(int pad=0;pad<2;pad++){
            pick.keysym.sym=pad?SDLK_KP_5:SDLK_5;
            guide_enabled=GUIDE_SINGLE;
            assert(!guide_key(&pick));
            guide_enabled=GUIDE_SQUAD;
            pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT|KMOD_ALT;
            assert(!guide_key(&pick));
            pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            assert(guide_key(&pick) && guide_focus==(i?0:2));
            if(!i)assert(guide_sketch()==&guide_reports[1].sketch);
            pick.repeat=1;pick.keysym.mod=0;
            assert(guide_key(&pick) && guide_focus==(i?0:2));
            pick.repeat=0;
            assert(!guide_key(&pick));
        }
        if(!i){
            pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            guide_reports[1].report.tick=env_tick-REPORT_TURNS;
            assert(guide_key(&pick) && !guide_focus);
            guide_reports[1]=observer;
            assert(guide_key(&pick) && guide_focus==2);
        }
        assert(nav_turn==planned && nav_cursor==position && !memcmp(&peer,left,sizeof peer));
        assert(!memcmp(&observer,guide_reports+1,sizeof observer) && !memcmp(right,&long_path,sizeof *right));
        assert(players[0].DirectControl[0]==lead->ThingOffset);
    }
    *left=short_path;
    puts("PASS traffic focus gate 02 selected at 1>0, cleared at 0>1, keypad, timeout and repeat, no orders");
    puts("PASS live gate remote agent 01 switches twice, agent 02 reads 0>1 to 1>0 to 0>1, same -4% and deadline");
    key.keysym.sym=SDLK_0;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(guide_report(0,&note) && note.state==ROUTE_DECLINED && note.time_pct==4);
    assert(guide_report(1,&note) && note.state==ROUTE_BUSY && note.time_pct==-4);
    assert(note.peers_before==0 && note.peers_after==1 && note.before==1507 && note.after==1452);
    left->next=1;
    assert(guide_report(1,&note) && note.state==ROUTE_BUSY && note.peers_after==1 && !note.revised);
    *left=short_path;
    assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&long_path,sizeof *right));
    key.keysym.sym=SDLK_2;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(guide_report(1,&note) && note.state==ROUTE_OPENING && right->portal==1);
    assert(players[0].DirectControl[0]==lead->ThingOffset);
    // Match the HUD fixture. Both walkers now share the shorter
    // opening. Splitting up takes longer, so only traffic can select it.
    {
        RouteReceipt pair[2]={guide_reports[0],guide_reports[1]};
        Route shared=*right;
        resolve_alternative(lead,left,REQUEST_PREVIEW);
        resolve_alternative(mate,right,REQUEST_PREVIEW);
        for(int i=0;i<2;i++){
            assert(guide_report(i,&note) && note.state==ROUTE_PREVIEW_GATE);
            assert(note.peers_before==1 && !note.peers_after && note.time_pct==4);
            assert(note.before==1452 && note.after==1507);
        }
        key.keysym.sym=SDLK_6;
        assert(guide_key(&key) && !guide_focus);
        key.keysym.sym=SDLK_5;
        assert(guide_key(&key) && guide_focus==1 && guide_sketch()==&guide_reports[0].sketch);
        assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&shared,sizeof *right));
        // Try both keys, with and without a peer clearing the original
        // opening between the command and its turn in the search queue.
        RouteReceipt initial[2]={guide_reports[0],guide_reports[1]};
        unsigned now=env_tick,planned=nav_turn;
        int position=nav_cursor;
        for(int pad=0;pad<2;pad++)for(int clear=0;clear<2;clear++){
            SDL_KeyboardEvent pick=key;
            pick.keysym.sym=pad?SDLK_KP_MINUS:SDLK_MINUS;
            guide_focus=0;
            assert(guide_key(&pick) && !left->alternative && !right->alternative);
            guide_focus=1;
            guide_enabled=GUIDE_SINGLE;
            assert(!guide_key(&pick) && !left->alternative);
            guide_enabled=GUIDE_SQUAD;
            pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT|KMOD_ALT;
            assert(!guide_key(&pick) && guide_focus==1);
            pick.keysym.mod=KMOD_CTRL|KMOD_SHIFT;
            guide_reports[0].report.tick=env_tick-REPORT_TURNS;
            assert(guide_key(&pick) && !guide_focus && !left->alternative);
            guide_reports[0]=initial[0];
            assert(guide_key(&key) && guide_focus==1);
            pick.repeat=1;
            assert(guide_key(&pick) && !left->alternative && guide_focus==1);
            pick.repeat=0;
            assert(guide_key(&pick) && !guide_focus && left->alternative==REQUEST_QUIETER);
            assert(guide_report(0,&note) && note.state==ROUTE_QUEUED);
            assert(guide_request(0,0,REQUEST_PREVIEW) && guide_request(0,0,REQUEST_FASTER));
            assert(left->alternative==REQUEST_QUIETER && !right->alternative);
            pick.repeat=1;pick.keysym.mod=0;
            assert(guide_key(&pick));
            pick.repeat=0;assert(!guide_key(&pick));
            assert(nav_turn==planned && nav_cursor==position);
            if(clear)right->next=1;
            env_tick++;navigation_step();
            assert(guide_report(0,&note) && note.state==(clear?ROUTE_BUSY:ROUTE_QUIETER));
            assert(note.peers_before==!clear && note.peers_after==0 && note.time_pct==4);
            assert(note.before==1452 && note.after==1507 && left->portal==(clear?1:2));
            if(clear)assert(!memcmp(left,&short_path,sizeof *left));
            else{
                assert(guide_report(1,&note) && note.state==ROUTE_PREVIEW_GATE && note.revised);
                assert(!note.peers_before && note.peers_after==1 && note.tick==now && note.time_pct==4);
                assert(!memcmp(right,&shared,sizeof shared));
            }
            assert(!memcmp(guide_reports+1,initial+1,sizeof *initial));
            assert(players[0].DirectControl[0]==lead->ThingOffset);
            *left=short_path;*right=shared;
            memcpy(guide_reports,initial,sizeof initial);
            env_tick=now;nav_turn=planned;nav_cursor=position;
        }
        // Two orders can be waiting at once. The second search must
        // see the first walker's new crossing in the same planning turn.
        for(int first=0;first<2;first++){
            nav_cursor=first?mate->ThingOffset:lead->ThingOffset;
            for(int i=0;i<2;i++){
                key.keysym.sym=SDLK_5;
                assert(guide_key(&key) && guide_focus==i+1);
                key.keysym.sym=SDLK_MINUS;
                assert(guide_key(&key) && !guide_focus);
            }
            assert(left->alternative==REQUEST_QUIETER && right->alternative==REQUEST_QUIETER);
            env_tick++;navigation_step();
            assert(left->portal==2-first && right->portal==1+first);
            for(int i=0;i<2;i++){
                assert(guide_report(i,&note) && note.state==(i==first?ROUTE_QUIETER:ROUTE_BUSY));
                assert(note.peers_before==(i==first) && note.peers_after==(i!=first));
            }
            *left=short_path;*right=shared;
            memcpy(guide_reports,initial,sizeof initial);
            env_tick=now;nav_turn=planned;nav_cursor=position;
        }
        guide_focus=1;
        key.keysym.sym=SDLK_MINUS;
        assert(guide_key(&key) && left->alternative==REQUEST_QUIETER);
        Gap exit_before=gaps[1];
        gaps[1].half=0;
        env_tick++;navigation_step();
        assert(guide_report(0,&note) && note.state==ROUTE_UNCHANGED);
        assert(!memcmp(left,&short_path,sizeof *left) && !memcmp(right,&shared,sizeof shared));
        gaps[1]=exit_before;
        memcpy(guide_reports,initial,sizeof initial);
        env_tick=now;nav_turn=planned;nav_cursor=position;
        puts("PASS quieter gate closed exit and two same-turn requests in both planner orders, one walker per gate");
        guide_focus=1;
        assert(guide_key(&key) && left->alternative==REQUEST_QUIETER);
        assert(guide_request(0,0,REQUEST_OTHER) && left->alternative==REQUEST_OTHER);
        *left=short_path;
        guide_focus=0;
        memcpy(guide_reports,pair,sizeof pair);
        puts("PASS quieter gate 4 key and crossing pairs, +4%, 1>0 accepted, 0>0 declined, neighbour revised, priority and timeout");
        puts("PASS traffic focus shared gate 01 and 02 both 1>0, 1452 to 1507, +4%, speed none, traffic 01");
    }
    *right=long_path;
    // A changed, unsafe or abandoned order no longer reserves a breach.
    int cell=city_index(3810,4026);
    Street old=street[cell];
    street[cell].fire=env_tick;env_live++;
    assert(fire_ahead(nav_pos(lead),left) && !squad_bottleneck(mate));
    street[cell]=old;env_live--;
    lead->Flag2|=TgF2_KnockedOut;
    assert(!squad_bottleneck(mate));
    lead->Flag2&=~TgF2_KnockedOut;
    left->until=env_tick;assert(!squad_bottleneck(mate));*left=short_path;
    left->next=1;
    resolve_alternative(mate,right,REQUEST_FASTER);
    assert(guide_report(1,&note) && note.state==ROUTE_OPENING && right->portal==1);
    *left=short_path;*right=long_path;
    // One, two and three peers at the faster opening. If the numbers
    // are equal, or the current opening is busier, the saving wins.
    struct Thing saved[2]={pool[3],pool[4]};
    struct Thing *team[2]={players[0].MyAgent[2],players[0].MyAgent[3]};
    Route prior[2]={routes[3],routes[4]};
    for(int i=0;i<2;i++){
        struct Thing *peer=pool+3+i;
        *peer=*lead;peer->ThingOffset=3+i;peer->U.UPerson.UniqueID=27+i;
        players[0].MyAgent[2+i]=peer;
    }
    // Compare all three peers independently from a single receipt. A
    // change in traffic and a change in surface are independent signals.
    routes[3]=routes[4]=(Route){0};
    resolve_alternative(mate,right,REQUEST_PREVIEW);
    RouteReceipt snapshot=guide_reports[1];
    const int peer_ids[]={lead->ThingOffset,3,4};
    for(int mask=0;mask<27;mask++){
        int n=mask,fast=0,slow=0;
        for(int i=0;i<3;i++,n/=3){
            int gate=n%3,id=peer_ids[i];
            fast+=gate==1;slow+=gate==2;
            routes[id]=gate==1?short_path:gate==2?long_path:(Route){0};
            routes[id].uid=pool[id].U.UPerson.UniqueID;
        }
        for(int rough=0;rough<=1;rough++){
            street[debris].rubble=rough;
            assert(guide_report(1,&note) && note.state==ROUTE_PREVIEW_GATE);
            assert(note.peers_before==slow && note.peers_after==fast && note.tick==snapshot.report.tick);
            assert(note.time_pct==(rough?-1:-4) && note.revised==(rough || fast!=1 || slow!=0));
            key.keysym.sym=rough?SDLK_KP_5:SDLK_5;
            assert(guide_key(&key) && guide_focus==(slow>fast?2:0));
            assert(!memcmp(&snapshot,guide_reports+1,sizeof snapshot) && !memcmp(right,&long_path,sizeof *right));
            resolve_alternative(mate,right,REQUEST_QUIETER);
            assert(guide_report(1,&note) && note.state==(slow>fast?ROUTE_QUIETER:ROUTE_BUSY));
            assert(note.peers_before==slow && note.peers_after==fast && note.time_pct==(rough?-1:-4));
            if(slow>fast)assert(right->portal==1);
            else assert(!memcmp(right,&long_path,sizeof *right));
            *right=long_path;
            guide_reports[1]=snapshot;
            // Even when faster and quieter, this crossing adds rubble
            // or ties the current path. A surface request must refuse it.
            Route neighbour=*left;
            int control=players[0].DirectControl[0];
            guide_focus=2;
            key.keysym.sym=rough?SDLK_KP_PLUS:SDLK_EQUALS;
            assert(guide_key(&key) && !guide_focus && right->alternative==REQUEST_CLEANER);
            assert(!memcmp(left,&neighbour,sizeof neighbour) && control==players[0].DirectControl[0]);
            int request=right->alternative;
            right->alternative=0;
            resolve_alternative(mate,right,request);
            assert(guide_report(1,&note) && note.state==ROUTE_NOT_CLEANER);
            assert(!note.rough_before && (note.rough_after>0)==rough && note.time_pct==(rough?-1:-4));
            assert(note.peers_before==slow && note.peers_after==fast && !memcmp(right,&long_path,sizeof *right));
            guide_reports[1]=snapshot;
        }
    }
    street[debris]=prior_road;
    *left=short_path;
    guide_focus=0;
    puts("PASS quieter gate 54 assignments and surfaces, only strict reductions, no faster detour into a queue");
    puts("PASS cleaner gate 02 across 54 assignments and surfaces, faster ties or worse rejected, neighbour unchanged");
    puts("PASS traffic focus gate 02 across 27 assignments and 2 surfaces, snapshot unchanged");
    puts("PASS live gate loads 27 assignments x 2 surfaces, 0>1, 0>0, 1>0, 0>3, immutable preview and decision");
    for(int mask=0;mask<9;mask++){
        int n=mask,fast=1,slow=0;
        for(int i=0;i<2;i++,n/=3){
            int gate=n%3;
            fast+=gate==1;slow+=gate==2;
            Route *peer=routes+3+i;
            *peer=gate==1?short_path:gate==2?long_path:(Route){0};
            peer->uid=pool[3+i].U.UPerson.UniqueID;
        }
        *right=long_path;
        resolve_alternative(mate,right,REQUEST_FASTER);
        assert(guide_report(1,&note) && note.time_pct==-4);
        if(fast>slow){
            assert(note.state==ROUTE_BUSY && note.peers_before==slow && note.peers_after==fast);
            assert(!memcmp(right,&long_path,sizeof *right));
        }else assert(note.state==ROUTE_OPENING && right->portal==1);
    }
    for(int i=0;i<2;i++){
        pool[3+i]=saved[i];players[0].MyAgent[2+i]=team[i];routes[3+i]=prior[i];
    }
    // With both agents on the longer path, only one may move over.
    *right=long_path;*left=long_path;left->uid=short_path.uid;
    key.keysym.sym=SDLK_KP_0;
    assert(guide_key(&key));env_tick++;navigation_step();
    assert(left->portal+right->portal==3);
    for(int i=0;i<2;i++){
        assert(guide_report(i,&note));
        assert(note.state==((i?right:left)->portal==1?ROUTE_OPENING:ROUTE_BUSY));
    }
    *left=short_path;*right=long_path;
    players[0].DirectControl[0]=direct;guide_enabled=mode;guide_digits=held;
    env_tick=tick;nav_turn=turn;nav_cursor=cursor;
    memcpy(guide_reports,receipts,sizeof receipts);
    puts("PASS breach split 0>1 keeps 1507 over 1452 (-4%), manual override, expired, unsafe and passed crossings");
    puts("PASS breach load nine peer assignments, ties, same-turn split and no extra search");
}
// Compare the forecast to the actual fire loop, including each intermediate
// turn. A preview must not reserve cells, consume charges or change the wind.
static int check_fire_forecast(FireForecast out[FIRE_FORECAST_MAX]){
    static Street before[128*128];
    memcpy(before,street,sizeof street);
    int gust=env_gust,live=env_live;
    unsigned tick=env_tick,spread=env_spread,bursts=env_bursts;
    int count=forecast_fires(out);
    assert(!memcmp(before,street,sizeof street) && tick==env_tick && gust==env_gust);
    assert(live==env_live && spread==env_spread && bursts==env_bursts);
    assert(count>=0 && count<=FIRE_FORECAST_MAX);
    int seen=0,charged=0;
    for(int delay=1;delay<=12;delay++){
        env_tick++;env_gust=street_gust(env_tick);
        street_fires_step();
        while(seen<count && out[seen].delay==delay){
            FireForecast f=out[seen++];
            assert(before[f.from].fire==env_tick-12 && street[f.cell].fire==env_tick);
            assert(street[f.cell].depth==before[f.from].depth+1);
            assert(f.charged==!!before[f.cell].charge && f.charged==(street[f.cell].burst==env_tick));
            for(int i=0;i<seen-1;i++)assert(f.cell!=out[i].cell);
            charged+=f.charged;
        }
        assert(env_spread==spread+seen && env_bursts==bursts+charged && env_live<=32);
    }
    assert(seen==count);
    memcpy(street,before,sizeof street);
    env_tick=tick;env_gust=gust;env_live=live;env_spread=spread;env_bursts=bursts;
    return count;
}
static void test_fire_forecast(void){
    static Street saved[128*128];
    memcpy(saved,street,sizeof street);
    int weather=env_weather,map=env_map,gust=env_gust,live=env_live;
    unsigned now=env_tick;
    const int climates[]={MWeathr_Sunny,MWeathr_Rainy,MWeathr_Snowy};
    const int step[]={1,128,-1,-128};
    FireForecast out[FIRE_FORECAST_MAX];
    int k=city_index(8192,8192);
    // All four wind changes across turn 288, delays 1..12 and two
    // generations. Check fallback when the first two cells are unusable.
    env_tick=287;
    for(int wind=0;wind<4;wind++){
        for(env_map=1;env_map<128;env_map++)
            if(street_gust(env_tick)!=wind && street_gust(env_tick+1)==wind)break;
        assert(env_map<128);
        env_gust=street_gust(env_tick);
        for(int w=0;w<3;w++)for(int delay=1;delay<=12;delay++)for(int block=0;block<2;block++){
            env_weather=climates[w];
            memset(street,0,sizeof street);env_live=1;
            street[k]=(Street){.fire=env_tick+delay-12,.depth=delay%2};
            int ahead=k+step[wind],side=k+step[(wind+1)%4];
            test_map[ahead].Alt=block?25:24;
            test_map[side].Flags2=block?MEF2_Unkn04:0;
            int first=k+step[(wind+2*block)%4],second=k+step[(wind+2*block+1)%4];
            street[first].charge=1;
            int n=check_fire_forecast(out);
            assert(n==(w==1?1:2) && out[0].cell==first && out[0].delay==delay && out[0].charged);
            if(n>1)assert(out[1].cell==second && !out[1].charged);
            test_map[ahead].Alt=test_map[side].Flags2=0;
        }
    }
    puts("PASS forecast 288 fire windows x 12 turns, future gusts, slopes, blocked streets, three climates, no writes");
    // The test wall at z=4100 blocks the only target until the panel
    // falls. The forecast must respect its due turn without opening it.
    int origin=city_index(3712,3968);
    memset(street,0,sizeof street);env_live=1;
    street[origin].fire=env_tick-7;
    street[origin+128].charge=1;
    test_map[origin+1].Flags2=test_map[origin-1].Flags2=test_map[origin-128].Flags2=MEF2_Unkn04;
    unsigned ready=gaps[0].ready;
    for(int wait=4;wait<=6;wait++){
        gaps[0].ready=env_tick+wait;
        assert(!street_fire_path(origin,origin+128));
        assert(check_fire_forecast(out)==(wait<=5));
        if(wait<=5)assert(out[0].from==origin && out[0].delay==5 && out[0].cell==origin+128 && out[0].charged);
        assert(gaps[0].ready==env_tick+wait && !street_fire_path(origin,origin+128));
    }
    gaps[0].ready=ready;
    test_map[origin+1].Flags2=test_map[origin-1].Flags2=test_map[origin-128].Flags2=0;
    puts("PASS forecast falling panel ready before, on or after ignition, charged target and unchanged passage");
    // On equal deadlines the lower cell index wins a shared target.
    // Earlier deadlines take precedence over map order.
    for(int delta=-1;delta<=1;delta++){
        memset(street,0,sizeof street);env_live=2;
        street[k-1].fire=env_tick-6;
        street[k+1].fire=env_tick-6+delta;
        street[k].charge=1;
        test_map[k-2].Flags2=test_map[k+2].Flags2=MEF2_Unkn04;
        for(int j=-1;j<=1;j+=2)test_map[k+j-128].Flags2=test_map[k+j+128].Flags2=MEF2_Unkn04;
        assert(check_fire_forecast(out)==1 && out[0].cell==k && out[0].charged);
        assert(out[0].from==(delta<0?k+1:k-1));
        test_map[k-2].Flags2=test_map[k+2].Flags2=0;
        for(int j=-1;j<=1;j+=2)test_map[k+j-128].Flags2=test_map[k+j+128].Flags2=0;
    }
    for(int w=0;w<3;w++)for(int sign=-1;sign<=1;sign+=2){
        env_weather=climates[w];
        memset(street,0,sizeof street);env_live=32;
        street[k].fire=env_tick-6;
        for(int i=0;i<30;i++)street[129+i]=(Street){.fire=env_tick,.depth=2};
        // The last available slot can be released before or after k.
        street[k+sign*256].fire=env_tick+6-burn_time();
        assert(check_fire_forecast(out)==(sign<0));
        // The same scan order governs the end of the 50-turn scorch mark.
        memset(street,0,sizeof street);env_live=1;
        street[k].fire=env_tick-6;
        street[k+sign].fire=env_tick+6-burn_time()-50;
        test_map[k-sign].Flags2=test_map[k+128].Flags2=test_map[k-128].Flags2=MEF2_Unkn04;
        assert(check_fire_forecast(out)==(sign<0));
        if(sign<0)assert(out[0].cell==k-1);
        test_map[k-sign].Flags2=test_map[k+128].Flags2=test_map[k-128].Flags2=0;
    }
    puts("PASS forecast shared target, chronological order, 32-fire cap, burnout, depth and scorch expiry on both sides");
    memcpy(street,saved,sizeof street);
    env_tick=now;env_map=map;env_weather=weather;env_gust=gust;env_live=live;
}
static void test_watch_phases(void){
    int k=city_index(8192,8192),weather=env_weather;
    Street prior=street[k];
    unsigned t=env_tick;
    const int climates[]={MWeathr_Sunny,MWeathr_Rainy,MWeathr_Snowy},duration[]={92,48,60};
    for(int w=0;w<3;w++){
        env_weather=climates[w];
        street[k]=(Street){.fire=25,.rubble=25};
        for(int age=0;age<duration[w]+50;age++){
            env_tick=25+age;
            int left=duration[w]-age,turns=-1;
            int phase=left>0?WATCH_FLAME:left>-12?WATCH_CLEAR:0;
            assert(!watch_phase(k,0,&turns));
            assert(watch_phase(k,1,&turns)==phase);
            assert(!phase || turns==SDL_max(0,left));
            assert(watch_phase(k,2,&turns)==(left>12?0:phase));
            assert((left>0)==street_burning(k));
            assert((left<=0)==street_walkable(k));
        }
    }
    street[k]=prior;env_weather=weather;env_tick=t;
    puts("PASS watch phases 350 ages in three climates, final 12 turns, 12 clear turns, scorch and rubble");
    Uint8 risk[128*128]={0};
    NavPoint start={8064,8064},end={8576,8576};
    Route road={.count=1,.next=1,.path={end}};
    for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
        int j=k+x+128*z;
        risk[j]=1;
        assert(watch_crosses(start,&road,risk)==(x==z));
        risk[j]=0;
    }
    risk[k]=1;
    road=(Route){.count=2,.next=2,.path={{8320,8576},{8320,8064}}};
    assert(watch_crosses(start,&road,risk));
    assert(!watch_crosses((NavPoint){0,0},&road,risk));
    road.next=0;assert(!watch_crosses(start,&road,risk));
    puts("PASS watch geometry start, destination, diagonal, vertex, bend, invalid start and completed path");
}
static void test_navigation(void){
    clear_cover();
    env_tick=80;
    memset(test_map,0,sizeof test_map);
    struct Thing *a=pool+2;
    test_route_corners(a);
    test_fire_orders(a);
    test_debris_orders(a);
    a->State=PerSt_GOTO_POINT;
    a->X=4000<<8;a->Z=3450<<8;
    a->U.UPerson.GotoX=4000;a->U.UPerson.GotoZ=4750;
    pool[1].Flag=0;
    test_edges[1]=(struct ColVect){.X1=800,.X2=8100,.Z1=4100,.Z2=4100};
    links[1]=(struct ColVectList){.Object=1,.Vect=1};
    for(int x=3;x<=31;x++)test_map[x+16*128].ColHead=1;
    Route check={0};
    assert(!plan_path(a,ordered_point(a),&check,0));
    gaps[0]=(Gap){.owner=1,.vector=1,.p={3810,0,4100},.half=125,.ux=1};
    gaps[1]=(Gap){.owner=1,.vector=1,.p={4290,0,4100},.half=125,.ux=1};
    gap_count=2;
    test_fire_forecast();
    test_watch_phases();
    Route *r=routes+2;
    a->Flag2|=TgF2_KnockedOut;
    navigation_step();
    assert(!r->count && !r->retry);
    a->Flag2&=~TgF2_KnockedOut;
    a->Flag2|=TgF2_ExistsOffMap;
    env_tick++;navigation_step();
    assert(!r->count && !r->retry);
    a->Flag2&=~TgF2_ExistsOffMap;
    env_tick++;navigation_step();
    assert(route_valid(a,r) && r->portal==1);
    a->Flag2|=TgF2_KnockedOut;
    assert(!route_valid(a,r));
    a->Flag2&=~TgF2_KnockedOut;
    assert(route_valid(a,r));
    puts("PASS knocked-out and off-map agents consume no route search or retry delay");
    {
        int direct=players[0].DirectControl[0];
        players[0].DirectControl[0]=a->ThingOffset;
        SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F7,.mod=KMOD_CTRL|KMOD_SHIFT}};
        guide_enabled=GUIDE_SINGLE;
        Route initial=*r;
        assert(guide_key(&key));env_tick++;navigation_step();
        assert(route_valid(a,r) && r->portal==2 && !nav_dist(r->goal,initial.goal));
        RouteReport note;
        assert(guide_report(0,&note) && note.state==ROUTE_OPENING && note.before==1452 && note.after==1507 && note.time_pct==4);
        print_choice("gap-original",&initial);
        print_choice("gap-chosen",r);
        walk_choice(a,*r);
        SDL_KeyboardEvent speed={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_0,.mod=KMOD_CTRL|KMOD_SHIFT}};
        assert(guide_key(&speed));env_tick++;navigation_step();
        assert(guide_report(0,&note) && note.state==ROUTE_OPENING && note.time_pct==-4 &&
               note.before==1507 && note.after==1452 && r->portal==1);
        Route shorter=*r;
        assert(guide_key(&speed));env_tick++;navigation_step();
        assert(guide_report(0,&note) && note.state==ROUTE_DECLINED && note.time_pct==4 &&
               note.before==1452 && note.after==1507 && !memcmp(&shorter,r,sizeof shorter));
        puts("PASS speed order breach 1507 to 1452 (-4%), slower return (+4%) declined without changing route");
        assert(guide_key(&key));env_tick++;navigation_step();assert(r->portal==2);
        assert(guide_key(&key));env_tick++;navigation_step();
        assert(route_valid(a,r) && r->portal==1);
        gaps[1].half=70;
        Route keep=*r;
        key.keysym.sym=SDLK_9;
        assert(guide_key(&key));env_tick++;navigation_step();
        assert(guide_report(0,&note) && note.state==ROUTE_UNCHANGED && !memcmp(&keep,r,sizeof keep));
        key.keysym.sym=SDLK_F7;
        assert(guide_key(&key));env_tick++;navigation_step();
        assert(!memcmp(&keep,r,sizeof keep));
        assert(guide_report(0,&note) && note.state==ROUTE_UNCHANGED &&
               note.after==1452 && note.before==note.after && !note.time_pct);
        guide_enabled=0;assert(!guide_report(0,&note));
        puts("PASS route reports pending, 1168 to 1168 (-7%), 1452 to 1507 (+4%), unchanged, squad, hazard and expiry at 32");
        gaps[1].half=125;
        Route crossed=*r;crossed.next=1;
        struct Thing beyond=*a;beyond.Z=4200*256;
        assert(!alternate_path(&beyond,&crossed));
        *r=initial;guide_enabled=0;players[0].DirectControl[0]=direct;
        puts("PASS alternate breach 1 to 2 and back, no change if too narrow or already passed");
    }
    assert(plan_path(a,ordered_point(a),&check,1) && check.portal==2);
    struct Thing *mate=pool+5,previous=*mate;
    *mate=*a;mate->ThingOffset=5;mate->U.UPerson.UniqueID=15;
    players[0].MyAgent[1]=mate;
    assert(squad_bottleneck(mate)==1 && !squad_bottleneck(a));
    env_tick++;navigation_step();
    assert(route_valid(mate,routes+5) && routes[5].portal==2);
    test_speed_split(a,mate);
    gaps[1].half=70;
    assert(plan_path(mate,ordered_point(mate),&check,squad_bottleneck(mate)) && check.portal==1);
    gaps[1].half=125;
    a->U.UPerson.GotoX++;assert(!squad_bottleneck(mate));a->U.UPerson.GotoX--;
    mate->U.UPerson.EffectiveGroup++;assert(!squad_bottleneck(mate));mate->U.UPerson.EffectiveGroup--;
    Route saved_route=*r;
    r->next=1;
    assert(!squad_bottleneck(mate));
    *r=saved_route;
    {
        struct Thing original=*a;
        a->X=mate->X=3810*256;a->Z=4004*256;mate->Z=4090*256;
        Route queue={.path={{3810,4196}},.count=1,.next=1,.prior=nav_pos(a),
                     .group=a->U.UPerson.EffectiveGroup,.stamp=env_tick};
        int dx=0,dz=0;
        for(int tick=1;tick<=12;tick++){
            assert(route_step(a,&queue,&dx,&dz,1) && !dx && !dz);
            assert(queue.count && queue.waiting==tick && !queue.stalled);
        }
        Route timeout=queue;
        assert(route_step(a,&timeout,&dx,&dz,1) && !timeout.count);
        mate->Y=53<<5;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0 && queue.count && !queue.waiting);
        mate->Y=0;mate->Flag2|=TgF2_KnockedOut;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0);
        mate->Flag2=TgF2_ExistsOffMap;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0);
        mate->Flag2=0;mate->Y=52<<5;
        assert(route_step(a,&queue,&dx,&dz,1) && !dz && queue.waiting==1);
        mate->Z=4300*256;mate->Y=0;
        assert(route_step(a,&queue,&dx,&dz,1) && dz>0 && !queue.stalled);
        *a=original;
        puts("PASS doorway yield resumes after twelve waits, ignores other floors and inactive peers, times out at thirteen");
    }
    players[0].MyAgent[1]=NULL;*mate=previous;routes[5]=(Route){0};
    puts("PASS squad splits between breaches, shares sole crossing, releases changed orders and passed openings");
    a->U.UPerson.GotoX++;
    assert(!route_valid(a,r));a->U.UPerson.GotoX--;
    unsigned initial_retry=r->retry;
    a->U.UPerson.GotoX=4500;
    env_tick++;navigation_step();
    assert(env_tick<initial_retry && route_valid(a,r) && r->portal==2 && r->goal.x==4500);
    a->U.UPerson.GotoX=9000;
    env_tick++;navigation_step();
    assert(!r->count && !r->next && r->goal.x==9000);
    unsigned failed_retry=r->retry;
    env_tick++;navigation_step();
    assert(!r->count && r->retry==failed_retry);
    a->U.UPerson.GotoX=4000;
    env_tick++;navigation_step();
    assert(env_tick<failed_retry && route_valid(a,r) && r->portal==1);
    puts("PASS changed destinations bypass retry delay, unchanged failed orders stay throttled");
    gaps[0].ready=env_tick+4;gaps[1].ready=env_tick+2;gaps[1].half=70;
    a->U.UPerson.GotoX=3990;
    env_tick++;navigation_step();
    assert(!r->count && r->failed_at==env_tick);
    unsigned blocked_retry=r->retry;
    for(int tick=0;tick<2;tick++){
        env_tick++;navigation_step();
        assert(!r->count && r->retry==blocked_retry);
    }
    env_tick++;navigation_step();
    assert(env_tick<blocked_retry && route_valid(a,r) && r->portal==1 && !r->failed_at);
    gaps[1].half=125;gaps[1].ready=env_tick+1;
    unsigned established=r->until;
    env_tick++;navigation_step();
    assert(r->until==established && r->portal==1);
    a->U.UPerson.GotoX=4000;env_tick++;navigation_step();
    assert(route_valid(a,r) && r->portal==1);
    puts("PASS failed order retries when a usable breach opens, ignores narrow gaps and preserves active routes");
    Route interrupted=*r;
    NavPoint next=interrupted.path[interrupted.next-1];
    int cell=city_index(next.x,next.z),dx0=1,dz0=1;
    street[cell].fire=env_tick;
    assert(route_step(a,&interrupted,&dx0,&dz0,0) && !interrupted.count && !dx0 && !dz0);
    street[cell].fire=0;
    fallout.solid=1;
    street_falls[0]=(StreetFall){.solid=1,.radius=42,.stop={3810,0,4100}};
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    reset_falls();
    street[city_index(3810,4100)].fire=env_tick;
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    street[city_index(3810,4100)].fire=0;
    gaps[0].half=70;
    assert(plan_path(a,ordered_point(a),&check,0) && check.portal==2);
    gaps[0].half=125;
    for(int k=0;k<95 && r->next;k++){
        env_tick++;navigation_step();
        int dx=20*256,dz=0;
        assert(navigate_stride(a,&dx,&dz,0));
        a->X+=dx;a->Z+=dz;
    }
    assert(nav_dist(nav_pos(a),ordered_point(a))<11);
    puts("PASS player route through offset opening, congestion, fire, narrow gap and change of orders");
    clear_cover();memset(test_map,0,sizeof test_map);
    a->State=PerSt_NONE;a->X=6000<<8;a->Z=6000<<8;
    for(int i=3;i<=6;i++){
        struct Thing *p=pool+i;
        p->Flag=0;p->PTarget=a;p->U.UPerson.EffectiveGroup=2;
        p->State=PerSt_KILL_PERSON;p->X=(6000+(i==4?-240:i==5?240:0))*256;
        p->Z=(i==6?7650:7300)*256;
    }
    env_tick++;navigation_step();
    assert(routes[3].count && routes[4].count && !routes[5].count);
    env_tick++;navigation_step();
    for(int i=3;i<=6;i++)assert(routes[i].sector==i-3 && routes[i].target==2 && routes[i].count>0);
    assert(routes[3].goal.z>6500 && routes[4].goal.x<5600 && routes[5].goal.x>6400 && routes[6].goal.z<5600);
    for(int n=0;n<138;n++){
        env_tick++;navigation_step();
        for(int i=3;i<=6;i++){
            int dx=0,dz=0;
            assert(navigate_stride(pool+i,&dx,&dz,1));
            pool[i].X+=dx;pool[i].Z+=dz;
            assert(nav_dist(nav_pos(pool+i),nav_pos(a))>295);
        }
    }
    for(int i=3;i<=6;i++)printf("sector %d remaining %d distance %.1f\n",i-3,routes[i].next,nav_dist(nav_pos(pool+i),routes[i].goal));
    for(int i=3;i<=6;i++)assert(nav_dist(nav_pos(pool+i),routes[i].goal)<12);
    a->X+=300*256;assert(!route_valid(pool+4,routes+4));
    a->X-=300*256;pool[4].PTarget=NULL;assert(!route_valid(pool+4,routes+4));
    pool[5].Flag=TngF_Persuaded;assert(!route_valid(pool+5,routes+5));
    clear_cover();assert(!routes[6].count);
    int portal;
    NavPoint start={6000,6000},end={6200,6000};
    wrecks[0]=(Wreck){.born=env_tick,.count=1,.chip={{6100,6000,0,2}}};
    city_stats.groups=1;
    assert(nav_edge(a,start,end,&portal)>0);
    env_tick+=2;assert(nav_edge(a,start,end,&portal)<0);
    env_tick+=418;assert(nav_edge(a,start,end,&portal)>0);
    clear_debris();
    puts("PASS routing around landed wreckage until expiry");
    struct Thing *hurt=pool+4,*cover=pool+3;
    hurt->PTarget=cover->PTarget=a;
    hurt->U.UPerson.MaxHealth=300;hurt->Health=100;
    a->Z=500*256;cover->Z=900*256;hurt->Z=950*256;
    a->X=cover->X=6000*256;hurt->X=6200*256;
    env_tick+=10-env_tick%10+7;
    Route *back=routes+4;
    *back=(Route){.uid=hurt->U.UPerson.UniqueID,.group=2,.until=env_tick+150};
    assert(plan_manoeuvre(hurt,back,2) && back->withdraw && back->goal.z>1200);
    // Place the direct retreat and the two diagonal exits in distinct cells.
    a->X=hurt->X=6016*256;
    int direct=city_index(6016,1310),left=city_index(5790,1230),right=city_index(6242,1230);
    Route escape={0};
    assert(plan_manoeuvre(hurt,&escape,2) && fabsf(escape.goal.x-6016)<1);
    street[direct].rubble=1;
    assert(plan_manoeuvre(hurt,&escape,2) && escape.goal.x<5900);
    street[left].fire=env_tick;
    assert(plan_manoeuvre(hurt,&escape,2) && escape.goal.x>6200);
    street[right].fire=env_tick;
    assert(plan_manoeuvre(hurt,&escape,2) && fabsf(escape.goal.x-6016)<1);
    street[direct].fire=env_tick;
    assert(!plan_manoeuvre(hurt,&escape,2));
    street[left].fire=env_tick-burn_time()+1;
    assert(!plan_manoeuvre(hurt,&escape,2));
    street[left].fire--;
    assert(plan_manoeuvre(hurt,&escape,2) && escape.goal.x<5900);
    puts("PASS wounded defender takes the first extinguished exit while both other cells still burn");
    street[direct].fire=street[direct].rubble=street[left].fire=street[right].fire=0;
    a->X=6000*256;hurt->X=6200*256;
    puts("PASS wounded retreat ranks clear diagonals ahead of rubble, avoids fire and preserves straight ties");
    obstruction=0;assert(tactical_trigger(cover)==1);
    obstruction=4;assert(!tactical_trigger(cover));
    obstruction=0;env_tick+=3;assert(!tactical_trigger(cover));
    hurt->Health++;assert(!route_valid(hurt,back));
    fx_active=1;env_weather=MWeathr_Rainy;
    tactical_crossed(a,a->X-48*256,a->Z);assert(!shoe_cursor);
    tactical_crossed(a,a->X-48*256,a->Z);assert(shoe_cursor==1);
    tactical_crossed(a,a->X-320*256,a->Z);assert(shoe_cursor==1);
    clear_tracks();assert(!shoe_cursor && !weather_steps[2].travel);
    // Same path split into two fast displacements or five short ones.
    int old_x=a->X,old_z=a->Z;
    a->X=80*256;a->Z=400*256;
    tactical_crossed(a,0,a->Z);assert(!shoe_cursor);
    a->X=240*256;tactical_crossed(a,80*256,a->Z);
    assert(shoe_cursor==2 && weather_steps[2].travel==48);
    assert(tracks[0].p.x==96 && tracks[0].p.z==417);
    assert(tracks[1].p.x==192 && tracks[1].p.z==383 && tracks[0].seed!=tracks[1].seed);
    clear_tracks();
    for(int i=1;i<=5;i++){
        a->X=i*48*256;tactical_crossed(a,a->X-48*256,a->Z);
    }
    assert(shoe_cursor==2 && weather_steps[2].travel==48);
    assert(tracks[0].p.x==96 && tracks[0].p.z==417);
    assert(tracks[1].p.x==192 && tracks[1].p.z==383);
    a->Z+=64*256;tactical_crossed(a,a->X,400*256);
    assert(shoe_cursor==3 && tracks[2].p.x==223 && tracks[2].p.z==448);
    a->X+=192*256;tactical_crossed(a,a->X-192*256,a->Z);
    assert(shoe_cursor==3 && !weather_steps[2].travel);
    clear_tracks();
    a->X=48*256;a->Z=400*256;
    tactical_crossed(a,0,a->Z);
    stepped[2]=env_tick;
    tactical_crossed(a,a->X,a->Z);
    assert(!shoe_cursor && weather_steps[2].travel==48);
    a->X+=48*256;tactical_crossed(a,48*256,a->Z);
    assert(shoe_cursor==1 && tracks[0].p.x==96 && tracks[0].p.z==417);
    env_weather=MWeathr_None;
    a->X+=96*256;tactical_crossed(a,96*256,a->Z);
    assert(shoe_cursor==2 && tracks[1].p.x==192 && tracks[1].p.z==383);
    stepped[2]=0;a->X+=96*256;tactical_crossed(a,192*256,a->Z);
    assert(shoe_cursor==2);
    env_weather=MWeathr_Rainy;
    puts("PASS routed steps use collision displacement, preserve manual cadence and skip stationary turns");
    a->X=old_x;a->Z=old_z;clear_tracks();
    puts("PASS spatial stride spacing, split moves, side alternation and cornering");
    ingame.CurrentMission=0;
    mission_list[0].Atmosphere=MAtmsph_Earth|(MWeathr_Rainy<<4);
    slope_fixture=1;
    route_foot((NavPoint){400,400},1,0,20,1,1);
    route_foot((NavPoint){400,400},-1,0,20,1,2);
    assert(tracks[0].p.y==5 && tracks[0].toe.y==8);
    assert(tracks[1].p.y==1 && tracks[1].toe.y==-2);
    assert(tracks[0].rise_x==16 && tracks[0].rise_z==7);
    assert(tracks[1].rise_x==16 && tracks[1].rise_z==7);
    slope_fixture=2;
    route_foot((NavPoint){400,400},1,0,0,1,3);
    assert(tracks[2].p.y==3 && tracks[2].toe.y==3);
    route_foot((NavPoint){400,400},1,0,100,1,4);
    assert(tracks[3].p.y==103 && tracks[3].toe.y==103);
    assert(!tracks[2].rise_x && !tracks[3].rise_x && !tracks[3].rise_z);
    slope_fixture=0;
    assert(tracks[0].rise_x==16 && tracks[0].rise_z==7);
    puts("PASS rain rings retain road gradients in both directions and ignore ledges");
    assert(tracks[0].p.y==5 && tracks[0].toe.y==8);
    clear_tracks();
    puts("PASS terrain contacts follow ramps in both directions and reject ledges and elevated surfaces");
    mission_list[0].Atmosphere=MAtmsph_Earth|(MWeathr_Snowy<<4);
    ingame.CurrentMission=0;
    route_foot((NavPoint){0,0},1,0,0,1,1);
    mission_list[0].Atmosphere=MAtmsph_Earth|(MWeathr_Rainy<<4);
    assert(tracks[0].weather==MWeathr_Snowy && visual_weather()==MWeathr_Rainy);
    Footfall snow=tracks[0];
    assert(snow.wind_tick==env_tick);
    PanelPoint east={1,0,0},west={-1,0,0},calm={0};
    PanelPoint launch=step_particle(snow,0,0,east);
    assert(launch.x==snow.p.x && launch.y==snow.p.y && launch.z==snow.p.z);
    PanelPoint mid=step_particle(snow,0,.5f,east),reverse=step_particle(snow,0,.5f,west);
    assert(mid.x-reverse.x==16 && mid.z==reverse.z && mid.y>snow.p.y);
    PanelPoint landing=step_particle(snow,0,1,east),still=step_particle(snow,0,1,calm);
    assert(landing.x-still.x==32 && landing.y==snow.p.y && still.x==snow.p.x-9);
    snow.weather=MWeathr_Rainy;
    assert(step_particle(snow,0,1,west).x==snow.p.x-18 && tracks[0].p.x==launch.x);
    puts("PASS snow powder lift, wind reversal, drag and settled footprint independence");
    snow.rise_x=snow.rise_z=0;
    float last_flight=0;
    for(unsigned n=0;n<32;n++){
        unsigned seed=n<<27;
        float flight=splash_duration(seed);
        assert(flight>last_flight && flight>4.5f && flight<=7.f);
        PanelPoint a=step_particle(snow,seed,1.f/flight,calm);
        PanelPoint b=step_particle(snow,seed,2.f/flight,calm);
        PanelPoint c=step_particle(snow,seed,3.f/flight,calm);
        assert(fabsf(c.y-2*b.y+a.y+110.f/49.f)<.001f);
        assert(step_particle(snow,seed,1,calm).y==snow.p.y);
        last_flight=flight;
    }
    assert(last_flight==7.f);
    puts("PASS all 32 splash heights share gravity and land in increasing flight time");
    assert(splash_length(2,0,0)==2 && splash_length(2,3,-4)==4.5f);
    assert(splash_length(2,-40,30)==5);
    for(int dir=-1;dir<=1;dir+=2){
        snow.rise_x=dir*16;snow.rise_z=-dir*8;
        for(int i=0;i<=7;i++){
            PanelPoint drop=step_particle(snow,157u<<8,i/7.f,calm);
            float ground=snow.p.y+(drop.x-snow.p.x)*dir*.25f-(drop.z-snow.p.z)*dir*.125f;
            if(i==0 || i==7)assert(fabsf(drop.y-ground)<.001f);
            else assert(drop.y>ground);
        }
    }
    puts("PASS projected splash length, stationary droplets and rain landing on sloped roads");
    clear_tracks();
    assert(track_strength(MWeathr_Rainy,24)==0 && track_strength(MWeathr_None,24)==0);
    assert(track_strength(MWeathr_Snowy,24)==.5f && track_strength(MWeathr_Snowy,48)==0);
    assert(track_strength(MWeathr_Snowy,60)==0 && track_strength(MWeathr_Snowy,0)==1);
    RippleAxes flat=ripple_axes(64,0,0,32,0),rotated=ripple_axes(0,32,-64,0,0);
    assert(flat.width==13 && flat.height==6.5f && flat.shear==0);
    assert(rotated.width==flat.width && rotated.height==flat.height && rotated.shear==0);
    RippleAxes tilt=ripple_axes(64,16,0,48,.5f);
    assert(tilt.width==32.5f && tilt.height==24.375f && tilt.shear==8.125f);
    assert(!ripple_axes(0,0,0,0,0).width);
    RippleAxes front={0};
    assert(!toe_ripple(1.5f,flat,&front) && !toe_ripple(7,flat,&front));
    assert(!toe_ripple(3,(RippleAxes){0},&front));
    float opacity=toe_ripple(3.5f,tilt,&front);
    assert(opacity>0 && opacity<.375f && front.width>0 && front.width<tilt.width);
    assert(fabsf(front.shear/front.width-.25f)<.001f && fabsf(front.height/front.width-.75f)<.001f);
    RippleAxes ring={0};
    assert(!landing_ripple(-.01f,tilt,&ring) && !landing_ripple(4,tilt,&ring));
    assert(!landing_ripple(1,(RippleAxes){0},&ring));
    float hit_alpha=landing_ripple(0,tilt,&ring),hit_width=ring.width;
    assert(hit_alpha>0 && hit_width>0 && hit_width<tilt.width);
    assert(landing_ripple(3,tilt,&ring)<hit_alpha && ring.width>hit_width);
    assert(fabsf(ring.shear/ring.width-.25f)<.001f);
    for(unsigned seed=0;seed<64;seed++){
        unsigned drop=highest_drop(seed);
        // Round both flight times to the same precision on i386. The
        // x87 can otherwise keep just one operand in an 80-bit register.
        volatile float longest=splash_duration(drop);
        for(int j=0;j<4;j++){
            volatile float duration=splash_duration(mix_citizen(seed+19*j));
            assert(longest>=duration);
        }
    }
    puts("PASS highest splash droplet emits one projected ring at landing, fading over four steps");
    float first_width=front.width;
    assert(toe_ripple(6,ripple_axes(64,16,0,48,6.f/7),&front)<opacity && front.width>first_width);
    puts("PASS delayed toe ripple grows and fades on the projected road plane");
    WeatherFlow flow={0};
    for(int layer=0;layer<2;layer++){
        float prior=0;
        for(int i=-10;i<=10;i++){
            advance_weather(&flow,MWeathr_Rainy,0,1,i*.1f,1);
            float radius=1.f/(.79f*rain_stretch(&flow,layer));
            assert(radius>=prior && radius<39.f*.25f);
            assert(1.f/.79f+radius*fabsf(flow.slope)<18.f*.25f);
            prior=radius;
        }
    }
    advance_weather(&flow,MWeathr_Rainy,0,0,-.5f,1);
    assert(fabsf(rain_stretch(&flow,0)/rain_stretch(&flow,1)-1.33f)<.001f);
    puts("PASS rain exposure follows projected speed and depth without clipping tilted ends");
    advance_weather(&flow,MWeathr_Rainy,4096,.5f,.25f,1);
    assert(flow.x==0 && flow.y==0 && flow.slope>0);
    advance_weather(&flow,MWeathr_Rainy,4096,.5f,.25f,0);
    assert(flow.x==54 && flow.y==27);
    advance_weather(&flow,MWeathr_Rainy,0,-.5f,0,0);
    assert(flow.x==54 && flow.y==27 && flow.slope<0);
    advance_weather(&flow,MWeathr_Rainy,4096,-.5f,-.25f,0);
    assert(flow.x==0 && flow.y==0);
    advance_weather(&flow,MWeathr_Snowy,4096,1,0,0);
    assert(flow.x==0 && flow.y==0);
    advance_weather(&flow,MWeathr_Snowy,2048,1,0,0);
    assert(flow.x==17 && flow.y==0);
    assert(snow_swing+1.f/.79f<23*.23 && snow_bob+1.f/.79f<23*.23);
    flow.sway=6.283185307179586-.0001;
    double phase_before=flow.sway;
    advance_weather(&flow,MWeathr_Snowy,0,0,0,0);
    assert(flow.sway==phase_before);
    advance_weather(&flow,MWeathr_Snowy,1,0,0,0);
    assert(flow.sway<.001);
    for(int rate=1;rate<=2;rate++){
        double prior=phase_before*rate+1.25,next=flow.sway*rate+1.25;
        assert(fabs(snow_swing*(sin(next)-sin(prior)))<.003);
        assert(fabs(snow_bob*(cos(next)-cos(prior)))<.001);
    }
    puts("PASS individual snow flutter fits cell margins and stays continuous on pause and phase wrap");
    advance_weather(&flow,MWeathr_None,4096,1,0,0);
    assert(!flow.x && !flow.y && !flow.slope);
    for(int snow=0;snow<2;snow++){
        int weather=snow?MWeathr_Snowy:MWeathr_Rainy;
        advance_weather(&flow,weather,0,0,0,1);
        advance_weather(&flow,weather,1048576-128,0,0,0);
        float before[4],after[4];weather_offsets(&flow,before);
        advance_weather(&flow,weather,256,0,0,0);
        weather_offsets(&flow,after);
        for(int layer=0;layer<2;layer++){
            double shift=after[2*layer+1]-before[2*layer+1];
            assert(fabs(shift-(snow?26.:238.)*(layer?1.33:1.)/16.)<.002);
        }
        flow.fall=256*(snow?23.:39.)-.25;weather_offsets(&flow,before);
        flow.fall+=.5;weather_offsets(&flow,after);
        assert(after[1]==.25f && before[1]==256*(snow?23:39)-.25f);
        assert(flow.sway>=0 && flow.sway<6.284);
    }
    puts("PASS continuous precipitation across animation clock and lattice wraps");
    puts("PASS precipitation drift, pause, reversal and weather reset");
    puts("PASS rain ripple projection, camera rotation, tilt and degenerate view");
    puts("PASS weather contacts, snow compression lifetime, teleport rejection and reset");
    puts("PASS withdrawal, covering burst, friendly obstruction, pause and recovery");
    puts("PASS four firing sectors, simultaneous advances, planning budget, target motion, persuasion and reset");
}
