// SPDX-License-Identifier: GPL-2.0-or-later
// Hot air rises from the current muzzle. Detached gas stays in map space.
static void hot_barrel(const GunDraw *g){
    if(g->slot<1 || g->slot>127 || fx_count>=820)return;
    float heat=((damage[g->slot-1]>>13)&255)/255.f;
    if(heat<.19f)return;
    float time=render_anim_turn/256.f;
    int energy=aim_profile(g->weapon)>=AIM_LASER;
    float power=(heat-.19f)/.81f;
    if(!ballistic_test && heat>.33f){
        flash_cloth(g,.24f*power*power);
        residue_stats.echo++;
    }
    for(int i=0;i<3;i++){
        float f=time*.092f+i/3.f+g->uid*.129f;
        f-=floorf(f);
        float phase=time*.34f+i*2.0944f;
        float r=g->size*(.018f+.044f*f);
        float x=g->tip.x+g->size*f*(.034f*sinf(phase)+.014f);
        float y=g->tip.y-g->size*f*(.11f+.085f*power);
        float alpha=.52f*power*sinf(3.14159f*f);
        int before=fx_count;
        mote(x,y,r,2.4f*r,40,.16f*cosf(phase),phase,energy?0x98e7ff:0xf2e5cf,alpha);
        if(fx_count>before)residue_stats.heat++;
    }
}
