// SPDX-License-Identifier: GPL-2.0-or-later
// Secondary segments are never anchored to a weapon.
#include "cover_model.inc"
#include "shot_fx.inc"
typedef struct {
    PanelPoint from,to;
    int id,style;
    Uint32 start,seen;int marked,owner,uid,load,path,material,energy,passed;
} Trace;
static Trace trails[32];
static unsigned trace_next;
static int trace_count;
static Trace *record_trace(int id,int style,PanelPoint a,PanelPoint b){
    Trace *q=NULL;
    for(int i=0;i<32;i++)if(trails[i].style==style && trails[i].id==id &&
        render_anim_turn-trails[i].seen<=384){q=trails+i;break;}
    if(!q){
        q=trails+trace_next++%32;
        q->start=render_anim_turn;
        q->marked=0;
    }
    *q=(Trace){a,b,id,style,q->start,render_anim_turn,q->marked,0,0,0,0,0,0,0};
    return q;
}
static void draw_trail(int load,int style,int material,float reflection,float x,float y,float ex,float ey,int d0,int d1,float t,float fade,unsigned seed){
    const int rgb=load==1?0x63dfff:load==2?0xff5322:shot_color[style];
    shot_stats.style=style;shot_stats.material=material;
    float dx=ex-x,dy=ey-y,len=hypotf(dx,dy),a=atan2f(dy,dx);
    if(len<2 || len>hi_w*3)return;
    float w=SDL_max(1.f,hi_h/720.f),s=overall_scale*.14f;
    int steps=SDL_clamp((int)(len/((style==ION?15:36)*w))+1,1,36);
    float px=x,py=y;
    if(style==AMBER || style==HEAVY || style==RAPID){
        float head=SDL_min(1.f,.21f+t*3.7f);
        fx_depth=d0+(d1-d0)*head;
        mote(x+dx*head,y+dy*head,s*.22f,s*.1f,1,a,0,0xffdd85,fade);
    }
    for(int j=1;j<=steps;j++){
        float f=j/(float)steps;
        float jitter=style==ARC && j!=steps?((int)(mix_citizen(seed+j+render_anim_turn/128)&255)-128)*.048f*w:0;
        float xx=x+f*dx-jitter*sinf(a),yy=y+f*dy+jitter*cosf(a);
        if(style==ION){
            float offset=sinf(f*23-t*17)*sinf(f*3.141593f)*w*6;
            xx-=offset*sinf(a);yy+=offset*cosf(a);
        }
        float angle=atan2f(yy-py,xx-px),width=hypotf(xx-px,yy-py)*.5f;
        fx_depth=d0+(d1-d0)*(f-.5f/steps);
        float mx=(xx+px)*.5f,my=(yy+py)*.5f;
        float intensity=fade,thick=style==RIBBON?12:style==ARC?8:style==RAPID?3:style==HEAVY?7:5;
        if(style==RAPID || style==HEAVY || style==AMBER){
            float front=SDL_min(1.f,.21f+t*3.7f);
            intensity*=.21f+.79f*expf(-fabsf(front-f)*6);
        }
        mote(mx,my,width+.6f*w,thick*w,12,angle,0,rgb,intensity);
        if(style==RUBY || style==RIBBON){
            float g=w*(style==RUBY?3:6);
            float left=g*sinf(3.141593f*(j-1)/steps),right=g*sinf(3.141593f*f);
            float gap=.5f*(left+right),tilt=atan2f(right-left,2*width);
            for(int side=-1;side<=1;side+=2)
                mote(mx-side*gap*sinf(a),my+side*gap*cosf(a),width+.5f*w,2.4f*w,12,a+side*tilt,0,rgb,fade*.56f);
        }
        if(style==ION && j%3==0)mote(xx,yy,7*w,6*w,4,a,0,rgb,fade);
        if(style==RIBBON){
            float u=fmodf(f+1.f-2*t,1.f);
            mote(xx,yy,7*w,3*w,1,angle,0,0x93faff,fade*(.2f+.8f*expf(-u*12)));
        }else if(style==ARC && j%3==1){
            float bend=angle+((j&1)?.58f:-.58f);
            float l=width*.66f;
            mote(xx+l*cosf(bend),yy+l*sinf(bend),l,3*w,12,bend,0,0xc197ff,fade*.76f);
        }
        px=xx;py=yy;
    }
    if(material>=0)radiant(ex,ey,s*.85f,d1,rgb,.9f*fade,seed%59,0);
    fx_depth=d0;
    shot_flash(load,style,x,y,a,s,t,fade,seed);
    for(int i=0;i<4;i++){
        float u=t+.09f*i;
        mote(x+s*u*.13f,y-s*u*.27f,s*.13f*u,s*.16f*u,0,u,seed%71+i+u,0xa69b92,.23f*(1-t));
    }
    if(material<0){trace_count++;return;}
    fx_depth=d1;
    mote(ex,ey,s*.32f,s*.32f,1,0,0,rgb,fade);
    shot_contact(material,ex,ey,s,t,fade,seed,reflection);
    if(load && t<1.f){
        float axis=isfinite(reflection)?reflection:a+3.14159f;
        int count=load==1?3:(material==W_METAL?13:9);
        for(int i=0;i<count;i++){
            unsigned h=mix_citizen(seed+i*31);
            float ray=axis+((int)(h&255)-128)*(load==1?.0025f:.014f);
            float speed=s*(.38f+((h>>8)&31)*.023f),u=t*(2-t);
            float l=speed*u*(load==1?1.4f:.74f);
            float drop=material==W_GLASS?.75f:.41f;
            mote(ex+l*cosf(ray),ey+l*sinf(ray)+drop*s*t*t,speed*(load==1?.13f:.055f),w,2,
                ray+.65f*t,0,i%3?rgb:0xfff1cf,fade*(1-t));
        }
    }
    if((style==RUBY || style==ION) && t<1){
        float r=s*(.10f+.37f*t);
        mote(ex,ey,r,r,4,a,0,rgb,fade*(1-t));
        mote(ex,ey,s*.55f,s*.06f,1,a+1.57f,0,rgb,fade);
    }
    if(!material && (style==AMBER || style==RAPID || style==HEAVY) && t<1.f)fx_at(STRIKE_FX,ex,ey,s*.92f,t,seed);
    if(style==RIBBON){
        float r=s*(.11f+.52f*t);
        mote(ex,ey,r,r*.64f,4,a,0,rgb,fade*(1-t));
        mote(ex,ey,s*.18f,s*.18f,1,0,0,0xc7ffff,fade);
    }
    if(style==ARC)for(int j=0;j<7;j++){
        float theta=j*.898f+seed+.24f*sinf(31*t+j);
        float l=s*(.09f+.16f*t);
        mote(ex+l*cosf(theta),ey+l*sinf(theta),l,3*w,12,theta,0,0xd193ff,fade*(1-t));
    }
    trace_count++;
}
#include "cover_fx.inc"
static void prepare_traces(void){
    trace_count=0;
    memset(&shot_stats,0,sizeof shot_stats);
    for(int i=0;i<32;i++){
        Trace *e=trails+i;
        if(!e->style)continue;
        float dt=(render_anim_turn-e->seen)/256.f;
        if(dt>=3){if(!e->marked)leave_mark(e->to.x,e->to.y,e->to.z,STRIKE_FX);e->style=0;continue;}
        if(fabsf(e->from.x-engn_xc)>9500 || fabsf(e->from.z-engn_zc)>9500 ||
           fabsf(e->to.x-engn_xc)>9500 || fabsf(e->to.z-engn_zc)>9500)continue;
        struct ShEnginePoint a=project_piece(e->from),b=project_piece(e->to);
        float age=SDL_min(1.f,(render_anim_turn-e->start)/1280.f);
        if(e->path){
            draw_exit(e->path,e->energy,e->passed?0:e->material,a.X,a.Y,b.X,b.Y,
                SDL_clamp(128+a.Depth/48,2,255),SDL_clamp(128+b.Depth/48,2,255),
                SDL_min(1.f,dt*.41f),1-dt/3.f,e->id);
            trace_count++;continue;
        }
        GunDraw *g=gun_for(e->owner,e->uid);
        if(g && age<.5f){g->lit=1;flash_cloth(g,(1-2*age)*(1-dt/3.f));}
        float reflection=atan2f(a.Y-b.Y,a.X-b.X);
        int material=age<1?shot_surface(e->from,e->to,&reflection):0;
        if(e->material)material=e->material;
        draw_trail(e->load,e->style,e->passed?-1:material,reflection,g?g->tip.x:a.X,g?g->tip.y:a.Y,b.X,b.Y,SDL_clamp(128+a.Depth/48,2,255),
            SDL_clamp(128+b.Depth/48,2,255),age,1-dt/3.f,e->id);
        if(age<1 && surface_lamp_count<8)
            surface_lamps[surface_lamp_count++]=(SurfaceLamp){e->from.x,e->from.y,e->from.z,
                118*(1-age),e->style==RIBBON || e->style==ION?-3:e->style==ARC?-2:-1};
    }
    if(shot_test && frames>=90 && frames<240){
        static const int styles[]={AMBER,RIBBON,ARC,RUBY,ION};
        static const int surfaces[]={W_STONE,W_METAL,W_NEON,W_GLASS,W_BOARD};
        int n=frames-90,i=n/30;
        float t=(n%30)/27.f;
        if(t<1 && getenv("SWFX_COVER_TEST"))exit_fixture(i,t,surfaces[i]);
        else if(t<1)draw_trail(getenv("SWFX_BENCH_TEST")?1+i%2:0,styles[i],surfaces[i],-.42f,hi_w*.380f,hi_h*.589f,hi_w*.173f,hi_h*.179f,
                          0,0,t,1-t*t,93+i);
        fx_depth=0;
        return;
    }
    if(!action_test || shot_test)return;
    // Hidden showcase. Screen anchors match the default London camera.
    int n=frames-60;
    if(n<0)return;
    static const float points[][4]={{.397f,.542f,.173f,.213f},{.486f,.59f,.862f,.405f},{.504f,.514f,.715f,.295f}};
    for(int i=0;i<3;i++){
        int phase=(n+16*i)%48;
        if(n>126 || phase>=16)continue;
        const float *p=points[i];
        draw_trail(0,i+1,i==0?W_GLASS:i==1?W_METAL:W_BOARD,-.42f,hi_w*p[0],hi_h*p[1],hi_w*p[2],hi_h*p[3],0,0,
            phase/16.f,1-phase/20.f,83+i);
    }
    fx_depth=0;
    if(n>=46 && n<100)fx_at(BURST_FX,hi_w*.862f,hi_h*.405f,overall_scale*.245f,(n-46)/54.f,17);
    if(n>=96 && n<154)fx_at(BURST_FX,hi_w*.173f,hi_h*.213f,overall_scale*.25f,(n-96)/58.f,68);
    if(n>=108)fx_at(RUBBLE_FX,hi_w*.183f,hi_h*.29f,overall_scale*.19f,(n-108)/144.f,27);
}
