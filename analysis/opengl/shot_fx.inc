// SPDX-License-Identifier: GPL-2.0-or-later
// Visual profiles only. Never infer a destination from a firing animation.
#include "weapon.h"
enum ShotLook { AMBER=1, RIBBON, ARC, RUBY, ION, RAPID, HEAVY };
static const int shot_color[]={0,0xff9638,0x4bddff,0xb481ff,0xff3049,0x42ffbc,0xffba57,0xff7029};
static int shot_test;
static struct {int style,material,fragments,bounces;} shot_stats;
static int shot_material(PanelPoint);
static int shot_surface(PanelPoint,PanelPoint,float *);
static int shot_look(int type,int weapon){
    if(type==TT_LASER29)return RIBBON;
    if(type==TT_LASER38)return ARC;
    switch(weapon){
    case WEP_LASER:return RUBY;
    case WEP_ELLASER:return ION;
    case WEP_BEAM:return RIBBON;
    case WEP_QDEVASTATOR:return ARC;
    case WEP_UZI:return RAPID;
    case WEP_MINIGUN:return HEAVY;
    default:return AMBER;
    }
}
static void shot_flash(int load,int look,float x,float y,float a,float s,float age,float alpha,unsigned seed){
    int rgb=load==1?0x63dfff:load==2?0xff5322:shot_color[look];
    float hot=alpha*SDL_max(0.f,1-age*(look==RAPID?3.5f:1.75f));
    if(hot<.004f)return;
    s*=look==HEAVY?1.32f:look==RAPID?.68f:1;
    float dx=cosf(a),dy=sinf(a);
    radiant(x,y,s,fx_depth,rgb,hot,seed%53,0);
    mote(x,y,s*.61f,s*.53f,1,a,0,rgb,hot*.63f);
    if(look==RIBBON || look==ION || look==RUBY){
        float r=s*(.12f+age*.49f);
        mote(x,y,r*.54f,r,4,a,0,rgb,hot);
        mote(x,y,s*.37f,s*.055f,1,a+1.57f,0,rgb,hot);
        mote(x+s*dx*.12f,y+s*dy*.12f,s*.28f,s*.085f,1,a,0,0xf2ffff,hot);
    }else{
        mote(x+s*dx*.12f,y+s*dy*.12f,s*.51f,s*.29f,11,a,seed%51,rgb,hot);
        int rays=look==ARC?7:look==RAPID?2:4;
        for(int j=0;j<rays;j++){
            unsigned h=mix_citizen(seed+j*79);
            float angle=a+(look==ARC?j*.898f:((int)(h&255)-128)*.005f);
            float l=s*(.09f+.031f*((h>>8)&7))*hot;
            mote(x+l*cosf(angle),y+l*sinf(angle),l,s*.023f,2,angle,0,rgb,hot);
        }
    }
}
#include "splinters.inc"
static void shot_contact(int mat,float x,float y,float s,float t,float fade,unsigned seed,float angle){
    if(!mat || t>=1)return;
    if(isfinite(angle))secondary_spray(mat,x,y,s,t,fade,seed,angle);
    int glass=mat==W_GLASS || mat==W_NEON,metal=mat==W_METAL,board=mat==W_BOARD;
    int rgb=mat==W_NEON?0xff468f:glass?0x93f1ff:metal?0xffad43:board?0x44fbc6:0xb8a48d;
    if(metal && t<.69f){
        // A hot contact core and fast, narrow reflected spray above the slower chips.
        float cooling=1-t/.69f;
        float axis=isfinite(angle)?angle:-1.57f;
        mote(x,y,s*.32f,s*.22f,1,axis,0,0xff8222,fade*cooling);
        for(int i=0;i<8 && fx_count<824;i++){
            unsigned h=mix_citizen(seed+119u*i);
            float a=axis+((h&255)-127.f)*(isfinite(angle)?.0036f:.010f);
            float speed=.92f+((h>>8)&255)*.0046f;
            float u=t*(1-.38f*t);
            float l=s*(.038f+.084f*cooling)*speed;
            float xx=x+s*speed*u*cosf(a),yy=y+s*(speed*u*sinf(a)+.47f*t*t);
            float dir=atan2f(speed*(1-.76f*t)*sinf(a)+.94f*t,speed*(1-.76f*t)*cosf(a));
            l=SDL_min(l,s*u*speed*.48f);
            if(l>1)mote(xx-l*cosf(dir),yy-l*sinf(dir),l,SDL_max(1.f,s*.014f),
                12,dir,0,t<.22f?0xffd96c:0xff6a21,fade*cooling);
        }
    }
    if(mat==W_STONE)
        mote(x+wind_x*t*s*.2f,y-s*t*.23f,s*(.14f+t*.39f),s*(.12f+t*.28f),15,0,seed%57+t,rgb,.83f*fade*(1-t));
    for(int j=0;j<(metal?19:13) && fx_count<840;j++){
        unsigned h=mix_citizen(seed+37*j);
        float u=t-.012f*(h&7);
        if(u<=0)continue;
        float speed=.22f+((h>>16)&255)*.003f;
        SparkPath p=spark_path(speed*(h&256?1:-1)*(metal?1.48f:1.f),-.15f-((h>>8)&255)*.0045f,u*1.35f);
        if(p.hits>=3)continue;
        float xx=x+s*p.x,yy=y+s*p.y,angle=atan2f(p.vy,p.vx);
        float r=SDL_max(.95f,s*(.011f+.004f*(h>>30))),alpha=fade*(1-u);
        int before=fx_count;
        if(metal || (board && j%2)){
            float l=SDL_min(s*.118f,s*p.flight*hypotf(p.vx,p.vy)*.38f);
            if(l>r)mote(xx-l*cosf(angle),yy-l*sinf(angle),l,r*.81f,2,angle,0,rgb,alpha);
            mote(xx,yy,r*2,r*2,1,angle,0,p.hits?0xff7730:0xffffcd,alpha);
        }else if(glass){
            mote(xx,yy,r*2.7f,r*1.35f,24,angle+u*13,h%13,sinf(u*19+j)>.54f?0xffffff:rgb,alpha);
        }else{
            mote(xx,yy,r*1.53f,r,3,angle+u*11,0,j%2?rgb:0x56493d,alpha);
        }
        if(fx_count>before){shot_stats.fragments++;shot_stats.bounces+=p.hits>0;}
    }
    if(board || mat==W_NEON)for(int j=0;j<4;j++){
        float a=j*1.57f+t*3,l=s*(.07f+.16f*t);
        mote(x+l*cosf(a),y+l*sinf(a),l,3,12,a,0,rgb,fade*(1-t));
    }
}
