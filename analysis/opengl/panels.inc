// SPDX-License-Identifier: GPL-2.0-or-later
// A broken section yields four rigid pieces. Their map positions remain valid
// when the source building is culled or replaced by the game's collapsed object.
#include "bigmap.h"
#include "building.h"
enum WallKind {W_AUTO,W_GLASS,W_STONE,W_METAL,W_NEON,W_BOARD};
static int surface_test;
typedef struct {float x,y,z;} PanelPoint;
typedef struct {
    PanelPoint origin;
    float ux,uz,nx,nz,width,height,travel,drift,landing,duration,delay;
    Uint32 birth,seed;int kind;float tilt,opacity;
} PanelPiece;
#include "hinge.inc"
#include "struts.inc"
static PanelPiece pieces[256];
static unsigned piece_cursor;
static int panel_test;
static void reset_panels(void);
static int ground_height(int x,int z){
    return alt_at_point(SDL_clamp(x,0,32511),SDL_clamp(z,0,32511))>>5;
}
#include "debris.inc"
static void piece_size(int kind,float *w,float *h){
    if(kind==W_STONE){*w*=.81f;*h*=.77f;}
    if(kind==W_GLASS || kind==W_NEON){*w*=.63f;*h*=.86f;}
}
static void release_piece(PanelPoint pos,float ux,float uz,float nx,float nz,
                          float width,float height,Uint32 seed,Uint32 birth,int kind,float delay,float tilt){
    piece_size(kind,&width,&height);
    pos=hinge_centre(pos,nx,nz,height,tilt);
    PanelPiece *q=pieces+piece_cursor++%256;
    float travel=54+(seed&127),drift=(int)((seed>>7)&127)-64;

    float reach=sweep_piece(pos,travel*nx+drift*ux,travel*nz+drift*uz,width*ux,width*uz,wall_owner);
    if(reach<1)panel_contacts++;
    travel*=reach;drift*=reach;
    float floor=support_height(pos.x+travel*nx+drift*ux,pos.z+travel*nz+drift*uz,
                               width*ux,width*uz,height*nx,height*nz);
    float duration=5.f+sqrtf(SDL_max(0.f,pos.y-floor)*.31f);
    *q=(PanelPiece){pos,ux,uz,nx,nz,width,height,travel,drift,floor,duration,delay,birth,seed,kind,tilt,1};
}
static struct ShEnginePoint project_piece(PanelPoint p){
    struct ShEnginePoint v;
    transform_shpoint(&v,lrintf(p.x)-engn_xc,lrintf(p.y)-8*engn_yc,lrintf(p.z)-engn_zc);
    return v;
}
static void mote(float,float,float,float,int,float,float,int,float);
static void loose_chip(int,Uint32,float,PanelPoint,unsigned,float,int);
#include "spill.inc"
static void prepare_panels(void){
    int falling=0,settled=0,drawn=0;
    for(int index=-hanging_count;index<256;index++){
        int held=index<0;
        unsigned i=held?0:index;
        PanelPiece *q=held?hanging+index+hanging_count:pieces+i;
        if(!q->duration)continue;
        float age=(render_anim_turn-q->birth)/256.f;
        // Keep the remaining pieces in the opening until their support fails.
        float tilt=q->tilt;
        if(age<q->delay){
            dynamics.waiting++;
            // The loss of the first fastener kicks the remaining leaf.
            if(tilt>0)tilt+=.34f*sinf(3.14159265f*age/q->delay);
        }
        age=SDL_max(0.f,age-q->delay);
        float t=SDL_min(age/q->duration,1.f);
        if(!held){if(t<1)falling++;else settled++;}
        if(fabsf(q->origin.x-engn_xc)>9500 || fabsf(q->origin.z-engn_zc)>9500)continue;
        float x=q->origin.x+t*(q->travel*q->nx+q->drift*q->ux);
        float z=q->origin.z+t*(q->travel*q->nz+q->drift*q->uz);
        float kick=q->height*(sinf(tilt)-sinf(q->tilt));
        x+=kick*q->nx;z+=kick*q->nz;
        if(q->kind==W_GLASS && age>0 && age<10 && fx_count<800){
            // Short, delayed sprays from each of the four actual break points.
            for(int j=0;j<7;j++){
                unsigned hash=mix_citizen(q->seed+17*j);
                float u=(age-j*.28f)/8.f;
                if(u<=0 || u>=1)continue;
                float drift=((int)(hash&255)-128)*u;
                float travel=(43+(hash>>8)%167)*u;
                float sx=q->origin.x+q->ux*drift+q->nx*travel;
                float sz=q->origin.z+q->uz*drift+q->nz*travel;
                float sy=q->origin.y+u*(55+(hash>>16)%101)-u*u*340;
                if(sy<ground_height(sx,sz))continue;
                struct ShEnginePoint tip=project_piece((PanelPoint){sx,sy,sz});
                fx_depth=SDL_clamp(128+tip.Depth/48-1,2,254);
                float r=overall_scale*(.002f+.001f*(hash>>30));
                int before=fx_count;
                mote(tip.X,tip.Y,r,r*.44f,3,hash%7+u*12,0,
                     sinf(u*19+hash%31)>.52f?0xeaffff:0x74afcf,1-u*u);
                interiors.shards+=fx_count>before;
            }
        }
        float pitch=tilt>0?-(tilt+(1.5707963f-tilt)*t):t*1.5707963f;
        float yaw=t*((int)((q->seed>>16)&255)-128)*.009f;
        float ux=q->ux*cosf(yaw)+q->nx*sinf(yaw),uz=q->uz*cosf(yaw)+q->nz*sinf(yaw);
        float nx=q->nx*cosf(yaw)-q->ux*sinf(yaw),nz=q->nz*cosf(yaw)-q->uz*sinf(yaw);
        float floor=support_height(x,z,q->width*ux,q->width*uz,
                                   q->height*nx*sinf(pitch),q->height*nz*sinf(pitch));
        float y=q->origin.y+(q->landing-q->origin.y)*t*t+58*t*(1-t);
        y+=q->height*(cosf(q->tilt)-cosf(tilt));
        float bounce=SDL_clamp((age-q->duration)*.25f,0.f,1.f);
        y=SDL_max(y,floor+q->height*cosf(pitch)+4.f)+44*bounce*(1-bounce);
        struct ShEnginePoint c=project_piece((PanelPoint){x,y,z});
        struct ShEnginePoint a=project_piece((PanelPoint){x+q->width*ux,y,z+q->width*uz});
        struct ShEnginePoint b=project_piece((PanelPoint){x+q->height*nx*sinf(pitch),
            y+q->height*cosf(pitch),z+q->height*nz*sinf(pitch)});
        float ax=a.X-c.X,ay=a.Y-c.Y,bx=b.X-c.X,by=b.Y-c.Y;
        float radius=fabsf(ax)+fabsf(ay)+fabsf(bx)+fabsf(by);
        if(fx_count>=896 || fabsf(ax*by-ay*bx)<1 || c.X < -radius || c.Y < -radius ||
            c.X>hi_w+radius || c.Y>hi_h+radius)continue;
        float value=(.21f+.066f*((q->seed>>24)&3))*(1-.28f*t);
        int depth=SDL_clamp(128+c.Depth/48,2,255);
        fx_depth=depth;
        if(!held && fx_count<892){
            struct ShEnginePoint foot=project_piece((PanelPoint){x,floor,z});
            float a=SDL_max(2.f,.52f*radius);
            mote(foot.X,foot.Y,a*1.35f,a*.66f,0,0,0,0x0d0a11,.21f+.59f*t);
            if(t>=1){
                // Small chips spread out at impact and remain anchored to the map.
                for(int j=0;j<2;j++){
                    unsigned h=mix_citizen(q->seed+j);
                    float dx=(int)(h&127)-64,dz=(int)((h>>8)&127)-64;
                    float size=overall_scale*(.002f+.0005f*(h>>29));
                    loose_chip(2*i+j,q->birth,age-q->duration,(PanelPoint){x+dx,0,z+dz},
                               h,size,j?0x756760:0x393133);
                }
            }
        }
        float red=value*.89f,green=value*.92f,blue=value,opacity=1.f;
        if(q->kind==W_STONE){red=value*1.52f;green=value*1.38f;blue=value*1.22f;}
        if(q->kind==W_GLASS || q->kind==W_NEON){
            red=q->kind==W_NEON?.91f:.36f;green=q->kind==W_NEON?.18f:.79f;blue=.95f;opacity=.76f;
        }
        if(q->kind==W_BOARD){red=.062f;green=.24f;blue=.18f;}
        motes[fx_count++]=(Billboard){{c.X,c.Y,ax,ay},{red,green,blue,opacity*q->opacity},{5+q->kind,bx,by,depth}};
        if(held)continue;
        drawn++;
        float cloud=(age-q->duration)/13.f;
        if(cloud>=0 && cloud<1){
            float radius=overall_scale*(.029f+.065f*cloud);
            mote(c.X+wind_x*radius*cloud,c.Y-radius*cloud*(1-wind_y),radius,radius*.81f,0,cloud,(q->seed%107)+cloud,0xb09a83,.58f*(1-cloud));
        }
    }
    panel_stats=(PanelStats){falling,settled,drawn};
}
