// SPDX-License-Identifier: GPL-2.0-or-later
// Sample a ballistic path at the event age, independent of render frequency.
// The plane is local to the projected impact. Stop tails at each contact.
typedef struct {float x,y,vx,vy,flight;int hits;} SparkPath;
static SparkPath spark_path(float vx,float vy,float t){
    float x=0,y=0,g=2.85f,plane=.16f;
    int hits=0;
    for(;;){
        float hit=(sqrtf(vy*vy+4*g*(plane-y))-vy)/(2*g);
        if(t<hit)return (SparkPath){x+vx*t,y+t*(vy+g*t),vx,vy+2*g*t,t,hits};
        x+=hit*vx;y=plane;t-=hit;
        if(++hits==3)return (SparkPath){x,y,0,0,0,hits};
        vx*=.68f;vy=-.43f*(vy+2*g*hit);
    }
}
static void eject_glow(float x,float y,float scale,float t,unsigned seed,int blast){
    for(int j=0;j<(blast?22:8);j++){
        unsigned h=mix_citizen(seed+j*41);
        float vx=(.36f+((h>>8)&255)/126.f)*(h&1?1:-1);
        SparkPath p=spark_path(vx,.28f-((h>>16)&255)/105.f,t);
        float xx=x+scale*p.x,yy=y+scale*p.y;
        float heat=(1-t)*(1-.18f*p.hits);
        float angle=atan2f(p.vy,p.vx);
        float tail=scale*SDL_min(.053f,p.flight)*hypotf(p.vx,p.vy)*.5f;
        float w=SDL_max(.95f,scale*.007f);
        int start=fx_count;
        if(tail>w)mote(xx-tail*cosf(angle),yy-tail*sinf(angle),tail,w,2,angle,0,0xff6823,heat);
        if(blast && j%3==0){
            float r=w*(2.5f+(h>>30)*.57f);
            mote(xx,yy,r*2.7f,r*2.7f,2,0,0,0xff5911,.46f*heat);
            mote(xx,yy,r,r*.66f,14,j+13*t,heat,0x423332,1-t*t);
            // The leading edge stays bright. A short fan leaves each bounce.
            float tip=SDL_max(.95f,r*.43f);
            mote(xx+r*.43f*cosf(angle),yy+r*.43f*sinf(angle),tip,tip,2,angle,0,0xffef99,heat*1.35f);
            if(p.hits && p.hits<3 && p.flight<.086f){
                float dt=p.flight;
                float contact=xx-scale*p.vx*dt;
                for(int k=-1;k<=1;k+=2){
                    float dx=k*scale*dt*.61f,dy=scale*dt*(3*dt-.59f);
                    mote(contact+dx,y+scale*.16f+dy,tip*2,tip*.62f,2,
                         atan2f(dy,dx),0,0xffb64f,heat*(1-dt/.086f));
                }
            }
            if(fx_count>start)dynamics.chips++;
        }else mote(xx,yy,w*2,w*1.6f,2,angle,0,p.hits?0xff9a34:0xfff6b6,SDL_min(1.f,heat*1.7f));
        if(p.hits && fx_count>start)dynamics.bounced++;
        if(vga_program && heat>.18f && fx_count<800 && (j%3==0 || (p.hits && p.flight<.06f))){
            float radius=(p.hits && p.flight<.06f)?5.5f:3.5f;
            int n=fx_count;
            mote(floorf(xx)+.5f,floorf(yy)+.5f,radius,radius,27,0,radius,0xff9224,SDL_min(1.f,heat*1.6f));
            vga_sparks+=fx_count>n;
        }
    }
}
// Project a continuous map-space wind into the current camera. In city
// mode interpolate the same two successive headings used by street fires.
static PanelPoint wind_heading(unsigned tick){
    static const float dx[]={1,0,-1,0},dz[]={0,1,0,-1};

    unsigned epoch=tick/36,base=current_map*13u;
    int a=(mix_citizen(base+(epoch?epoch-1:0))>>28)&3;
    int b=(mix_citizen(base+epoch)>>28)&3;
    float t=(tick%36)/36.f;
    t=t*t*(3-2*t);
    return (PanelPoint){dx[a]+(dx[b]-dx[a])*t,0,dz[a]+(dz[b]-dz[a])*t};
}
static void update_dust_wind(void){
    PanelPoint wind=wind_heading(env_on && env_tick?env_tick:render_anim_turn/256);
    float x=wind.x,z=wind.z;
    PanelPoint origin={engn_xc,8*engn_yc,engn_zc};
    struct ShEnginePoint p=project_piece(origin);
    origin.x+=256*x;origin.z+=256*z;
    struct ShEnginePoint q=project_piece(origin);
    float speed=(wet_street()?.31f:.63f)/SDL_max(1.f,hypotf(q.X-p.X,q.Y-p.Y));
    wind_x=(q.X-p.X)*speed*hypotf(x,z);
    wind_y=(q.Y-p.Y)*speed*hypotf(x,z);
}
static void blast_cloud(float x,float y,float scale,float t,unsigned seed,int dust){
    // Cool upper billows trail the warm, low rolling skirt.
    for(int j=0;j<12;j++){
        unsigned h=mix_citizen(seed+29*j);
        int high=j>=6;
        float u=(t-.015f*(j%6)-(high?.12f:0))*(high?1.14f:1.04f);
        if(u<=0 || u>=1)continue;
        float side=((j%6)-2.5f)*.38f;
        float xx=x+scale*(side*sqrtf(u)*(high?.72f:1.64f)+u*u*wind_x);
        float yy=y+scale*u*u*wind_y+scale*(high?-u*(1.13f+(h&255)*.002f):.12f-.19f*u);
        float r=scale*(.13f+.54f*u)*(.75f+(h>>24)/512.f);
        int start=fx_count;
        mote(xx,yy,r,r*(high?1.22f:.53f),15,side*u,h%83+u,
            dust?(high?0x74675e:0xb8a38e):(high?0x332f36:0x926248),.82f*sinf(u*3.141593f));
        if(fx_count>start)dynamics.smoke++;
    }
    if(t<.51f && optic_program && optical_count[WAVE]<8){
        float u=t/.51f,r=scale*(.19f+1.93f*u*(2-u));
        optic(WAVE,x,y,r,r*.56f,0,seed%73,0,(1-u)*(dust?.48f:1.f),fx_depth);
    }
}
