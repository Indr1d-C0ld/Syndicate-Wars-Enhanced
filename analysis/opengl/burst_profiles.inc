// SPDX-License-Identifier: GPL-2.0-or-later
// Visual vocabulary only. Contact flashes are not native blast events.
static int weapon_burst(int weapon){
    switch(weapon){
    case WEP_FLAMER:case WEP_NAPALMMINE:return INCENDIARY;
    case WEP_BEAM:case WEP_QDEVASTATOR:return PLASMA;
    case WEP_ELEMINE:case WEP_ELLASER:return ELECTRIC;
    default:return CONVENTIONAL;
    }
}
static int owner_burst(int id){
    if(id<=0 || id>=THINGS_LIMIT || !things)return CONVENTIONAL;
    struct Thing *t=things+id;
    if(t->Type==TT_PERSON)return weapon_burst(t->U.UPerson.CurrentWeapon);
    if(t->Type==TT_LASER29 || t->Type==TT_LASER38)return PLASMA;
    if(t->Type==TT_LASER_ELEC)return ELECTRIC;
    return CONVENTIONAL;
}
static float profile_energy(int profile,float t){
    if(profile==INCENDIARY)return (1-t)*(2.6f+.35f*sinf(t*33));
    if(profile==ELECTRIC)return (1-t)*(1.3f+2.6f*powf(cosf(t*17),6));
    if(profile==PLASMA)return 4.2f*(1-t)*(1-t);
    return blast_light(t);
}
static void profile_wave(float x,float y,float s,float t,unsigned seed,int rgb){
    if(!optic_program || t>=.57f || optical_count[WAVE]>=8)return;
    float u=t/.57f,r=s*(.2f+1.94f*u*(2-u));
    optic(WAVE,x,y,r,.56f*r,0,seed%73,rgb,1-u,fx_depth);
}
static void fuel_burst(float x,float y,float s,float t,unsigned seed){
    float fade=1-t;
    radiant(x,y,1.58f*s,fx_depth,0xff4810,fade*1.22f,seed%97,1);
    profile_wave(x,y,s*.79f,t,seed,0xff6623);
    for(int j=0;j<10;j++){
        unsigned h=mix_citizen(seed+37*j);
        float lane=(j-4.5f)*.225f;
        float xx=x+s*lane*sqrtf(t),rise=s*t*(.96f+.13f*(h>>29));
        float r=s*(.13f+.26f*t);
        mote(xx+wind_x*rise*t,y-rise,r,r*1.48f,15,lane,h%53+t*2,0x30292b,fade*.9f);
    }
    for(int j=0;j<13;j++){
        unsigned h=mix_citizen(seed+53*j);
        float lane=(j-6)/6.f,phase=t*6+h%91;
        float xx=x+s*lane*sqrtf(t)*1.23f;
        float yy=y+s*(.13f*sinf(phase*.37f)+.09f*lane*lane);
        float r=s*(.35f+.05f*(h>>29))*(.55f+sqrtf(t))*(1-.46f*fabsf(lane));
        r*=1+.17f*sinf(phase*3);
        mote(xx,yy-.56f*r,r*.52f,r,16,wind_x*.25f+.18f*sinf(phase),phase,0xff6a14,SDL_min(1.f,fade*3));
        mote(xx,yy,r*.67f,r*.25f,1,0,0,0xff460d,fade*.88f);
        float u=fmodf(t*1.4f+(h&255)/256.f,1.f);
        mote(xx+s*(wind_x*u*u+.15f*sinf(phase)),yy-u*r*1.76f,1.4f,3.8f,2,.22f,0,0xffbc41,fade*(1-u));
    }
    mote(x,y,s*.86f,s*.51f,1,0,0,0xffb93c,fade*fade);
}
static void charge_burst(float x,float y,float s,float t,unsigned seed,int electric){
    int rgb=electric?0xad74ff:0x1af7ea;
    float fade=1-t,r=s*(.15f+sqrtf(t)*(electric?1.32f:.82f));
    float glow=SDL_min(1.3f,profile_energy(electric?ELECTRIC:PLASMA,t)*.51f);
    radiant(x,y,s*1.26f,fx_depth,rgb,glow,seed%97,!electric);
    profile_wave(x,y,s,t,seed,rgb);
    if(electric){
        for(int j=0;j<3;j++){
            float u=t-.145f*j;
            if(u<0)continue;
            float radius=s*(.18f+1.52f*sqrtf(u));
            mote(x,y,radius,radius*.56f,26,0,u,rgb,fade);
        }
        for(int i=0;i<9;i++){
            unsigned h=mix_citizen(seed+31*i);
            float a=i*.69813f+(seed%41)*.1f,px=x,py=y;
            for(int j=1;j<=6;j++){
                unsigned k=mix_citizen(h+51*j+(unsigned)(t*15));
                float u=j/6.f,off=j==6?0:((int)(k&255)-128)*.00128f;
                float xx=x+r*(u*cosf(a)-off*sinf(a));
                float yy=y+r*.61f*(u*sinf(a)+off*cosf(a));
                float dx=xx-px,dy=yy-py,len=hypotf(dx,dy)*.5f;
                float w=SDL_max(1.f,s*.014f);
                mote(px+dx*.5f,py+dy*.5f,len+.52f,w*2.7f,12,atan2f(dy,dx),0,0x752aff,glow*.42f);
                mote(px+dx*.5f,py+dy*.5f,len+.52f,w,12,atan2f(dy,dx),0,0xdebfff,glow);
                px=xx;py=yy;
            }
            mote(px,py,s*.13f,s*.13f,1,0,0,0xc086ff,glow);
        }
    }else{
        float cy=y-s*t*.6f;
        mote(x,cy,r,r,13,.4f*t,t,((seed&255)<<16)|0xff00,SDL_min(1.f,fade*2));
        for(int i=0;i<3;i++)
            mote(x,cy,r*1.25f,r*.51f,26,t*2+i*1.0472f,t,rgb,fade*.91f);
        for(int i=0;i<24;i++){
            unsigned h=mix_citizen(seed+i*37);
            float a=i*2.4f+t*1.6f,d=r*(.6f+(h&255)/208.f);
            mote(x+d*cosf(a),cy+d*sinf(a),s*.109f,SDL_max(1.f,s*.013f),12,a+.63f,0,rgb,fade);
        }
    }
    mote(x,y,s*.89f,s*.79f,1,0,0,rgb,glow);
}
// Short white core, expanding combustion pockets and detached soot.
// Sample the parent clock only. The lobes never create extra damage events.
static void rolling_ignition(Pulse e,float x,float y,float s,float age){
    if(fx_count>=730 || age<0 || age>=1)return;
    if(age<.18f){
        float flash=1-age/.18f;
        mote(x,y,s*(.42f+.66f*flash),s*.36f,1,0,0,0xffedb5,flash);
        mote(x,y,s*.49f,s*.43f,11,e.seed%43,age*3,0xffc66a,flash*.8f);
    }
    int fuel=e.profile==INCENDIARY;
    for(int j=0;j<6 && fx_count<762;j++){
        unsigned h=mix_citizen(e.seed+79*j);
        float start=.08f+.043f*j;
        float t=(age-start)/(fuel?.69f:.54f);
        if(t<=0 || t>=1)continue;
        float a=(h%37)*.015f+j*1.04719755f;
        float reach=s*(.22f+.094f*(h>>29))*(1-expf(-5*t));
        float r=s*(.13f+.27f*sqrtf(t));
        float px=x+reach*cosf(a)+s*wind_x*t*t*.42f;
        float py=y+reach*.49f*sinf(a)-s*t*(.22f+.64f*t);
        float hot=SDL_min(1.f,t*8)*SDL_max(0.f,1-t*1.58f);
        if(hot>0)mote(px,py,r,r*1.21f,13,a,t,(h&255)<<16,.87f*hot);
        float ash=SDL_min(1.f,t*t*4)*(1-t);
        mote(px,py-r*.48f,r*1.45f,r*1.13f,22,a,h%47+t*2,
            fuel?0x462e29:0x625754,.78f*ash);
    }
}
static void draw_burst(Pulse e,float x,float y,float s,float t){
    s*=sqrtf(e.power);
    if(e.profile==CONVENTIONAL){
        int prior=full_bursts;
        fx_at(BURST_FX,x,y,s,t,e.seed);
        if(full_bursts>prior)rolling_ignition(e,x,y,s,t);
        return;
    }
    if(full_bursts>=6 || fx_count>735)return;
    full_bursts++;
    int before=fx_count;
    if(e.profile==INCENDIARY){
        fuel_burst(x,y,s,t,e.seed);
        rolling_ignition(e,x,y,s,t);
    }
    else charge_burst(x,y,s,t,e.seed,e.profile==ELECTRIC);
    if(fx_count>before)fx_types|=1u<<BURST_FX;
}
