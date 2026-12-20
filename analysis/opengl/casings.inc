// SPDX-License-Identifier: GPL-2.0-or-later
// Spent cases and wisps outlive the firing sprite. Store launch points in
// map coordinates so panning, zoom and further steps do not drag the trail.
#include "ballistics.inc"
typedef struct {
    PanelPoint port,tip,wind;
    Uint32 birth,seed;
    int id,uid,weapon;
    float floor,vx,vz,scale;
    Uint32 gesture;
} Discharge;
static Discharge rounds[96];
static unsigned round_cursor;
static struct {int shots,air,bounce,rest,smoke,late,hit;} spent;
static int brass_weapon(int w){
    return w==WEP_UZI || w==WEP_MINIGUN || w==WEP_LONGRANGE;
}
// Invert a local projection at receiver height. The engine is nearly
// orthographic here. Correct the small perspective residual once.
static PanelPoint launch_point(PanelPoint p,float x,float y){
    for(int pass=0;pass<2;pass++){
        struct ShEnginePoint a=project_piece(p);
        PanelPoint q=p;q.x+=256;
        struct ShEnginePoint b=project_piece(q);
        q=p;q.z+=256;
        struct ShEnginePoint c=project_piece(q);
        float dx=b.X-a.X,dy=b.Y-a.Y,ex=c.X-a.X,ey=c.Y-a.Y,det=dx*ey-dy*ex;
        if(fabsf(det)<1)break;
        p.x+=SDL_clamp(256*((x-a.X)*ey-(y-a.Y)*ex)/det,-384.f,384.f);
        p.z+=SDL_clamp(256*((y-a.Y)*dx-(x-a.X)*dy)/det,-384.f,384.f);
    }
    return p;
}
#include "magazines.inc"
#include "postfire.inc"
static void discharge(const GunDraw *g){
    if(!brass_weapon(g->weapon) || !things)return;
    for(int i=0;i<96;i++)if(rounds[i].birth==render_anim_turn && rounds[i].uid==g->uid &&
        rounds[i].id==g->id)return;
    struct Thing *t=things+g->id;
    if(t->Type!=TT_PERSON || g->uid!=t->U.UPerson.UniqueID)return;
    unsigned seed=mix_citizen(g->uid+render_anim_turn*37u);
    PanelPoint base={t->X>>8,t->Y>>5,t->Z>>8};
    PanelPoint above=base;above.y+=256;
    struct ShEnginePoint a=project_piece(base),b=project_piece(above);
    float unit=g->size/SDL_max(1.f,a.Y-b.Y)*256.f;
    float height=SDL_clamp(unit*.51f,48.f,350.f);
    above.y=base.y+height;
    PanelPoint port=launch_point(above,g->tip.portx,g->tip.porty);
    PanelPoint tip=launch_point(above,g->tip.x,g->tip.y);
    float dx=tip.x-port.x,dz=tip.z-port.z,len=SDL_max(1.f,hypotf(dx,dz));
    float speed=case_profile(g->weapon).speed*(.054f+(seed&31)*.0011f)*height;
    float vx=(-dz-.28f*dx)*speed/len,vz=(dx-.28f*dz)*speed/len;
    float clear=sweep_piece(port,13*vx,13*vz,0,0,g->id);
    PanelPoint wind=wind_heading(env_on && env_tick?env_tick:render_anim_turn/256);
    rounds[round_cursor]=(Discharge){port,tip,wind,render_anim_turn,seed,
        g->id,g->uid,g->weapon,base.y,vx*clear,vz*clear,unit,0};
    round_cursor=(round_cursor+1)%96;
    spent.shots++;
}
static void spent_case(const Discharge *q,float age,float size){
    // Solve the flight to each impact, then reduce horizontal speed and
    // reverse the vertical component. No frame-rate-dependent integration.
    CaseProfile c=case_profile(q->weapon);
    CasePath path=case_path(c,age,q->seed);
    float h=(q->port.y-q->floor)*path.height,travel=path.travel,t=path.time;
    int contacts=path.contacts;
    PanelPoint p={q->port.x+travel*q->vx,q->floor,q->port.z+travel*q->vz};
    p.y=SDL_max(p.y,ground_height(p.x,p.z));
    struct ShEnginePoint shadow=project_piece(p);
    p.y+=h;
    struct ShEnginePoint at=project_piece(p);
    fx_depth=SDL_clamp(128+at.Depth/48-1,2,254);
    float spin=q->seed%71+path.spin;
    float radius=SDL_max(1.7f,size*c.radius);
    float fade=SDL_clamp((76-age)/16,0.f,1.f);
    int before=fx_count;
    mote(shadow.X,shadow.Y+1,radius*1.35f,radius*.58f,29,spin,0,0x14101a,.62f*fade);
    mote(at.X,at.Y,radius*(.77f+.23f*cosf(spin)),SDL_max(.98f,radius*c.width),contacts?30:28,
        spin,spin,contacts==3?0xb88034:c.brass,fade);
    if(contacts && contacts<3 && t<.8f)
        mote(at.X,at.Y,radius*1.6f,radius,2,spin,0,0xffcd6b,.68f*fade);
    if(fx_count>before){
        if(!contacts)spent.air++;else if(contacts==3)spent.rest++;else spent.bounce++;
    }
}
static void barrel_smoke(const Discharge *q,float age,float size){
    CaseProfile c=case_profile(q->weapon);
    float life=c.life;
    float dx=q->tip.x-q->port.x,dz=q->tip.z-q->port.z;
    float len=SDL_max(1.f,hypotf(dx,dz));
    if(age>=life)return;
    for(int i=0;i<7;i++){
        float t=(age-i*.76f)/life;
        if(t<=0)continue;
        float phase=(q->seed%87)+i*.74f;
        float f=q->scale*t;
        // Fast, narrow gas jet, then an expanding plume and a port puff.
        int vent=i>=5;
        PanelPoint p=vent?q->port:q->tip;
        float jet=q->scale*c.jet*(1-expf(-12*t))*(vent?-.22f:1-.14f*i);
        p.x+=jet*dx/len;p.z+=jet*dz/len;
        p.y+=f*(.36f+.045f*i);
        p.x+=f*(q->wind.x*.41f+.093f*sinf(phase+t*8));
        p.z+=f*(q->wind.z*.41f+.087f*cosf(phase+t*7));
        struct ShEnginePoint at=project_piece(p);
        float radius=size*(.036f+.28f*t)*(vent?.66f:1.f);
        fx_depth=SDL_clamp(128+at.Depth/48-2,2,254);
        int before=fx_count;
        mote(at.X,at.Y,radius,radius*1.36f,31,.33f*sinf(phase+t*5),phase+t*2,
            i%2?c.smoke:0xe4ddca,(vent?.39f:.54f)*(1-t)*(1-t));
        if(fx_count>before){spent.smoke++;spent.late+=age>=8;}
    }
}
static void draw_rounds(void){
    if(!combat_on)return;
    for(int i=0;i<gun_count;i++){
        GunDraw *g=guns+i;
        int shot=aim_test?aim_tick()==0:ballistic_test?ballistic_tick(g->slot)==0:handling_test?frames==96:combat_test?(frames>=42 && frames<234 && (frames-42)%24==6):
            (recoil[g->id].turn==render_anim_turn && recoil[g->id].uid==g->uid &&
             recoil[g->id].weapon==g->weapon);
        if(shot)discharge(g);
        release_magazine(g);
        hot_barrel(g);
        if(g->pose>=672 && g->pose<STEP_FIRST)spent.hit++;
    }
    draw_magazines();
    for(int i=0;i<96 && fx_count<834;i++){
        Discharge *q=rounds+(round_cursor+95-i)%96;
        if(!q->birth)continue;
        float age=(render_anim_turn-q->birth)/256.f;
        if(age>=76){q->birth=0;continue;}
        if(fabsf(q->port.x-engn_xc)>9500 || fabsf(q->port.z-engn_zc)>9500)continue;
        PanelPoint high=q->port;high.y+=256;
        struct ShEnginePoint p=project_piece(q->port),a=project_piece(high);
        float size=SDL_max(12.f,(p.Y-a.Y)*q->scale/256.f);
        barrel_smoke(q,age,size);
        spent_case(q,age,size);
    }
    fx_depth=0;
}
