// SPDX-License-Identifier: GPL-2.0-or-later
#include "enginshrapn.h"
// Keep native simulation, shrapnel and list allocation intact. Associate
// sprite chains with the pulse that produced them, including slot reuse.
typedef struct {Uint32 frame,seed;int slot;} FlameLink;
static FlameLink flame_links[PHWOAR_COUNT];
static Uint8 reserved_blast[64];
static int reserved_count,swapped_flames,volume_count,full_bursts;
static void link_flames(struct SimpleThing *t){
    for(int n=0;n<64;n++){
        unsigned slot=(fx_cursor-1u-n)%64;
        Pulse e=pulses[slot];
        if(e.kind!=BURST_FX || e.id!=t->ThingOffset || !e.life ||
           render_anim_turn-e.birth>=(Uint32)e.life)continue;
        int ph=t->U.UBang.phwoar,count=0;
        for(int j=0;j<PHWOAR_COUNT && ph>0 && ph<PHWOAR_COUNT;j++){
            count++;
            flame_links[ph]=(FlameLink){frames,e.seed,slot};
            ph=phwoar[ph].child;
        }
        if(!e.marked)pulses[slot].power=.78f+.055f*SDL_min(16,count);
        break;
    }
}
extern void __real_draw_phwoar(ushort);
void __wrap_draw_phwoar(ushort ph){
    if(fx_active && hi_ready && ph<PHWOAR_COUNT && fx_time<=render_anim_turn &&
       optic_map==current_map && optic_mission==ingame.CurrentMission){
        FlameLink link=flame_links[ph];
        Pulse e=pulses[link.slot];
        if(link.frame==(Uint32)frames && link.seed==e.seed && e.kind==BURST_FX &&
           render_anim_turn-e.birth<(Uint32)e.life*.78f &&
           (reserved_blast[link.slot] || reserved_count<5)){
            if(!reserved_blast[link.slot]){
                struct ShEnginePoint tip=project_piece((PanelPoint){e.x,e.y,e.z});
                if(tip.X<0 || tip.Y<0 || tip.X>=hi_w || tip.Y>=hi_h){
                    __real_draw_phwoar(ph);
                    return;
                }
                reserved_count++;
            }
            reserved_blast[link.slot]=1;
            swapped_flames++;
            return;
        }
    }
    __real_draw_phwoar(ph);
}
static float blast_light(float age){
    float warm=SDL_max(0.f,1-age/.83f);
    return 3.2f*expf(-age*15)+1.85f*warm*warm;
}
static void fireball(float x,float y,float scale,float t,unsigned seed){
    float fade=1-t,spread=sqrtf(t);
    float size=scale*(.29f+.93f*spread);
    float rise=scale*t*(.38f+.46f*t);
    float cx=x+scale*wind_x*t*t*.63f,cy=y-rise;
    radiant(cx,cy,scale*1.35f,fx_depth,0xff7926,SDL_min(1.3f,blast_light(t)*.67f),seed%107,1);
    // Each lobe has its own phase and lift. Use one volume at high load.
    int lobes=fx_count<580?4:0;
    for(int j=0;j<=lobes;j++){
        unsigned h=mix_citizen(seed+37*j);
        float a=(seed%71)*.14f+1.5708f*j+t*.37f;
        float offset=j?size*(.35f+.23f*((h>>8)&255)/255.f):0;
        float radius=j?size*(.36f+.038f*(h>>29)):size;
        float u=j?SDL_min(.999f,t+.04f*(h>>30)):t;
        int before=fx_count;
        mote(cx+offset*cosf(a),cy+offset*sinf(a)*.87f,radius,radius*(.92f+.35f*t),13,
             .12f*sinf(a),u,(h&255)<<16,SDL_min(1.f,fade*2.15f)*(j?.82f:1.f));
        volume_count+=fx_count>before;
    }
}
