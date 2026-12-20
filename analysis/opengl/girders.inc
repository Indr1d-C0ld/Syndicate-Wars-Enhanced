// SPDX-License-Identifier: GPL-2.0-or-later
// A girder runs across the middle of each exposed bay. The two end
// brackets survive. A nearby burst can dislodge the central splice once.
static struct {int spans,failed,falling,volumes;} collapse_stats;
static float ease_break(float t){
    t=SDL_clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}
static void check_splice(FloorBay *q){
    if(q->failed)return;
    for(int j=0;j<64;j++){
        Pulse e=pulses[j];
        if(e.kind!=BURST_FX || !e.life || render_anim_turn-e.birth>=(Uint32)e.life ||
           (Sint32)(e.birth-q->start)<0)continue;
        float dx=e.x-q->site.x,dz=e.z-q->site.z,dy=e.y-q->site.y-.5f*q->height;
        if(dx*dx+dz*dz+dy*dy>420.f*420.f)continue;
        if(!q->failed || (Sint32)(e.birth-q->failed)<0)q->failed=e.birth;
    }
    if(q->internal && (Sint32)(render_anim_turn-q->internal)>=0 &&
       (!q->failed || (Sint32)(q->internal-q->failed)<0))q->failed=q->internal;
}
static PanelPoint beam_node(const FloorBay *q,float x,float sag,float out){
    return (PanelPoint){q->site.x+x*q->width*q->ux+q->nx*out,
        q->site.y+q->height*(.5f-sag),q->site.z+x*q->width*q->uz+q->nz*out};
}
static void girder_line(PanelPoint a,PanelPoint b,float heat){
    struct ShEnginePoint p=project_piece(a),r=project_piece(b);
    float dx=r.X-p.X,dy=r.Y-p.Y,len=hypotf(dx,dy);
    if(len<1 || fx_count>=780)return;
    float w=SDL_max(1.1f,overall_scale*.0046f);
    fx_depth=SDL_clamp(128+(p.Depth+r.Depth)/96-2,2,254);
    mote((p.X+r.X)*.5f,(p.Y+r.Y)*.5f,len*.5f+.45f,w,23,atan2f(dy,dx),heat,0x625751,1);
}
// Project a wind-advected ellipsoid. Shader integrates density through its depth.
static void concrete_cloud(PanelPoint p,float t,unsigned seed,int kind,float heat){
    if(t<=0 || t>=1 || fx_count>=800 || collapse_stats.volumes>=32)return;
    float wet=wet_street()?.63f:1.f;
    float swell=sqrtf(t);
    PanelPoint wind=wind_heading(render_anim_turn/256);
    float drift=t*t*wet*225;
    p.x+=wind.x*drift;p.z+=wind.z*drift;
    p.y+=16+90*t;
    struct ShEnginePoint c=project_piece(p);
    fx_depth=SDL_clamp(128+c.Depth/48-2,2,254);
    float size=overall_scale*(.042f+.158f*swell);
    float opacity=.60f*wet*(kind==W_STONE?.98f:kind==W_METAL?.53f:.7f);
    int before=fx_count;
    mote(c.X,c.Y,size,size*(.32f+.22f*t),22,0,seed%71+1.6f*t,
         heat>.2f?0xe7ae79:0xbdae9d,opacity*ease_break(t*12)*(1-t*t));
    collapse_stats.volumes+=fx_count>before;
}
static void girder(const FloorBay *q,float age){
    if(age< -8 || fx_count>=780)return;
    float bend=ease_break((age+8)/12);
    float lag=5+(q->seed%5)+(q->kind==W_METAL?4:0);
    float t=q->failed?(Sint32)(render_anim_turn-q->failed)/256.f-lag:-100.f;
    float snap=ease_break((t+4)/4);
    float sag=(.09f+.008f*((q->seed>>3)&3))*bend+.036f*snap,heat=0;
    for(int j=0;j<blast_count;j++){
        PanelPoint p=blast_sites[j].pos;
        float d=hypotf(q->site.x-p.x,q->site.z-p.z);
        heat=SDL_max(heat,blast_sites[j].intensity*SDL_max(0.f,1-d/440));
    }
    collapse_stats.spans++;
    float release=ease_break(t/7);
    for(int side=-1;side<=1;side+=2){
        float drop=release*((side==1)==(q->seed&1)?.092f:.021f);
        PanelPoint anchor=beam_node(q,side,0,9);
        PanelPoint knee=beam_node(q,side*(.66f+.04f*side),sag*.38f,13+17*bend);
        PanelPoint lip=beam_node(q,side*(.4f+.09f*release),sag+drop,16+30*bend);
        girder_line(anchor,knee,heat);
        girder_line(knee,lip,heat);
    }
    float u=SDL_clamp(t/16,0.f,1.f),turn=u*(q->seed&1?3.48f:-3.48f);
    float out=16+30*bend+u*q->run*.9f;
    PanelPoint p=beam_node(q,0,sag,out);
    float floor=ground_height(p.x,p.z)+12;
    float bounce=SDL_clamp((t-16)/6,0.f,1.f);
    p.y+=(floor-p.y)*u*u+60*bounce*(1-bounce);
    // Tilt the rotation plane toward the ground as the splice lands.
    float x=.4f*q->width*cosf(turn),r=.4f*q->width*sinf(turn);
    float y=r*cosf(u*1.5707963f),z=r*sinf(u*1.5707963f);
    PanelPoint a={p.x-x*q->ux-z*q->nx,p.y-y,p.z-x*q->uz-z*q->nz},b={p.x+x*q->ux+z*q->nx,p.y+y,p.z+x*q->uz+z*q->nz};
    girder_line(a,b,heat);
    if(t<0)return;
    collapse_stats.failed++;
    collapse_stats.falling+=t<22;
    if(t<16)cast_flash_shadow(p,q->width*.32f,7);
    for(int j=0;j<7 && fx_count<750;j++){
        unsigned h=mix_citizen(q->seed+43*j);
        float v=(t-j*.42f)/(11+(h%8));
        if(v<0 || v>=1)continue;
        float dx=((int)(h&255)-128)/165.f;
        PanelPoint chip=beam_node(q,dx*(.55f+v),.17f+.33f*v*v,44+v*(h%174));
        struct ShEnginePoint c=project_piece(chip);
        fx_depth=SDL_clamp(128+c.Depth/48-2,2,254);
        float r=overall_scale*.006f;
        mote(c.X,c.Y,r,r*.49f,3,dx+8*v,0,j%2?0xa48970:0x564038,1-v*v);
    }
    concrete_cloud(p,(t-16)/39,q->seed,W_STONE,heat);
}
