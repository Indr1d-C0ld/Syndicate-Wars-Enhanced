// SPDX-License-Identifier: GPL-2.0-or-later
// Sample streams from the age of the fire, including the last puffs
// already in the air after the opening stops emitting. No gameplay events.
static void draw_window_fire(void){
    memset(&vent_stats,0,sizeof vent_stats);
    int bursts=0;
    for(int i=0;i<vent_count;i++){
        Vent v=vents[i];
        struct ShEnginePoint tip=project_piece(v.pos);
        float s=overall_scale*.087f;
        if(tip.X<-4*s || tip.X>hi_w+4*s || tip.Y<-s || tip.Y>hi_h+6*s)continue;
        float age=v.age;
        unsigned tick=env_on && env_tick?env_tick:render_anim_turn/256;
        float wet=wet_street()?.62f:1.f;
        for(int j=0;j<39;j++){
            int spark=j>=19;
            int k=spark?j-19:j,n=spark?20:19;
            float life=spark?21.f:48.f;
            float serial=age*n/life-k;
            if(serial<0)continue;
            int cycle=(int)(serial/n);
            float u=(serial-cycle*n)/n,born=age-life*u;
            if(born>=v.lifetime || (spark && born>=v.lifetime-14))continue;
            unsigned h=mix_citizen(v.seed+31*j+103*cycle);
            float scatter=((int)(h&255)-128)/128.f;
            float jet=1.f-expf(-u*12.f);
            unsigned elapsed=(unsigned)(u*life);
            PanelPoint wind=wind_heading(tick>elapsed?tick-elapsed:0);
            float drift=wet*u*u*(spark?325:540);
            float spread=scatter*(24+u*90)+18*sinf(h%43+u*6);
            float out=jet*(spark?134:78);
            PanelPoint pos={v.pos.x+v.nx*out-v.nz*spread+wind.x*drift,
                v.pos.y+u*(spark?170+(h>>24):604)-u*u*(spark?135:0),
                v.pos.z+v.nz*out+v.nx*spread+wind.z*drift};
            struct ShEnginePoint p=project_piece(pos);
            fx_depth=SDL_clamp(128+p.Depth/48-2,2,254);
            int before=fx_count;
            if(spark){
                float a=atan2f(p.Y-tip.Y,p.X-tip.X);
                float r=SDL_max(1.f,s*(.012f+.003f*(h>>30)));
                mote(p.X,p.Y,2.4f*r,r,2,a,0,(h&1)?0xffc15a:0xff5d19,(1-u)*1.6f);
                vent_stats.sparks+=fx_count>before;
            }else{
                float r=s*(.38f+1.18f*u)*(.81f+.12f*(h>>30));
                float fade=SDL_min(1.f,(v.lifetime-born)/17.f);
                mote(p.X,p.Y,r,r*1.17f,15,scatter+u,h%97+u,
                     u<.15f?0x744138:0x393844,.68f*fade*sinf(3.141593f*sqrtf(u)));
                vent_stats.smoke+=fx_count>before;
            }
        }
        if(v.heat<=.002f)continue;
        fx_depth=SDL_clamp(128+tip.Depth/48-2,2,254);
        radiant(tip.X,tip.Y,s*1.26f,fx_depth,0xff6826,.63f*v.heat,v.seed%97,1);
        for(int j=-1;j<=1;j++){
            float phase=age*(.47f+.06f*j)+v.seed%41+2*j;
            float size=s*v.heat*(j?.47f:.74f)*(1+.18f*sinf(phase));
            struct ShEnginePoint base=project_piece((PanelPoint){
                v.pos.x-v.nz*j*31+v.nx*19,v.pos.y,v.pos.z+v.nx*j*31+v.nz*19});
            float a=.34f*wind_x+.16f*sinf(phase*.7f);
            int before=fx_count;
            mote(base.X+.57f*size*sinf(a),base.Y-.56f*size*cosf(a),
                 size*.66f,size,16,a,phase,0xff6415,.92f*v.heat);
            vent_stats.jets+=fx_count>before;
        }
        if(v.blast>=0 && v.blast<1 && bursts<2){
            fx_at(BURST_FX,tip.X,tip.Y,s*1.58f,v.blast,v.seed);
            bursts++;
        }
    }
    vent_stats.bursts=bursts;
    fx_depth=0;
}
