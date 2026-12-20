// SPDX-License-Identifier: GPL-2.0-or-later
// Geometry in the same model coordinates as the coat. +Y is forward.
static int arm_side,leg_side;
static double impulse;
static double stagger;
static V muzzle,breech;
static void link3(double x,double y,double z,double X,double Y,double Z,double a,double b,int col){
    for(int j=0;j<=16;j++){
        double t=j/16.,r=a+t*(b-a);
        part(x+t*(X-x),y+t*(Y-y),z+t*(Z-z),r,r,r,col);
    }
}
#include "meccanismi.h"
static void firing_arm(int s,double h,double lean){
    double pull=kick*(response?response->pull:grip==2?5:3),x=grip==1?11:6;
    double y=(grip==1?29:18)-pull,z=h+(grip==2?11:21)+kick*2;
    y-=stagger*9;
    z-=stagger*7;
    if(arm_side==1){y-=9*impulse;z-=11*impulse;}
    double low=1-ready;
    if(handling || lifting){
        x+=(15-x)*low-5*service;
        y+=(5-y)*low+(15-y)*service-5*fabs(shock);
        z+=(h-3-z)*low+(h+14-z)*service-7*fabs(shock);
    }
    int support=s<0 && grip!=1;
    double ex=s*(support?10:14),ey=support?12:10-pull,ez=h+(grip==2?6:14);
    double hx=support?x-4:x,hy=support?y+12:y,hz=support?z+1:z;
    if(s<0 && !support){ex=-16;ey=1;ez=h+10;hx=-10;hy=12;hz=h+6;}
    if(handling || lifting){
        ex+=(s*15-ex)*low+s*4*service;
        ey+=(0-ey)*low-3*service;
        ez+=(h+10-ez)*low;
        if(s<0){
            ex-=4*twist;ey+=3*twist;
            hx+=(-15-hx)*low+(x-2-hx)*service-10*feed;
            hy+=(4-hy)*low+(y+4-hy)*service-3*feed;
            hz+=(h-3-hz)*low+(z-4-hz)*service-11*feed;
        }
    }
    if(response){
        ey-=kick*load_shift*2.7;
        ez-=load_shift*(2.5+kick);
        if(support){hy-=pull*.21;hz+=kick*response->rise*12;}
    }
    if(arm_side==s){
        ex+=s*11*impulse;ey-=10*impulse;ez+=5*impulse;
        if(s<0){hx-=14*impulse;hy-=10*impulse;hz+=6*impulse;}
    }
    region=0;
    link3(s*15,lean,h+23,ex,ey,ez,5.6,4.4,0x354158);
    link3(ex,ey,ez,hx,hy,hz,4.5,3.8,0x465269);
    part(s*15,lean,h+25,6.6,7.3,4.6,0x344055);
    part(s*15,lean,h+27,6.3,7.2,1.8,0x899eb0);
    region=2;
    part(hx,hy-3,hz,5,2.1,5,0x677d90);
    part(hx,hy,hz,4.6,4.8,4.7,boot);
    region=0;
    contact_mask=0;
    if(s<0)return;
    double r=grip==1?2.3:grip==2?4.7:3.2;
    double len=grip==1?13:grip==2?28:31;
    if(response==responses+AIM_RIFLE){len=35;r=3.2;}
    if(response==responses+AIM_RAP){len=24;r=5.8;}
    if(response==responses+AIM_FIRE){len=26;r=3.9;}
    if(response==responses+AIM_Q){len=29;r=4.8;}
    if(response==responses+AIM_LASER){len=27;r=2.6;}
    double slope=-(arm_side==1?.34*impulse:0)-stagger*.32+kick*(response?response->rise:grip==1?.31:grip==2?.09:.15);
    double axis=(handling || lifting)?-.99*low+.30*service-.42*fabs(shock)+.15*twist:0;
    double cy=cos(axis),sz=sin(axis);
    slope+=sz;
    z+=5;
    if(handling){
        double shift=grip==3?0:feed;
        double mx=x-10*shift,my=y+4-3*shift,mz=z-8-11*shift;
        if(response==responses+AIM_FIRE || response==responses+AIM_RAP){
            int fuel=response==responses+AIM_FIRE;
            for(int j=-5;j<=5;j++)
                part(mx,my+j,mz,4.4,1.3,4.4,abs(j)==4?0xb1b5b7:fuel?0xaa532e:0x6a764c);
            if(fuel)link3(mx,my-5,mz,x,y-6,z,1.6,1.5,0x35384b);
        }else if(grip!=3){
            part(mx,my,mz,grip==1?2.3:4,3,6,0x151d27);
            for(int j=-1;j<2;j++)part(mx,my,mz+3*j,grip==1?2.6:4.4,3.2,.65,0x70849a);
            if(response==responses+AIM_RIFLE)
                part(mx,my,mz-5,3.8,4,1.5,0x92745b);
            if(grip==2 && (!response || response==responses+AIM_MINI)){
                for(int j=0;j<7;j++){
                    double t=j/6.;
                    double bx=mx+(x-mx)*t-4*sin(M_PI*t);
                    double bz=mz+(z-mz)*t-7*sin(M_PI*t);
                    part(bx,my+3,bz,2.1,3.8,1.3,j%2?0xa88148:0x5c4c39);
                }
            }
        }else for(int j=0;j<4;j++){
            double k=5+j*(3+feed*1.6);
            if(response){
                int p=response-responses;
                double travel=feed*(p==AIM_Q?1.22:p==AIM_LASER?.74:1.);
                part(x-10*travel,y+4-3*feed,z-6-11*feed+j*2,3.5,3.2,1.45,
                    j%2?0x32425b:p==AIM_ELECTRIC?0xae83f9:p==AIM_Q?0xf38147:0x59dfe9);
            }
            part(x,y+k*cy,z+k*slope,r+1,1,r+1,feed>.25?0x63eaff:0x426284);
        }
    }
    // Receiver, sight, magazine, support shroud and muzzle collar.
    if(grip!=1){
        link3(x,y-12*cy,z-12*sz,x,y,z,3.5,4.4,0x27334a);
        if(!handling)part(x,y+3,z-6,4,4,6,0x151d27);
        if(grip==3)part(x,y+3,z+4,2,6,2.5,0x0e1420);
    }
    for(int j=0;j<=len;j++){
        double w=j<len*.63?r:r*.66;
        if(grip==2 && (!response || response==responses+AIM_MINI) && j>12)w=2;
        int col=j<2 || j>len-3?0x9eaab6:j<len*.64?0x394659:0x151c29;
        part(x,y+j*cy,z+j*slope,w,1.6,w,col);
    }
    if(kinetic)mechanism(x,y,z,cy,slope,len,r);
    else if(grip==2)for(int j=-1;j<=1;j+=2)
        link3(x+j*2.7,y+16*cy,z+16*slope,x+j*2.7,y+len*cy,z+len*slope,1.7,1.7,0x798795);
    region=6;
    for(int j=0;j<(grip==2?2:1);j++){
        double k=len*.32+j*5;
        part(x,y+k*cy,z+k*slope,r+.55,1.5,r+.55,0xdedacc);
    }
    region=0;
    part(x,y+(len+1)*cy,z+len*slope,r*.56,1.2,r*.56,glass);
    breech=project(x,y,z);
    muzzle=project(x,y+(len+2)*cy,z+(len+2)*slope);
}
