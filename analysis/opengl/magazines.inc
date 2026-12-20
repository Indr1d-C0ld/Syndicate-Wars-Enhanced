// SPDX-License-Identifier: GPL-2.0-or-later
// One ejection per service gesture, even if a draw is repeated or skipped.
static Discharge clips[32];
static unsigned clip_cursor;
static struct {int drop,air,bounce,rest,heat,echo;} residue_stats;
static void release_magazine(const GunDraw *g){
    int offset=g->pose-STEP_FIRST-SERVICE_BASE,release=magazine_release(g->weapon);
    if(release<0 || offset<0 || offset>=9*96 || offset/96!=aim_profile(g->weapon) ||
       offset/8%12<release || !things)return;
    const struct Thing *t=things+g->id;
    if(t->Type!=TT_PERSON || t->U.UPerson.UniqueID!=g->uid)return;
    Uint32 gesture=aim_test==4?(Uint32)(frames-80)/48u:hands[g->id].start;
    for(unsigned i=0;i<32;i++)
        if(clips[i].id==g->id && clips[i].uid==g->uid && clips[i].weapon==g->weapon &&
           clips[i].gesture==gesture)return;
    PanelPoint ground={t->X>>8,t->Y>>5,t->Z>>8},hand=ground;
    hand.y+=256;
    struct ShEnginePoint a=project_piece(ground),b=project_piece(hand);
    float unit=g->size*256.f/SDL_max(1.f,a.Y-b.Y);
    hand.y=ground.y+SDL_clamp(unit*.34f,42.f,270.f);
    // Offset from the breech to the support hand in the orthographic rig.
    float yaw=(offset%8)*.78539816f,k=g->size*4.6f/576.f;
    float x=g->tip.portx+k*(-10*cosf(yaw)+sinf(yaw));
    float y=g->tip.porty+k*(19*.8660254f-.5f*(cosf(yaw)+10*sinf(yaw)));
    hand=launch_point(hand,x,y);
    unsigned seed=mix_citizen(gesture+g->uid*37u);
    float az=t->U.UPerson.Angle*.78539816f-.95f-(seed&31)*.017f;
    float speed=unit*(.033f+.0005f*((seed>>8)&31));
    float vx=cosf(az)*speed,vz=sinf(az)*speed;
    float clear=sweep_piece(hand,10*vx,10*vz,0,0,g->id);
    clips[clip_cursor++%32]=(Discharge){.port=hand,.birth=render_anim_turn,
        .seed=seed,.id=g->id,.uid=g->uid,.weapon=g->weapon,.floor=ground.y,
        .vx=vx*clear,.vz=vz*clear,.scale=unit,.gesture=gesture};
    residue_stats.drop++;
}
static void draw_magazines(void){
    for(int i=0;i<32 && fx_count<866;i++){
        const Discharge *q=clips+i;
        float age=(render_anim_turn-q->birth)/256.f;
        if(!q->id || age>=112 || fabsf(q->port.x-engn_xc)>9500 ||
           fabsf(q->port.z-engn_zc)>9500)continue;
        CaseProfile c=magazine_profile(q->weapon);
        CasePath path=case_path(c,age,q->seed);
        PanelPoint p={q->port.x+q->vx*path.travel,q->floor,q->port.z+q->vz*path.travel};
        p.y=SDL_max(p.y,ground_height(p.x,p.z));
        struct ShEnginePoint ground=project_piece(p);
        p.y+=(q->port.y-q->floor)*path.height;
        struct ShEnginePoint at=project_piece(p);
        p.y+=256;
        float size=SDL_max(3.f,(at.Y-project_piece(p).Y)*q->scale*c.radius/256.f);
        float fade=SDL_min(1.f,(112-age)/20.f),spin=1.48f+path.spin*(q->seed&1?1:-1);
        fx_depth=SDL_clamp(128+at.Depth/48-1,2,254);
        int before=fx_count;
        mote(ground.X,ground.Y,size*1.35f,size*.58f,29,spin,0,0x0b0f18,.83f*fade);
        mote(at.X,at.Y,size,size*c.width*(.78f+.22f*cosf(spin)),path.contacts?39:38,
            spin,spin,c.brass,fade);
        if(fx_count>before){
            if(!path.contacts)residue_stats.air++;
            else if(path.contacts==3)residue_stats.rest++;
            else residue_stats.bounce++;
            if(aim_test==4 && !(frames&1))fprintf(stderr,
                "GL magazine frame=%d id=%d weapon=%d age=%.2f contacts=%d x=%d y=%d\n",
                frames,q->id,q->weapon,age,path.contacts,at.X,at.Y);
        }
    }
    fx_depth=0;
}
