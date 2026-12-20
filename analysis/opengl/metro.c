// SPDX-License-Identifier: GPL-2.0-or-later
// Authoring tool for the Metro RGBA clothing panels and vehicle livery.
#include <png.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned char pixels[128][128][4];
static int sat(float x){return x<0?0:x>255?255:(int)x;}
static void paint(int x,int y,int c,float k,int a){
    unsigned char *p=pixels[y][x];
    p[0]=sat((c>>16)*k);p[1]=sat(((c>>8)&255)*k);p[2]=sat((c&255)*k);p[3]=a;
}
// Directional idle armour in the normalized source-frame rectangle.
// The native sprite supplies the animated silhouette and foreground mask.
static void armour_at(int x,int y,int angle,int destx,int desty){
    int dir=angle>4?8-angle:angle;
    if(angle>4)x=127-x;
    double centre[]={64,61,67,61,59};
    double off=x-centre[dir],d=fabs(off);
    double taper=d+fmax(0,y-33)*.43;
    double light=1.0-.005*off+.06*cos(.29*y);
    double fleck=.025*sin(x*1.7+y*.8);
    int col=0x203046,a=58;
    if(y<18){
        double nx=(off+(dir==1?4:0))/17,ny=(y-10)/11.;
        if(nx*nx+ny*ny<1.18){
            col=0x475765;a=182;
            light=.82-.36*nx-.36*ny;
            if(dir<=2 && y>6 && y<12 && off<14-dir*8){
                col=y==10?0x36ddeb:0x101b2c;light=1;a=223;
            }
            if(dir>2 && y>11){col=0x152033;light=.74;}
        }else a=28;
    }else if(y<59){
        double cut=dir==2?44:31;
        if(taper>cut && y<36 && d<62){
            double panel=(d-cut)/(62-cut);
            col=0x7d90a6;light=.45+.94*sin(panel*3.14)+.08*cos(2*y);
            if(y>26+panel*4){col=0x172b42;light=1;}
            if(y==22 || y==23){col=0xa9d2dd;light=1;}
            a=154;
        }else if(d<cut && y<50){
            col=dir>2?0x34506b:0x405e75;
            light+=.13*cos(d*.24)-.26*(d/cut);
            if(y<22+.25*d){col=0x172636;light=.84;}
            if(y>=36-.2*d && y<43-.2*d){col=0x0a1525;light=1;}
            if(d<4 && y>42)col=0x0a1525;
            if(dir!=2 && d<cut-6 && fabs(y-(39-.21*d))<1.65){
                col=0x40edef;light=1;
            }
            if(dir==2 && y>24 && y<31 && d<22){
                col=0x87a5b5;light=1.14-d*.013;
                if(abs(y-28)<2 && d<13)col=0x2aedf3;
            }
            a=193;
        }else{
            col=0x21384b;a=125;
            if(y>50 && y<57){col=0x0e1b27;a=188;}
            if(y==54 && d<7){col=0x8bacbd;light=1;}
        }
    }else if(y<97){
        double fold=d-(y-61)*.18;
        col=0x344c61;light+=.27*cos(fold*.23)-.15;
        if(fabs(fold-23)<2)col=0x6e8799;
        if(fold<5)col=0x101722;
        if(y>90 && y<94)col=0x121e2c;
        a=108;
    }else {col=0x131e2c;a=40;}
    paint(destx,desty,col,light+fleck,a);
}

// Centroids in the six normalized animation rectangles for each heading.
// The head leads the pelvis. Shoulder width changes as the torso turns.
static void stride(int x,int y,int angle,int phase){
    static const int head[8][6]={
        {65,66,63,64,61,64},{65,64,80,68,64,72},
        {64,69,67,62,69,64},{51,58,50,53,60,54},
        {64,63,66,65,66,64},{76,72,76,80,70,72},
        {64,59,61,66,59,64},{63,64,48,60,64,56}
    };
    static const double reach[]={.47,.16,1.,.51,.18,1.};
    static const double width[]={1.,1.12,1.42,1.09,1.,1.09,1.42,1.12};
    double yaw=angle*M_PI/4, swing=sin((phase+1)*M_PI/3);
    double lean=(64-head[angle][phase])*.74+sin(yaw)*6;
    double h=head[angle][phase]+lean*fmin(1.,y/65.);
    double w=width[angle]*(1.+.11*fabs(sin(yaw))*reach[phase]);
    int u=(int)round(64+(x-h)*w+3*swing*sin(yaw));
    int v=y+(int)round(swing*(x-h)*.065*cos(yaw));
    if(y<58){
        if(u<0 || u>127){paint(x,y,0x243849,1.,98);return;}
        v=v<0?0:v;
        armour_at(u,v,angle,x,y);
        return;
    }
    double dx=x-h;
    double spread=reach[phase]*sin(yaw)*(y-58)*.76;
    double leg=fmin(fabs(dx-spread),fabs(dx+spread));
    double k=.89+.24*cos(.17*leg)-.002*dx;
    int col=0x30475e,alpha=123;
    if(y<64){col=0x101c2a;alpha=184;}
    else if(y<91){
        if(fabs(leg-16)<2)col=0x7294a6;
        if(leg<3)col=0x142434;
    }else if(y<104){
        col=leg<14?0x536d82:0x172b3b;
        if(y==95 || y==96)col=0x8da1aa;
    }else{col=0x172635;alpha=85;}
    paint(x,y,col,k,alpha);
}

int main(void){
    const char *names[]={"agente","ambra","giada","viola","ghiaccio","rosso","carrozzeria"};
    int colors[]={0x477398,0xe89239,0x24b093,0x995bbf,0xaaceda,0xb74746};
    for(int t=0;t<63;t++){
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
            int d=abs(x-64);
            float k=.75+.2*cos(x*.11)+.09*sin(y*.26);
            if(t>=15)stride(x,y,(t-15)/6,(t-15)%6);
            else if(t>=7)armour_at(x,y,t-7,x,y);
            else if(t==6){
                paint(x,y,0x476487,k,134);
                if(y<5 || x<5 || y>122 || x>122)paint(x,y,0x152637,1,152);
                if(y>102 && y<110 && d<46)paint(x,y,0x21c3d6,1,173);
                if(y>111 && y<114 && d<46)paint(x,y,0xd1e4dc,1,126);
                if(y>22 && y<48 && x>72 && x<110 && (x+y/2)%9<4)paint(x,y,0x0b121f,1,180);
            }else if(!t){
                paint(x,y,0x1e3048,k,86);
                if(y>=24 && y<93){
                    int seam=abs(y-42+d/5);
                    paint(x,y,colors[0],k,153);
                    if(d<27 && y<63)paint(x,y,0x365877,1.05,178);
                    if(d>31 && y<45)paint(x,y,0x9caec2,1,125);
                    if(seam<5 && d<29)paint(x,y,0x121e32,1,195);
                    if(seam<2 && d<23)paint(x,y,0x3ceafa,1,245);
                    if(d<4 && y>45)paint(x,y,0x102031,1,181);
                    if(y>59 && y<66)paint(x,y,0x141d2e,1,203);
                    if(d>26 && d<31 && y>46)paint(x,y,0x121f2c,1,172);
                }
            }else{
                paint(x,y,0x252336,1,y<26?0:64);
                if(y>=26 && y<69){
                    paint(x,y,colors[t],k,169);
                    if(d<3 || y>64)paint(x,y,0x252138,1,144);
                    if(y==34 || y==35)paint(x,y,0xe2d6ad,1,130);
                }
            }
        }
        char name[64];
        if(t<7)snprintf(name,sizeof name,"%s.png",names[t]);
        else if(t<15)snprintf(name,sizeof name,"agente-%d.png",t-7);
        else snprintf(name,sizeof name,"passo-%d-%d.png",(t-15)/6,(t-15)%6);
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=128;im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,name,0,pixels,0,NULL))return 1;
    }
}
