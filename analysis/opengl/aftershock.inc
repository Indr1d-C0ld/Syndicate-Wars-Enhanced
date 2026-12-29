// SPDX-License-Identifier: GPL-2.0-or-later
// Slots follow the lifetimes of the panel, floor and heap rings.
enum {FLOOR_CHIPS=256*2, HEAP_CHIPS=FLOOR_CHIPS+48*12, SCAR_CHIPS=HEAP_CHIPS+32*20};
typedef struct {
    Uint32 born,hit;
    float x,z,dx,dz,flight,height;
} LooseChip;
static LooseChip loose[SCAR_CHIPS+32*13];
static struct {int airborne,landed,fires,spread;Uint32 anchor;} aftermath;
static int kick_chip(LooseChip *c,PanelPoint p,FlashSite wave,unsigned seed,float settled){
    float x=p.x-wave.pos.x,z=p.z-wave.pos.z,y=p.y-wave.pos.y;
    float d=hypotf(x,z),distance=hypotf(d,y*.56f);
    if(distance>=780 || d<1)return 0;
    float age=wave.turns-distance/118.f;
    if(age<0 || age>settled || age>3)return 0;
    Uint32 hit=render_anim_turn-(Uint32)lrintf(age*256);
    if(c->hit && (Sint32)(hit-c->hit)<(int)(c->flight*256))return 0;
    float power=1-distance/780,travel=power*(90+(seed&127));
    c->x=p.x;c->z=p.z;c->hit=hit;
    c->dx=travel*x/d;c->dz=travel*z/d;
    c->height=power*(65+((seed>>9)&127));c->flight=8+power*7;
    return 1;
}
static void loose_chip(int slot,Uint32 born,float settled,PanelPoint p,unsigned seed,float size,int color){
    LooseChip *c=loose+slot;
    if(c->born!=born)*c=(LooseChip){.born=born};
    if(c->hit){p.x=c->x+c->dx;p.z=c->z+c->dz;}
    float ground=ground_height(p.x,p.z)+3;
    p.y=ground;
    for(int j=0;j<blast_count;j++)if(kick_chip(c,p,blast_sites[j],seed,settled)){
        float f=sweep_piece(p,c->dx,c->dz,0,0,-1);
        c->dx*=f;c->dz*=f;
        break;
    }
    float spin=seed%7;
    if(c->hit){
        float u=SDL_min(1.f,(render_anim_turn-c->hit)/(256.f*c->flight));
        p.x=c->x+u*c->dx;p.z=c->z+u*c->dz;
        ground=ground_height(p.x,p.z)+3;
        p.y=ground+4*c->height*u*(1-u);
        settled=(render_anim_turn-c->hit)/256.f-c->flight;
        spin+=u*11;
        if(u<1){
            aftermath.airborne++;
            size*=1+.85f*sinf(3.141593f*u);
            color=(seed&1)?0xf0c191:0x9b8270;
        }else{
            aftermath.landed++;
            aftermath.anchor^=mix_citizen(seed+37u*lrintf(p.x)+13u*lrintf(p.z));
        }
    }
    struct ShEnginePoint pt=project_piece(p);
    int prior=fx_depth;
    fx_depth=SDL_clamp(128+pt.Depth/48-1,2,254);
    int before=fx_count;
    mote(pt.X,pt.Y,size,size*.62f,3,spin,0,color,.94f);
    if(slot>=SCAR_CHIPS && fx_count>before)shard_contact(p,ground,size,settled);
    fx_depth=prior;
}
// Fire travels through fallen contents of adjacent openings. Derive arrival
// from the original impact clock so that returning to a street cannot relight it.
typedef struct {PanelPoint pos;float age,heat;unsigned seed;} FloorFire;
static FloorFire floor_fires[12];
static int floor_fire_count;
static void find_floor_fires(void){
    floor_fire_count=0;aftermath.spread=0;
    for(int i=0;i<48;i++)if(bays[i].width)check_splice(&bays[i]);
    for(int i=0;i<48 && floor_fire_count<12;i++){
        FloorBay *q=bays+i;
        if(!q->width || fabsf(q->site.x-engn_xc)>9500 || fabsf(q->site.z-engn_zc)>9500)continue;
        float age=-1;
        int spread=0;
        for(int j=i-i%3;j<i-i%3+3;j++){
            FloorBay *src=bays+j;
            if(!src->failed || src->start!=q->start || src->owner!=q->owner)continue;
            float dx=q->site.x-src->site.x,dz=q->site.z-src->site.z;
            float distance=hypotf(dx,dz);
            if(distance>q->width*2.35f)continue;
            float delay=21+(src->seed%5)+(src->kind==W_METAL?4:0);
            if(i!=j){
                if(wet_street())continue;
                PanelPoint wind=wind_heading(src->failed/256);
                delay+=28-7*(dx*wind.x+dz*wind.z)/SDL_max(distance,1.f);
            }
            float elapsed=(Sint32)(render_anim_turn-src->failed)/256.f-delay;
            if(elapsed>age){age=elapsed;spread=i!=j;}
        }
        float life=wet_street()?30:69;
        if(age<=0 || age>=life)continue;
        float reach=q->run*.86f;
        float x=q->site.x+reach*q->nx,z=q->site.z+reach*q->nz;
        float heat=ease_break(age/8)*ease_break((life-age)/19);
        floor_fires[floor_fire_count++]=(FloorFire){{x,ground_height(x,z)+36,z},age,heat,q->seed};
        aftermath.spread+=spread;
    }
    aftermath.fires=floor_fire_count;
}
static float fire_glow(PanelPoint p){
    float energy=0;
    for(int j=0;j<floor_fire_count;j++){
        FloorFire f=floor_fires[j];
        float x=p.x-f.pos.x,z=p.z-f.pos.z,y=p.y-f.pos.y;
        energy+=f.heat*SDL_max(0.f,1-(x*x+y*y+z*z)/98000.f)*(.56f+.14f*sinf(f.age*1.7f));
    }
    return SDL_min(1.f,energy);
}
static void residual_heat(PanelPoint pos,float t,unsigned seed){
    if(t<=0 || t>=1 || !optic_program)return;
    PanelPoint wind=wind_heading(render_anim_turn/256);
    pos.x+=wind.x*185*t;pos.z+=wind.z*185*t;pos.y+=90+t*290;
    struct ShEnginePoint p=project_piece(pos);
    float r=overall_scale*(.067f+.085f*t);
    optic(THERMAL,p.X,p.Y,r,r*1.45f,0,seed%137,0,.89f*(1-t*t),SDL_clamp(128+p.Depth/48-1,2,254));
}
static void draw_floor_fires(void){
    for(int j=0;j<vent_count;j++)residual_heat(vents[j].pos,(vents[j].blast-1)/2.5f,vents[j].seed);
    for(int j=0;j<64;j++){
        Pulse e=pulses[j];
        if(e.kind==BURST_FX && e.life && abs(e.x-engn_xc)<9500 && abs(e.z-engn_zc)<9500)
            residual_heat((PanelPoint){e.x,e.y,e.z},((render_anim_turn-e.birth)/(float)e.life-.32f)/.68f,e.seed);
    }
    for(int i=0;i<blast_count;i++){
        FlashSite f=blast_sites[i];
        float radius=475*sqrtf(f.intensity);
        floor_patch(GLOW,f.pos.x,f.pos.z,radius,0,0,radius,.82f*f.intensity);
    }
    for(int i=0;i<floor_fire_count && fx_count<840;i++){
        FloorFire f=floor_fires[i];
        struct ShEnginePoint c=project_piece(f.pos);
        float s=overall_scale*.087f;
        fx_depth=SDL_clamp(128+c.Depth/48-2,2,254);
        floor_patch(GLOW,f.pos.x,f.pos.z,254,0,0,254,f.heat*(.49f+.09f*sinf(f.age*1.7f)));
        radiant(c.X,c.Y,s*1.36f,fx_depth,0xff721d,.72f*f.heat,f.seed%97,1);
        if(surface_lamp_count<8)surface_lamps[surface_lamp_count++]=(SurfaceLamp){f.pos.x,f.pos.y,f.pos.z,105*f.heat,-1};
        for(int k=-2;k<=2;k++){
            float phase=f.age*(.63f+k*.075f)+f.seed%73+k*5;
            float h=s*f.heat*(.57f-.12f*abs(k))*(1+.24f*sinf(phase));
            mote(c.X+k*s*.19f,c.Y-h*.7f,h*.62f,h,16,.22f*sinf(phase)+.28f*wind_x,phase,0xff7416,.96f*f.heat);
            float u=fmodf(f.age*.065f+.21f*(k+2),1.f);
            mote(c.X+k*s*.22f+u*u*wind_x*s,c.Y-u*s*1.6f,1.8f,1,2,phase,0,0xffad39,f.heat*(1-u));
        }
    }
}
