// SPDX-License-Identifier: GPL-2.0-or-later
// Temporarily obstruct the same London street before the fire drill.
// Work on copied walkers and restore both obstacle slots before returning.
static void test_debris_detours(int k){
    int x=(k%128)*256+128,z=(k/128)*256+128,y=ground_height(x,z);
    int tried=0,passed=0,changed=0,errors=0,opposite=0;
    Wreck saved=wrecks[0];
    StreetFall fall=street_falls[0];
    city_stats.groups++;fallout.solid++;
    for(int dx=-256;dx<=256;dx+=256)for(int dz=-256;dz<=256;dz+=256){
        if(!dx && !dz)continue;
        struct Thing t={.Type=TT_PERSON,.Radius=80,.X=(x-dx)*256,.Z=(z-dz)*256};
        t.U.UPerson.GotoX=x+dx;t.U.UPerson.GotoZ=z+dz;
        NavPoint start=nav_pos(&t);
        if(!nav_safe(start) || !nav_safe(ordered_point(&t)))continue;
        tried++;
        street_falls[0]=(StreetFall){0};
        wrecks[0]=(Wreck){.born=env_tick-1,.count=1,.chip={{x,z,y,2}}};
        errors+=ordered_debris(&t,0);
        wrecks[0].chip[0].due=1;
        Route first={.prior=start};
        if(!ordered_debris(&t,0)){errors++;continue;}
        if(!plan_point_route(&t,&first,1,0))continue;
        passed++;
        errors+=first.next<2 || debris_ahead(&t,&first) || nav_dist(first.goal,ordered_point(&t))>0;
        if(first.next<2)continue;
        Route other=first;
        RouteAvoid left,right;
        if(!route_exclusion(&t,&first,&left) || !left.side || left.centre.x!=x || left.centre.z!=z)errors++;
        else if(alternate_path(&t,&other)==ROUTE_FLANK){
            opposite++;
            errors+=!route_exclusion(&t,&other,&right) || right.side!=-left.side ||
                    debris_ahead(&t,&other) || nav_dist(other.goal,first.goal)>0;
        }else errors+=memcmp(&other,&first,sizeof first)!=0;
        NavPoint p=first.path[1];
        street_falls[0]=(StreetFall){.solid=1,.radius=24,.rest=env_tick,
            .stop={p.x,ground_height(p.x,p.z),p.z}};
        if(!debris_ahead(&t,&first)){errors++;continue;}
        Route second={.prior=start};
        if(!plan_point_route(&t,&second,ordered_debris(&t,0),0))continue;
        changed++;
        errors+=debris_ahead(&t,&second) || nav_dist(first.goal,second.goal)>0;
    }
    wrecks[0]=saved;street_falls[0]=fall;
    city_stats.groups--;fallout.solid--;
    fprintf(stderr,"GL debris flanks tried=%d opposite=%d mismatches=%d\n",passed,opposite,errors);
    fprintf(stderr,"GL debris detours attempted=%d routed=%d rerouted=%d mismatches=%d\n",
            tried,passed,changed,errors);
}
// The hidden city scene already lights one street at turn 8. Plan across
// that patch from the eight neighbouring cells without issuing a real order.
static Route test_detours[8];
static void test_fire_detours(int k){
    int x=(k%128)*256+128,z=(k/128)*256+128;
    int attempted=0,passed=0,legs=0,errors=0,alternates=0,invalid=0;
    memset(test_detours,0,sizeof test_detours);
    for(int dx=-256;dx<=256;dx+=256)for(int dz=-256;dz<=256;dz+=256){
        if(!dx && !dz)continue;
        struct Thing t={.Type=TT_PERSON,.Radius=80,.X=(x-dx)*256,.Z=(z-dz)*256};
        t.U.UPerson.GotoX=x+dx;t.U.UPerson.GotoZ=z+dz;
        NavPoint from=nav_pos(&t);
        if(!nav_safe(from) || !nav_safe(ordered_point(&t)))continue;
        attempted++;
        int fire=ordered_fire(&t);
        if(fire!=k){errors++;continue;}
        Route r={.prior=from};
        if(!plan_point_route(&t,&r,fire,0))continue;
        if(r.portal || r.count<2)errors++;
        for(int i=r.next-1;i>=0;i--){
            int via;
            if(nav_edge(&t,from,r.path[i],&via)<0)errors++;
            from=r.path[i];legs++;
        }
        if(nav_dist(from,ordered_point(&t))>0)errors++;
        test_detours[passed++]=r;
        Route other=r;
        RouteAvoid first,second;
        if(!route_exclusion(&t,&r,&first)){invalid++;continue;}
        if(!alternate_path(&t,&other)){
            invalid+=memcmp(&other,&r,sizeof r)!=0;
            continue;
        }
        alternates++;
        if(!route_exclusion(&t,&other,&second) || first.side!=-second.side ||
           first.along_z!=second.along_z || nav_dist(other.goal,r.goal)>0)invalid++;
        from=nav_pos(&t);
        for(int i=other.next-1;i>=0;i--){
            int via;
            if(nav_edge(&t,from,other.path[i],&via)<0)invalid++;
            from=other.path[i];
        }
        if(nav_dist(from,r.goal)>0)invalid++;
    }
    fprintf(stderr,"GL alternate routes tried=%d opposite=%d mismatches=%d\n",passed,alternates,invalid);
    fprintf(stderr,"GL fire detours attempted=%d routed=%d legs=%d mismatches=%d\n",attempted,passed,legs,errors);
}
// Compare the original itineraries against the real first spread at tick
// 20. Simulated walkers have not moved. Never write into the live routes.
static void test_fire_spread_routes(void){
    int clear=0,unsafe=0,changed=0,rerouted=0,errors=0;
    for(int j=0;j<8;j++){
        const Route *old=test_detours+j;
        if(!old->next)continue;
        NavPoint from=old->prior;
        int fire=fire_ahead(from,old);
        if(!nav_safe(old->goal)){unsafe++;errors+=!fire;continue;}
        if(!fire){clear++;continue;}
        changed++;
        errors+=street[fire].fire!=env_tick;
        struct Thing t={.Type=TT_PERSON,.Radius=80,.X=from.x*256,.Z=from.z*256};
        t.U.UPerson.GotoX=old->goal.x;t.U.UPerson.GotoZ=old->goal.z;
        Route fresh={.prior=from};
        if(!plan_point_route(&t,&fresh,ordered_fire(&t),0))continue;
        for(int i=fresh.next-1;i>=0;i--){
            int via;
            errors+=nav_edge(&t,from,fresh.path[i],&via)<0;
            from=fresh.path[i];
        }
        errors+=nav_dist(from,old->goal)>0 || fire_ahead(old->prior,&fresh);
        rerouted++;
    }
    fprintf(stderr,"GL fire spread tick=%u clear=%d unsafe_goals=%d affected=%d rerouted=%d mismatches=%d\n",
        env_tick,clear,unsafe,changed,rerouted,errors);
}

// Hidden London drill. Use the four player rigs and a virtual focal point.
// The native collision solver is used for every movement, including detours.
static NavPoint drill_focus;
// Exercise the tile test alone on the live London grid. Each crossing
// clips one known side tile for a single world unit along X. No map edits.
static void check_route_corners(void){
    int clear=0,blocked=0,errors=0;
    for(int z=512;z<32512;z+=256)for(int x=512;x<32512;x+=256)
        for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
            NavPoint a={x-sx*87,z-sz*88},b={x+sx*105,z+sz*104};
            if(!nav_safe(a) || !nav_safe(b))continue;
            int open=street_walkable(city_index(x+sx,z-sz));
            if(open)clear++;else blocked++;
            errors+=nav_cells_clear(a,b)!=open;
            errors+=nav_cells_clear(b,a)!=open;
            a=(NavPoint){x-sx*96,z-sz*96};
            b=(NavPoint){x+sx*96,z+sz*96};
            errors+=!nav_cells_clear(a,b);
        }
    fprintf(stderr,"GL route corners clear=%d blocked=%d mismatches=%d\n",clear,blocked,errors);
}
static void draw_drill(void){
    if(brace_test!=3 || !getenv("SWFX_NAV_TEST") || !drill_focus.x)return;
    float x=drill_focus.x,z=drill_focus.z,y=ground_height(x,z)+3;
    float pulse=.5f+.5f*sinf(frames*.15f);
    for(int k=0;k<36;k++){
        if(k%9==8)continue;
        float a=k*.174533f+frames*.012f,rad=79+3*pulse;
        struct ShEnginePoint p=project_piece((PanelPoint){x+rad*cosf(a),y,z+rad*sinf(a)});
        struct ShEnginePoint q=project_piece((PanelPoint){x+rad*cosf(a+.154f),y,z+rad*sinf(a+.154f)});
        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        float w=hypotf(q.X-p.X,q.Y-p.Y)*.5f;
        mote((p.X+q.X)*.5f,(p.Y+q.Y)*.5f,w+1,2.4f,12,atan2f(q.Y-p.Y,q.X-p.X),0,
             k%9<2?0xffefb7:0xff782e,.62f+.34f*pulse);
    }
    struct ShEnginePoint p=project_piece((PanelPoint){x,y,z});
    mote(p.X,p.Y,14,9,1,0,0,0xff6821,.6f+.35f*pulse);
    fx_depth=0;
}
// A redisplay can reuse the previous terrain pass. Report the batch
// actually sent to the GPU, even if the current pass skipped preparation.
static void report_guide(void){
    if(!guide_demo || (frames!=60 && frames!=120 && frames!=180))return;
    if(sketch_demo.sketch.next && frames<=120){
        RouteReport view=preview_timing(&sketch_demo);
        fprintf(stderr,"GL preview-time frame=%d initial=%d current=%d revised=%d\n",
            frames,sketch_demo.report.time_pct,view.time_pct,view.revised);
        fprintf(stderr,"GL preview-rubble frame=%d current=%d alternative=%d\n",
            frames,view.rough_before,view.rough_after);
    }
    if(guide_squad_demo){
        if(frames==60){
            for(int i=0;i<4;i++)fprintf(stderr,"GL guide slot=%d actor=%d\n",i+1,guide_probe.actor[i]);
            if(guide_cluster_demo)
                fprintf(stderr,"GL guide layout mask=%x radius=%d overlaps=%d remaining=%d\n",
                    guide_probe.visible,guide_probe.radius,guide_probe.pairs,guide_probe.overlap);
        }
        fprintf(stderr,"GL squad guide frame=%d routes=%x badges=%x marks=%d\n",
            frames,guide_probe.mask,guide_probe.visible,guide_count);
    }
    fprintf(stderr,"GL rubble approach frame=%d arrows=%d\n",frames,guide_probe.approach);
    fprintf(stderr,"GL rubble guide frame=%d warnings=%d\n",frames,guide_probe.rough);
}
// Turn each virtual approach into a point order briefly in the hidden
// drill. Restore the actor, route and HUD before the movement test runs.
static void check_squad_keys(const Route demo[4],const int ids[4]){
    int saved_mode=guide_enabled,saved_focus=guide_focus,saved_surface=guide_surface,mask=0,errors=0;
    unsigned held=guide_digits,turn=nav_turn;
    u32 direct=players[local_player_no].DirectControl[0];
    int cursor=nav_cursor;
    guide_enabled=GUIDE_SQUAD;
    Route old[4];
    struct Thing saved[4];
    RouteReceipt receipts[4];
    memcpy(receipts,guide_reports,sizeof receipts);
    memset(guide_reports,0,sizeof guide_reports);
    for(int i=0;i<4;i++){
        struct Thing *t=things+ids[i];
        Route *r=routes+ids[i];
        old[i]=*r;saved[i]=*t;
        if(career_slot(t)<0 || !demo[i].next){errors++;continue;}
        *r=demo[i];r->target=0;r->until=env_tick+150;
        r->uid=t->U.UPerson.UniqueID;r->group=t->U.UPerson.EffectiveGroup;
        t->State=PerSt_GOTO_POINT;
        t->U.UPerson.GotoX=lrintf(r->path[0].x);t->U.UPerson.GotoZ=lrintf(r->path[0].z);
        r->goal=ordered_point(t);
    }
    SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_9,.mod=KMOD_LCTRL|KMOD_RSHIFT}};
    int preview=0,speed=0;
    // Exercise the real key handler against each HUD slot. Duplicate
    // the drill path as a valid sketch for this input-only check.
    int targeted=0,ties=0,flanks=0,ignored=0;
    int terrain=0,clean=0;
    for(int i=0;i<4;i++){
        struct Thing *t=things+ids[i];
        int a=career_slot(t);
        if(a<0)continue;
        Route *r=routes+ids[i];
        Route candidate=*r;
        candidate.prior=nav_pos(t);
        RouteReceipt *note=guide_reports+a;
        *note=(RouteReceipt){.route=r,.uid=r->uid,.until=r->until,.goal=r->goal,
                            .report={.state=ROUTE_PREVIEW_FLANK,.tick=env_tick}};
        preview_paths(note,r,&candidate);
        guide_focus=0;
        key.keysym.sym=i%2?SDLK_KP_8:SDLK_8;
        if(!guide_key(&key) || guide_focus!=a+1)errors++;
        guide_surface=0;
        key.keysym.sym=SDLK_r;
        RouteReport surface;
        if(guide_key(&key) && guide_surface && guide_focus==a+1 && guide_report(a,&surface) &&
           surface.rough_before==surface.rough_after && !r->alternative)terrain|=1<<a;
        else errors++;
        key.keysym.sym=SDLK_m;
        if(!guide_key(&key) || guide_focus || !has_sketch(a))errors++;
        key.keysym.sym=SDLK_8;
        if(!guide_key(&key) || guide_focus!=a+1)errors++;
        RouteReceipt restore=*note;
        key.keysym.sym=i%2?SDLK_KP_PLUS:SDLK_PLUS;
        if(guide_key(&key) && !guide_focus && r->alternative==REQUEST_CLEANER &&
           guide_report(a,&surface) && surface.state==ROUTE_QUEUED && surface.request==REQUEST_CLEANER)clean|=1<<a;
        else errors++;
        r->alternative=0;
        *note=restore;
        key.keysym.sym=SDLK_8;
        if(!guide_key(&key) || guide_focus!=a+1)errors++;
        // Two identical paths cannot save time. Clear the frame without
        // removing the estimate or issuing a movement request.
        key.keysym.sym=i%2?SDLK_KP_6:SDLK_6;
        if(guide_key(&key) && !guide_focus && !r->alternative && has_sketch(a))ties|=1<<a;
        else errors++;
        key.keysym.sym=i%2?SDLK_KP_8:SDLK_8;
        if(!guide_key(&key) || guide_focus!=a+1)errors++;
        key.keysym.sym=i%2?SDLK_KP_5:SDLK_5;
        if(guide_key(&key) && !guide_focus && !r->alternative && has_sketch(a))flanks|=1<<a;
        else errors++;
        key.keysym.sym=i%2?SDLK_KP_8:SDLK_8;
        if(!guide_key(&key) || guide_focus!=a+1)errors++;
        key.keysym.sym=i%2?SDLK_KP_MINUS:SDLK_MINUS;
        if(guide_key(&key) && guide_focus==a+1 && !r->alternative && has_sketch(a))ignored|=1<<a;
        else errors++;
        key.keysym.sym=i%2?SDLK_KP_7:SDLK_7;
        if(guide_key(&key) && !guide_focus && r->alternative==REQUEST_FASTER)targeted|=1<<a;
        else errors++;
        for(int j=0;j<4;j++)if(i!=j && routes[ids[j]].alternative)errors++;
        r->alternative=0;
        *note=(RouteReceipt){0};
    }
    fprintf(stderr,"GL squad terrain mask=%x cleaner=%x mismatches=%d\n",terrain,clean,errors);
    fprintf(stderr,"GL squad split ignored=%x mismatches=%d\n",ignored,errors);
    fprintf(stderr,"GL squad traffic flanks=%x mismatches=%d\n",flanks,errors);
    fprintf(stderr,"GL squad savings ties=%x mismatches=%d\n",ties,errors);
    fprintf(stderr,"GL squad targeted mask=%x mismatches=%d\n",targeted,errors);
    key.keysym.sym=SDLK_9;
    if(!guide_key(&key))errors++;
    for(int i=0;i<4;i++){
        int a=career_slot(things+ids[i]);
        RouteReport note;
        if(a>=0 && routes[ids[i]].alternative==REQUEST_PREVIEW &&
           guide_report(a,&note) && note.state==ROUTE_QUEUED && note.request==REQUEST_PREVIEW)preview|=1<<a;
        else errors++;
    }
    fprintf(stderr,"GL squad preview mask=%x mismatches=%d\n",preview,errors);
    key.keysym.sym=SDLK_0;
    if(!guide_key(&key))errors++;
    for(int i=0;i<4;i++){
        struct Thing *t=things+ids[i];
        Route *r=routes+ids[i];
        int a=career_slot(t);
        if(a<0)continue;
        RouteReport note;
        if(r->alternative==REQUEST_FASTER && guide_report(a,&note) &&
           note.state==ROUTE_QUEUED && note.request==REQUEST_FASTER)speed|=1<<a;
        else errors++;
        key.keysym.sym=SDLK_1+a;
        if(guide_key(&key) && r->alternative==REQUEST_OTHER && guide_report(a,&note) &&
           note.state==ROUTE_QUEUED && note.request==REQUEST_OTHER && !nav_dist(ordered_point(t),r->goal))mask|=1<<a;
        else errors++;
    }
    int cancelled=0;
    key.keysym.sym=SDLK_BACKSPACE;
    if(!guide_key(&key))errors++;
    for(int i=0;i<4;i++){
        struct Thing *t=things+ids[i];
        Route *r=routes+ids[i];
        int a=career_slot(t);
        RouteReport note;
        if(a>=0 && !r->alternative && guide_report(a,&note) && note.state==ROUTE_CANCELLED &&
           r->next==demo[i].next && !nav_dist(ordered_point(t),r->goal))cancelled|=1<<a;
        else errors++;
    }
    fprintf(stderr,"GL squad cancelled mask=%x mismatches=%d\n",cancelled,errors);
    for(int i=0;i<4;i++){things[ids[i]]=saved[i];routes[ids[i]]=old[i];}
    memcpy(guide_reports,receipts,sizeof receipts);
    fprintf(stderr,"GL squad speed mask=%x manual=%x mismatches=%d\n",speed,mask,errors);
    guide_enabled=saved_mode;guide_focus=saved_focus;guide_surface=saved_surface;guide_digits=held;
    fprintf(stderr,"GL squad requests mask=%x control_changed=%d planner_changed=%d mismatches=%d\n",
        mask,players[local_player_no].DirectControl[0]!=direct,turn!=nav_turn || cursor!=nav_cursor,errors);
}
static void stage_navigation(void){
    static Route demo[4];
    static int preview_patch;
    static NavPoint start[4];
    static int moves[4],unsafe[4],slowed[4],mismatches[4];
    static int ids[]={28,14,47,49};
    if(frames<50 || frames>226 || (frames&1))return;
    if(frames==50){
        check_route_corners();
        if(verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_GUIDE_TEST")){
            guide_demo=demo;guide_ids=ids;
            const char *mode=getenv("SWFX_GUIDE_TEST");
            guide_cluster_demo=!strcmp(mode,"cluster");
            const char *edges=getenv("SWFX_GUIDE_EDGES");
            guide_edges_demo=guide_cluster_demo && edges?(!strcmp(edges,"radar")?2:1):0;
            guide_dense_demo=!strcmp(mode,"squad-dense") || !strcmp(mode,"squad-dense-preview");
            guide_squad_demo=guide_dense_demo || guide_cluster_demo || !strcmp(mode,"squad") || !strcmp(mode,"rubble") ||
                             !strcmp(mode,"squad-preview");
        }
        NavPoint centre={0};
        for(int i=0;i<4;i++){
            struct Thing *t=things+ids[i];
            if(t->Type!=TT_PERSON || !(t->Flag&TngF_PlayerAgent))return;
            moves[i]=unsafe[i]=slowed[i]=mismatches[i]=0;
            start[i]=nav_pos(t);
            centre.x+=start[i].x*.25f;centre.z+=start[i].z*.25f;
        }
        centre.x-=550;centre.z+=85;drill_focus=centre;
        // Match each rig to the nearest unoccupied approach.
        int used=0;
        for(int i=0;i<4;i++){
            int slot=-1;
            float best=1e9f;
            NavPoint goal=centre;
            for(int j=0;j<4;j++)if(!(used&(1<<j))){
                NavPoint q=sector_point(centre,(NavPoint){centre.x+500,centre.z},j,0);
                float d=nav_dist(start[i],q);
                if(d<best){best=d;slot=j;goal=q;}
            }
            used|=1<<slot;
            Route *r=demo+i;
            *r=(Route){.target=1,.sector=slot,.focus=centre,.prior=start[i]};
            plan_path(things+ids[i],goal,r,0);
            fprintf(stderr,"GL approach actor=%d sector=%d start=%.0f,%.0f end=%.0f,%.0f steps=%d\n",
                    ids[i],slot,start[i].x,start[i].z,goal.x,goal.z,r->count);
        }
        if(guide_squad_demo && local_player_no<PLAYERS_LIMIT)check_squad_keys(demo,ids);
        // Plot a second approach around the same sector centre. Keep the
        // four real drill paths untouched and release the overlay at 120.
        sketch_demo=(RouteReceipt){0};
        int rough=guide_demo && (!strcmp(getenv("SWFX_GUIDE_TEST"),"preview-rubble") ||
                              !strcmp(getenv("SWFX_GUIDE_TEST"),"squad-preview") ||
                              !strcmp(getenv("SWFX_GUIDE_TEST"),"squad-dense-preview"));
        if(rough || (guide_demo && !strcmp(getenv("SWFX_GUIDE_TEST"),"preview"))){
            NavPoint here=start[3];
            RouteAvoid avoid={.centre=centre};
            for(int j=demo[3].next-1;j>=0;j--){
                avoid.side=crossing_side(&avoid,here,demo[3].path[j]);
                if(avoid.side)break;
                here=demo[3].path[j];
            }
            Route candidate={.prior=start[3],.focus=centre,.sector=demo[3].sector};
            if(avoid.side && search_path(things+ids[3],demo[3].goal,&candidate,0,&avoid)){
                preview_paths(&sketch_demo,demo+3,&candidate);
                sketch_demo.report.time_pct=preview_timing(&sketch_demo).time_pct;
            }
            // Change the road under the preview after the search.
            GuideMark marks[GUIDE_LIMIT];
            if(rough && guide_marks(&sketch_demo.sketch,start[3],marks)>8){
                int k=city_index(marks[8].pos.x,marks[8].pos.z);
                if(k && !street[k].rubble){
                    preview_patch=k;
                    street[k].rubble=env_tick;
                }
            }
        }
        // A new rubble patch after planning, only in the hidden drill.
        if(guide_demo && !strcmp(getenv("SWFX_GUIDE_TEST"),"rubble")){
            GuideMark marks[GUIDE_LIMIT];
            if(guide_marks(demo+3,start[3],marks)>4){
                int k=city_index(marks[4].pos.x,marks[4].pos.z);
                if(k)street[k].rubble=env_tick;
            }
        }
    }
    if(frames==100 && preview_patch){
        street[preview_patch].rubble=0;
        preview_patch=0;
    }
    for(int i=0;i<4;i++){
        struct Thing *t=things+ids[i];
        Route *r=demo+i;
        if(!r->count || t->Type!=TT_PERSON || !(t->Flag&TngF_PlayerAgent))continue;
        face_sector(t,r->focus);
        if(frames>=54+(3-i)*6 && r->next){
            int dx=0,dz=0;
            route_step(t,r,&dx,&dz,1);
            if(dx || dz){
                NavPoint before=nav_pos(t);
                stepped[ids[i]]=env_tick;
                int vx=dx,vz=dz;
                street_stride(t,&dx,&dz);
                if(guide_rubble(before)){
                    slowed[i]++;
                    mismatches[i]+=dx!=vx*3/4 || dz!=vz*3/4;
                }
                tactical_displace(t,dx,dz);
                NavPoint after=nav_pos(t);
                if(after.x!=before.x || after.z!=before.z){
                    moves[i]++;
                    unsafe[i]+=!nav_cells_clear(before,after);
                }
            }
        }
        if(frames==226)fprintf(stderr,"GL route actor=%d moves=%d unsafe=%d pending=%d\n",
            ids[i],moves[i],unsafe[i],r->next);
        if(frames==226 && guide_demo)fprintf(stderr,"GL street stride actor=%d slowed=%d mismatches=%d\n",
            ids[i],slowed[i],mismatches[i]);
        if(frames==226)fprintf(stderr,"GL formation actor=%d sector=%d travel=%d remaining=%d prints=%u\n",
            ids[i],r->sector,(int)nav_dist(nav_pos(t),start[i]),(int)nav_dist(nav_pos(t),r->goal),shoe_cursor);
    }
}
