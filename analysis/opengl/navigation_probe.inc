// SPDX-License-Identifier: GPL-2.0-or-later
// Hidden London drill. Use the four player rigs and a virtual focal point.
// The native collision solver is used for every movement, including detours.
static NavPoint drill_focus;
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
    static int ids[]={28,14,47,49};
    if(frames<50 || frames>226 || (frames&1))return;
    if(frames==50){
        NavPoint centre={0};
        for(int i=0;i<4;i++){
            struct Thing *t=things+ids[i];
            if(t->Type!=TT_PERSON || !(t->Flag&TngF_PlayerAgent))return;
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
                stepped[ids[i]]=env_tick;
                tactical_displace(t,dx,dz);
            }
        }
        if(frames==226)fprintf(stderr,"GL formation actor=%d sector=%d travel=%d remaining=%d prints=%u\n",
            ids[i],r->sector,(int)nav_dist(nav_pos(t),start[i]),(int)nav_dist(nav_pos(t),r->goal),shoe_cursor);
    }
}
