// SPDX-License-Identifier: GPL-2.0-or-later
// Original procedural materials. Run in an empty directory to regenerate.
#include <png.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
typedef struct {double r,g,b,a;} Color;
static unsigned char rgba[256][256][4];
static double clamp(double t){return fmin(1,fmax(0,t));}
static double noise(int x,int y){
    unsigned v=(unsigned)x*2654435761u+(unsigned)y*2246822519u;
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
    return v/4294967296.-.5;
}
static double cloud(double x,double y,int s){
    x/=s;y/=s;
    int a=floor(x),b=floor(y);
    double u=x-a,v=y-b;
    return (1-v)*((1-u)*noise(a,b)+u*noise(a+1,b))+v*((1-u)*noise(a,b+1)+u*noise(a+1,b+1));
}
static double join(double d){
    if(d<1.6)return -58;
    if(d<3.6)return 24;
    if(d<6)return 10;
    if(d>62)return -29;
    return 0;
}
static Color stone(double x,double y){
    int i=x/64,j=y/64;
    double u=fmod(x,64),v=fmod(y,64);
    double grit=noise(x,y);
    double wear=cloud(x,y,5)*16+grit*28+cloud(x,y,17)*21+cloud(x,y,41)*16;
    double bevel=join(u)+join(v);
    if(((j+i)%2)==0 && v>5 && v<59)bevel-=join(u);
    if(((j+i)%2)==1 && u>5 && u<59)bevel-=join(v);
    double k=136+wear+noise(i,j)*22+bevel;
    if(grit<-.45)k-=21;
    if((i==2 && j==1)||(i==0 && j==3)){
        if(u>8 && u<55 && v>10 && v<31 && fmod(v,5)<2)k-=42;
        if(hypot(u-11,v-51)<3 || hypot(u-52,v-51)<3)k-=65;
    }
    if(i==1 && j==2 && u>15 && u<47 && v>41 && v<48 && fmod(u+v,8)<4)k+=25;
    return (Color){k+16,k+3,k-13,175};
}
static Color street(double x,double y){
    double u=fmod(x,128),v=fmod(y,128);
    double d=fabs(u-64)+fabs(v-64);
    double k=30+noise(x,y)*16+cloud(x,y,9)*6+cloud(x,y,37)*11;
    if(d<55)k+=4;
    if(fabs(d-55)<2||fabs(d-45)<1)k-=13;
    if(fabs(d-58)<1)k+=9;
    if(fabs(u-64)<10 && fabs(v-64)<10 && fmod(u+v,6)<2)k-=11;
    return (Color){k-4,k,k+5,206};
}
static Color lane(double x,double y,int bend){
    double u=bend?(77-x-y)*.707:x-151;
    double v=bend?(x-y)*.707:fmod(y,128)-64;
    if(u< -24){
        double k=119+noise(x,y)*18+cloud(x,y,12)*13+join(fmod(y,64))*.75+join(fmod(x,64))*.5;
        if(!bend && x>83 && x<115 && fmod(y,24)<12 && fmod(x,5)<2)k-=37;
        return (Color){k-3,k,k+9,175};
    }
    if(u>33)return street(x,y);
    double k=31+noise(x,y)*14+6*cos(u/4);
    if(fabs(u)>23)k+=15;
    if(fabs(u)<16 && fabs(v)<48){
        if(fabs(u)<11 && fabs(v)<44)return (Color){251,255,255,48};
        return (Color){92,126,133,76};
    }
    if(!bend && fabs(v)>54 && fabs(u)<9)return (Color){162,255,114,195};
    return (Color){k,k+6,k+12,160};
}
static Color garden(double x,double y,int type){
    double edge=type==0?256:type==1?60:type==2?fmax(60,x-78):fmax(0,47-x);
    if(type==2 && x>194)edge=256;
    if(y<edge && type!=0){
        double k=207+noise(x,y)*15+cloud(x,y,16)*20+join(fmod(x,64))*.7;
        if(y>edge-5 || (type==2 && x>=194 && x<199))k-=48;
        return (Color){k+10,k+3,k-18,160};
    }
    double t=cloud(x,y,14)*22+cloud(x,y,4)*38+noise(x,y)*32+cloud(x,y,52)*16;
    if(y-edge<8 && type!=0)t-=18;
    return (Color){60+t*.67,73+t,48+t*.78,type==0?187:172};
}
static Color metal(double x,double y,int type){
    double u=fmod(x,128),v=fmod(y,128);
    double k=70+noise(x,y)*10+cloud(x,y*6,7)*14+cloud(x,y,45)*14;
    if(type==2 || (type==0 && (y<29 || y>218))){
        double r=fmod(y,28);
        k=26+43*sin(r*.112)+noise(x,y)*14;
        if(fmod(x,64)<5)k-=24;
        if(r<3)k-=15;
    }else{
        double edge=fmin(fmin(u,128-u),fmin(v,128-v));
        if(edge<4)k-=31;else if(edge<7)k+=19;
        if(hypot(fabs(u-64)-52,fabs(v-64)-52)<3)k-=24;
        if(u>16 && u<112 && v>20 && v<89){
            k-=23;
            if(v<85 && u>20 && u<108)k+=fmod(v,9)<3?32:4;
        }
        if(v>101 && v<109 && u>18 && u<82){
            if(fmod(u,16)<12)return (Color){53,213,243,235};
            k=20;
        }
        if(v>96 && v<111 && u>92 && u<110 && fmod(u-v+128,8)<4)
            return (Color){169,114,42,216};
    }
    return (Color){k-4,k+2,k+11,196};
}
int main(void){
    const char *names[]={"basalto","strada","corsia","curva","prato","cordolo","aiuola","angolo","facciata","portale","condotti"};
    for(int t=0;t<11;t++){
        for(int y=0;y<256;y++)for(int x=0;x<256;x++){
            double u=(x+.5)*31/32,v=(y+.5)*31/32;
            Color c=t==0?stone(u,v):t==1?street(u,v):t<4?lane(u,v,t-2):t<8?garden(u,v,t-4):metal(x,y,t-8);
            unsigned char *p=rgba[y][x];
            p[0]=255*clamp(c.r/255);p[1]=255*clamp(c.g/255);p[2]=255*clamp(c.b/255);p[3]=c.a;
        }
        char path[80];snprintf(path,sizeof path,"%s.png",names[t]);
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=256;im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,path,0,rgba,0,NULL))return 1;
    }
}
