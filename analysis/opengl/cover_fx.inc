// SPDX-License-Identifier: GPL-2.0-or-later
// A moving glint, an attenuated tail and a delayed impact. No second muzzle.
static void draw_exit(int path,int energy,int mat,float x,float y,float ex,float ey,
                      int d0,int d1,float t,float fade,unsigned seed){
    int shard=path==SPLINTER,ric=path==DEFLECTED;
    float dx=ex-x,dy=ey-y,len=hypotf(dx,dy),a=atan2f(dy,dx);
    if(len<2 || len>3*hi_w)return;
    float w=SDL_max(1.f,hi_h/720.f),s=overall_scale*.14f;
    float u=SDL_clamp((t-.05f)*(shard?2.45f:3.3f),0.f,1.f);
    float gain=SDL_clamp(energy/115.f,.18f,1.f);
    int rgb=ric?0xff932d:shard?0xbcfaff:0x68dafa;
    for(int i=0;i<12;i++){
        float f=u*(1-i/12.f),half=u*len/24;
        fx_depth=d0+(d1-d0)*f;
        float intensity=fade*(1-i/14.f)*(.48f+.52f*gain);
        if(half>.5f)mote(x+dx*f-half*cosf(a),y+dy*f-half*sinf(a),half+.5f,
            w*(shard?1.5f:2+3*gain),12,a,0,rgb,intensity);
    }
    if(u<1){
        float r=w*(2+3*gain);
        mote(x+dx*u,y+dy*u,r*2,r,shard?24:1,a+(shard?u*8:0),seed%17,0xfffee4,fade);
    }
    fx_depth=d0;
    for(int j=0;j<(ric?10:4);j++){
        unsigned h=mix_citizen(seed+j*73);
        float b=a+((h&255)-127.f)*.004f,k=t*(.35f+(h>>24)*.004f);
        float l=s*(.02f+.08f*(1-t));
        mote(x+s*k*cosf(b),y+s*(k*sinf(b)+.51f*t*t),l,w*1.35f,ric?2:24,
             b+t*(ric?1:9),j,rgb,fade*(1-t));
    }
    if(u==1 && mat){
        fx_depth=d1;
        float age=SDL_clamp((t-(shard?.46f:.35f))*1.55f,0.f,1.f);
        mote(ex,ey,s*.32f,s*.22f,1,a,0,rgb,fade*(1-age));
        shot_contact(mat,ex,ey,s*(.42f+.45f*gain),age,fade,seed,a);
    }
}
static void probe_cover(void);
static void exit_fixture(int i,float t,int mat){
    if(frames==90)probe_cover();
    static const int style[]={RAPID,HEAVY,AMBER,AMBER,HEAVY};
    static const int load[]={0,0,1,0,2};
    static const int power[]={64,92,210,152,64};
    WeakSpot sample={0};
    float x=hi_w*.21f,y=hi_h*.27f;
    float dx=x-hi_w*.38f,dy=y-hi_h*.589f,d=hypotf(dx,dy);
    ExitRay r=strike_cover(&sample,mat,load[i],power[i],dx/d,dy/d,
                           i==1?-.9f:.74f,i==1?-.43589f:-.67f,0);
    float axis=r.path==DEFLECTED?atan2f(r.dz,r.dx):-.42f;
    if(r.path)draw_exit(r.path,r.energy,W_STONE,x,y,
        x+hi_w*.14f*r.dx,y+hi_w*.14f*r.dz,0,0,t,1-t*t,390+i);
    if(r.shards)for(int j=-1;j<=1;j+=2){
        float a=atan2f(dy,dx)+j*.32f+(load[i]==2?3.141593f:0);
        draw_exit(SPLINTER,14,0,x,y,x+hi_w*.072f*cosf(a),y+hi_w*.072f*sinf(a),0,0,t,1-t*t,119+j);
    }
    draw_trail(load[i],style[i],mat,axis,hi_w*.38f,hi_h*.589f,x,y,0,0,t,1-t*t,93+i);
}
