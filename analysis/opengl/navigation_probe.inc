// SPDX-License-Identifier: GPL-2.0-or-later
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
static void stage_navigation(void){
    static Route demo[4];
    static NavPoint start[4];
    static int moves[4],unsafe[4],slowed[4],mismatches[4];
    static int ids[]={28,14,47,49};
    if(frames<50 || frames>226 || (frames&1))return;
    if(frames==50){
        check_route_corners();
        if(verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_GUIDE_TEST")){
            guide_demo=demo;guide_ids=ids;
            guide_squad_demo=!strcmp(getenv("SWFX_GUIDE_TEST"),"squad") || !strcmp(getenv("SWFX_GUIDE_TEST"),"rubble");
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
        // A new rubble patch after planning, only in the hidden drill.
        if(guide_demo && !strcmp(getenv("SWFX_GUIDE_TEST"),"rubble")){
            GuideMark marks[GUIDE_LIMIT];
            if(guide_marks(demo+3,start[3],marks)>4){
                int k=city_index(marks[4].pos.x,marks[4].pos.z);
                if(k)street[k].rubble=env_tick;
            }
        }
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
