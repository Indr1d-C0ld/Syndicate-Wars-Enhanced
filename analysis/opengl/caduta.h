// SPDX-License-Identifier: GPL-2.0-or-later
// Articulate the source model in 3D before projection. The pelvis joins a
// two-link leg to the torso. Render a wider arm arc than the coat tails.
static int falling,arm_joint;
static double torso,thigh,shin,hipz,offset_z,roll,spread,lag;
static void fall_rig(int type,int step){
    double t=step/11.,u=fmin(1.,t/.85);
    double drop=u*u*(3-2*u),fold=sin(M_PI*drop);
    double jolt=type==3?sin(6*M_PI*t)*(1-t):0;
    double sign=type==2?1:-1;
    double bend=type==0?.72:type==1?.18:type==2?.98:.56;
    double angle=1.54*drop;
    double flex=bend*fold;
    torso=sign*angle+(type==2?.42:-.25)*fold+.24*jolt;
    thigh=sign*angle-flex;
    shin=sign*angle+flex;
    double bounce=t>.85?sin((t-.85)*M_PI/.15):0;
    hipz=5+23*cos(thigh)+22*cos(shin)+5*drop+2*bounce;
    if(type==1)hipz+=12*fold;
    roll=(type==0?.24:type==1?-.22:type==2?.14:.05)*fold+.12*jolt;
    spread=(type==1?19:10)*drop+(type==3?16:6)*fold+5*jolt;
    lag=fold*(type==1?15:7);
    offset_z=.5*(50-hipz);
    falling=1;
}
#include "manovra.h"
static void articulate(double *x,double *y,double *z){
    double ax=*x,ay=*y,az=*z-50;
    double side=ax<0?-1:1;
    if(arm_joint){
        double f=fmax(0,fmin(1,(24-az)/26));
        ax+=side*spread*f;
        ay+=lag*f;
        az+=f*spread*.46;
    }
    if(sidefall){
        double rot=arm_joint || az>=0?torso:az<-23?shin:thigh;
        double below=az<-23 && !arm_joint;
        double dz=az+23*below;
        *x=ax*cos(rot)+dz*sin(rot)-23*below*sin(thigh);
        *z=hipz-ax*sin(rot)+dz*cos(rot)-23*below*cos(thigh);
        *y=ay+side*spread*.46+lag*fmin(1,fabs(az)/45.);
        *z=fmax(3.,*z)+offset_z;
        return;
    }
    double turn=az<0 && !arm_joint?thigh:torso;
    if(az < -23 && !arm_joint){
        *y=ay*cos(shin)-23*sin(thigh)+(az+23)*sin(shin);
        *z=hipz-ay*sin(shin)-23*cos(thigh)+(az+23)*cos(shin);
    }else{
        *y=ay*cos(turn)+az*sin(turn);
        *z=hipz-ay*sin(turn)+az*cos(turn);
    }
    *x=ax+roll*fmax(0.,az);
    *z=fmax(3.,*z-ax*roll*.42)+offset_z;
}
// Cloth coordinates stay attached to the same panels through every pose.
// Low bits preserve implant groups. High bits identify wear and onset.
static int cloth_mark(int i,int j,int side){
    int u=i>32?65-i:i;
    int nick=(j+side*3+2*(i>32)+80)%7;
    int line=abs(u-12-(j*3)/8+(nick<2?2:0));
    if(j<=11 && line<=2)return line<=1?9:6;
    if(j<5 && (u+side*4+32)%13<5)return 8;
    if(j<27 && abs((u+j*2+side*5+70)%31-14)<2)return j%5?5:2;
    if(j>36 && j<55){
        int seam=abs(2*(j-44)-side*(u-15)+nick-3);
        if(u>6 && u<25 && seam<8)return seam<4?12:2;
        if(u>17 && u<26 && j>=47 && j<=53)return (j%3)?10:13;
    }
    if(j>7 && u<28 && (3*j+u+side*5)%37<3)return 1;
    return 0;
}
