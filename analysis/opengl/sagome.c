// SPDX-License-Identifier: GPL-2.0-or-later
// Offline orthographic rasterizer. Local Y points forward, Z up.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>
#define N 576
static float depth[N][N];
static unsigned char rgb[N][N][4],out[256][256][4];
static double co,si,grip_y,grip_z;
static int vga,contact_mask,idling,kinetic;
static double breath,wind_phase,glance,head_angle;
static const double pitch=.50,up=.866025404;
static unsigned char zone[N][N],tags[256][256],region;
enum {boot=0x202126,joint=0x333333,coat=0x494945,plate=0x575953,
      trim=0x989589,hair=0x51382d,skin=0xc18a6b,glass=0x101419};
#include "caduta.h"
#include "lembi.h"
#include "mira.h"
static double hips,load_shift;
static int lifting;
static const GunMotion *response;
static void yaw_frame(double angle){
    si=sin(angle);co=cos(angle);
}
static void part(double x,double y,double z,double a,double b,double c,int color){
    if(leg_pass)leg_section(x,y,z,a,b,c);
    if(handling && !sidefall)x+=shock*12*ease((z-20)/65);
    if(head_angle){
        double u=x,v=y;
        x=u*cos(head_angle)+v*sin(head_angle);
        y=v*cos(head_angle)-u*sin(head_angle);
    }
    if(falling){
        double theta=arm_joint || z>=50?torso:z<27?shin:thigh;
        articulate(&x,&y,&z);
        if(sidefall){
            double w=hypot(a*cos(theta),c*sin(theta));
            c=hypot(a*sin(theta),c*cos(theta));a=w;
        }else{
        double h=hypot(b*cos(theta),c*sin(theta));
        c=hypot(b*sin(theta),c*cos(theta));b=h;
        }
    }
    double scale=kinetic?4.6:5;
    double px=N/2+scale*(co*x+si*y),py=N/2-scale*(up*(z-50)+pitch*(co*y-si*x));
    double r=scale*fmax(a,fmax(b,c))+1;
    double vx=-si*up/a,vy=co*up/b,vz=-pitch/c;
    double A=vx*vx+vy*vy+vz*vz;
    for(int j=fmax(0,py-r);j<=py+r && j<N;j++)for(int i=fmax(0,px-r);i<=px+r && i<N;i++){
        double u=(i-px)/scale,v=(py-j)/scale;
        double X=(co*u-si*pitch*v)/a,Y=(si*u+co*pitch*v)/b,Z=up*v/c;
        double B=X*vx+Y*vy+Z*vz,D=B*B-A*(X*X+Y*Y+Z*Z-1);
        if(D<0)continue;
        double t=(-B-sqrt(D))/A,d=t+up*(co*y-si*x)-pitch*z;
        if(d>depth[j][i])continue;
        depth[j][i]=d;
        double nx=(X+t*vx)/a,ny=(Y+t*vy)/b,nz=(Z+t*vz)/c;
        double len=sqrt(nx*nx+ny*ny+nz*nz);
        double l=(-.48*(co*nx+si*ny)-.38*(co*ny-si*nx)+.79*nz)/len;
        double rim=1-fabs((up*(co*ny-si*nx)-pitch*nz)/len);
        double k=.42+.73*fmax(0,l)+.19*rim;
        for(int m=0;m<3;m++)rgb[j][i][m]=fmin(255,((color>>(16-8*m))&255)*k+55*pow(fmax(0,l),22));
        rgb[j][i][3]=255;zone[j][i]=region|contact_mask;
    }
}
static void limb(double x,double y,double z,double Y,double Z,double a,double b,int col){
    for(int i=0;i<=16;i++){
        double f=i/16.,r=a+(b-a)*f;
        part(x,y+(Y-y)*f,z+(Z-z)*f,r,r,r,col);
    }
}
// Fabric panels. Rings taper to a belted waist and separate below the hip.
typedef struct {double x,y,z;} V;
static V project(double x,double y,double z){
    if(handling && !sidefall)x+=shock*12*ease((z-20)/65);
    if(falling)articulate(&x,&y,&z);
    double scale=kinetic?4.6:5;
    return (V){N/2+scale*(co*x+si*y),N/2-scale*(up*(z-50)+pitch*(co*y-si*x)),up*(co*y-si*x)-pitch*z};
}
static void triangle(V a,V b,V c,int color,double light){
    double dx=b.x-a.x,dy=b.y-a.y,ex=c.x-a.x,ey=c.y-a.y,det=dx*ey-dy*ex;
    if(fabs(det)<.001)return;
    for(int y=fmax(0,floor(fmin(a.y,fmin(b.y,c.y))));y<N && y<=fmax(a.y,fmax(b.y,c.y));y++)
    for(int x=fmax(0,floor(fmin(a.x,fmin(b.x,c.x))));x<N && x<=fmax(a.x,fmax(b.x,c.x));x++){
        double u=((x-a.x)*ey-(y-a.y)*ex)/det,v=((y-a.y)*dx-(x-a.x)*dy)/det;
        if(u<0 || v<0 || u+v>1)continue;
        double d=a.z+u*(b.z-a.z)+v*(c.z-a.z);
        if(d>depth[y][x])continue;
        depth[y][x]=d;
        for(int m=0;m<3;m++)rgb[y][x][m]=fmin(255,((color>>(16-8*m))&255)*light);
        rgb[y][x][3]=255;zone[y][x]=region;
    }
}
#include "tiro.h"
static void draw(int angle,int phase){
    memset(legs,0,sizeof legs);
    si=sin(angle*M_PI/4);co=cos(angle*M_PI/4);
    int walk=phase>=0;
    double stride=walk?cos(phase*M_PI/3):0;
    double lift=walk?sin(phase*M_PI/3):0;
    double h=walk?47+3*lift*lift:50,lean=walk?4:0;
    if(grip){
        h=(grip==2?46:49)+(walk?3*lift*lift-1:0);
        lean=5-4*kick+(walk?2:0);
        if(!walk)stride=.36;
    }
    if(stagger){
        h-=stagger*8;lean-=stagger*15;
        stride=.36;
    }
    double pace=0,swing=0,turn=0,drag=0,settle=0;
    if(kinetic && !handling){
        double t=(phase%4+1)*.25;
        int start=phase>=24 && phase<28,brake=phase>=28 && phase<32;
        turn=phase>=32?(phase>=36?1:-1)*sin(M_PI*(t-.125)):0;
        if(turn){
            double yaw=(angle-(phase>=36?1:-1)*(1-t))*M_PI/4;
            si=sin(yaw);co=cos(yaw);
        }
        pace=phase<12?.56:phase<24?1:start?t:brake?1-t:.42;
        swing=phase<24?(phase%12)*M_PI/6:start?t*M_PI*.5:brake?M_PI*(.55+t*.45):M_PI*t;
        stride=cos(swing)*pace;lift=-sin(swing)*pace;
        settle=brake?sin(M_PI*t):0;
        drag=start?8*sin(t*M_PI):brake?-12*sin(t*M_PI):0;
        h=50-(grip==2?4:grip?1:0)-pace*(2+3*sin(swing)*sin(swing))-4*settle;
        lean=(grip?4-4*kick:0)+pace*6+drag*.62;
    }
    if(handling && !sidefall){
        h+=(50-h)*(1-ready)-service*2-5*fabs(shock);
        lean=lean*ready-6*fabs(shock)-2*service+2*twist;
        stride=.36*ready;
    }
    if(response){
        // Heavy guns settle into both knees. Keep the feet planted.
        h-=load_shift*(1.4+1.6*kick);
        lean+=load_shift*(3.3-1.6*kick);
    }
    if(idling){h+=breath*.86;lean+=breath*1.1;}
    if(leg_side){h-=11*impulse;lean+=13*impulse;}
    for(int s=-1;s<=1;s+=2){
        leg_pass=vga?(s>0?2:1):0;
        if(hips)yaw_frame(angle*M_PI/4+hips);
        arm_joint=0;
        double x=s*(grip?8:6.6),knee=3+stride*s*9+fmax(0,lift*s)*7;
        double foot=walk?stride*s*21-2:s*(grip?8:2),heel=5+fmax(0,lift*s)*10;
        if(grip && walk){
            foot=stride*s*17;
            heel+=2;
            knee+=3;
        }
        if(kinetic && !handling){
            // The stance foot travels back at constant speed. The opposite
            // foot swings forward on an eased arc and clears the ground.
            double u=fmod(swing/(2*M_PI)+(s<0?.5:0),1.);
            double rise=u<.5?0:sin((u-.5)*2*M_PI);
            double forward=u<.5?1-4*u:-cos((u-.5)*2*M_PI);
            foot=forward*19*pace+s*(1-pace)*2;
            heel=5+rise*pace*12;
            knee=4+.43*foot+rise*pace*13+3*settle;
            x+=turn*2.5;
        }
        if(response){
            x+=s*load_shift*2;
            knee+=load_shift*(3+kick*2);
        }
        if(handling && !sidefall){
            foot=s*(2+6*ready);knee+=fabs(shock)*6;
        }
        knee+=stagger*9;
        if(leg_side==s){knee+=13*impulse;foot-=17*impulse;heel+=9*impulse;}
        else if(leg_side){foot+=7*impulse;knee+=4*impulse;}
        region=0;
        contact_mask=leg_side==s?128:0;
        limb(x,0,h,knee,27,6.6,5.2,joint);
        limb(x,knee,27,foot,heel,5,4,boot);
        part(x,foot+3,heel,5.4,9,4.8,boot);
        part(x,foot+3,heel-2.6,5.5,9.3,2.4,glass);
        region=1;
        part(x,foot,heel+5,5.1,5.4,5.8,boot);
        part(x,foot,heel+7,5.4,5.8,1.6,joint);
        region=0;
        leg_pass=0;
        contact_mask=arm_side==s?128:0;
        if(hips)yaw_frame(angle*M_PI/4);
        if(grip){firing_arm(s,h,lean);continue;}
        arm_joint=1;
        double shoulder=lean-s*stride*3,elbow=shoulder-s*stride*8-1;
        double hand=elbow+5-s*stride*6;
        if(kinetic && !handling){
            shoulder-=s*pace*2*cos(swing-.23);
            elbow=shoulder-s*pace*10*cos(swing-.28)-1;
            hand=elbow+5-s*pace*8*cos(swing-.49);
        }
        if(stagger){elbow+=stagger*7;hand+=stagger*15;}
        double reach=arm_side==s?impulse:0;
        elbow-=16*reach;hand-=23*reach;
        if(idling){hand+=1.36*sin(wind_phase+s*.65);elbow+=s*.72*breath;}
        if(s==1){grip_y=hand;grip_z=h-3+fabs(stride)*3;}
        if(reach){
            link3(s*15,shoulder,h+23,s*(15+reach*12),elbow,h+10+reach*9,5.4,4.5,coat);
            link3(s*(15+reach*12),elbow,h+10+reach*9,s*15,hand,h-1+fabs(stride)*3,5,3.8,coat);
        }else{
            limb(s*15,shoulder,h+23,elbow,h+10,5.4,4.5,coat);
            limb(s*15,elbow,h+9,hand,h-1+fabs(stride)*3,5,3.8,coat);
        }
        region=2;
        part(s*15,hand,h-3+fabs(stride)*3,4,4.4,5.4,boot);
        part(s*15,hand,h+1+fabs(stride)*3,4.7,5,2.2,joint);
        region=0;
        part(s*15,shoulder,h+23,6,7,6,coat);
        part(s*15,shoulder,h+26,6.4,7.3,4.4,vga?0x535f74:trim);
        if(vga){
            // Bound shoulder straps and a recessed brass snap.
            part(s*15,shoulder,h+27,6.55,7.4,1.3,0x95b0c1);
            part(s*15,shoulder,h+28,5.9,6.9,2.7,0x323949);
            part(s*15,shoulder,h+30.35,2.1,5.3,.81,0x1b2431);
            part(s*15,shoulder+3,h+31,1.14,1.16,.59,0xc0ad80);
            part(s*15,hand,h+2.6+fabs(stride)*3,5.1,5.3,.79,0x202431);
            region=2;
            part(s*15,hand,h+4+fabs(stride)*3,5,5,1.35,0x718496);
            region=0;
        }
    }
    contact_mask=0;
    arm_joint=0;
    for(int s=-1;s<=1;s+=2){
        V last[65],row[65];
        Hem hem[61]={0};
        if(kinetic && (!handling || shock_frame>=0))coat_strip(hem,s,pace,swing,turn,drag);
        for(int j=0;j<=60;j++){
            double z=j-30,f=fmax(0,(4-z)/34),chest=fmin(1,fmax(0,(z-4)/21));
            // Blend the turn through the belt, keeping lapels aligned with the weapon.
            if(hips)yaw_frame(angle*M_PI/4+hips*(1-ease((z+4)/25)));
            double width=11.6+5*chest+5*f,thick=8.4+2*chest+4*f;
            for(int i=0;i<=64;i++){
                double a=M_PI*i/64.,u=sin(a),v=cos(a);
                double split=f*f*(v>0?.02+.29*fabs(stride):.07+.15*fabs(lift));
                // Tension fans out from each hip. The hem lags the knee.
                double tension=s*(stride*cos(1.2*f)-lift*sin(1.2*f));
                double pleat=12*a+.8*tension+f*(1.15+.38*turn)+.35*sin(5*a+2*f);
                double fold=f*(.75*cos(11*a+s*stride)+.48*cos(19*a));
                if(vga && !falling)fold=f*(.85*cos(pleat)+.31*cos(2*pleat+.7));
                double x=s*((width+fold)*u+split*width*pow(fabs(v),5));
                double y=(thick+fold)*v+lean*chest+s*stride*(17*f-2*chest)-walk*f*f*3;
                if(grip){
                    y-=f*f*(2+5*kick);
                    x+=s*f*f*(1+3*kick);
                }
                if(kinetic && !handling){
                    x+=turn*3*chest;
                }
                if(handling){
                    x-=f*f*(shock*4+s*service*2-3*twist);
                    y+=f*f*(service*4-4*sin(ready*M_PI));
                }
                if(idling){
                    double wave=sin(wind_phase+2.7*f+.48*s);
                    x+=f*f*(2.18*wave+.68*sin(2*wind_phase+5*f+s));
                    y+=f*f*(2.57*wave-1.6)+chest*breath*.48*v;
                }
                if(stagger){y+=f*f*stagger*9;x+=s*f*f*stagger*2;}
                double height=h+z-3*f+f*f*(3*fabs(stride)+s*lift*2)-chest*u*1.6;
                x+=hem[j].x;y+=hem[j].y;
                height+=hem[j].rise+f*f*(s*turn*3+settle*2);
                if(falling){
                    double flare=f*f*fmin(1,fabs(torso));
                    x+=s*flare*(4+1.3*cos(5*a));
                    y+=flare*(s*3+lag*.45);
                }
                if(leg_side==s){height+=13*impulse*f*f;y-=12*impulse*f*f;}
                if(vga)fit_skirt(s,h,f,u,v,fold,&x,&y,&height);
                if(vga && !falling && z<0){
                    double clearance=kinetic?60:55;
                    height=fmax(height,50-(clearance-pitch*hypot(x,y))/up);
                }
                row[i]=project(x,y,height);
                if(!i || !j)continue;
                double l=.79-.32*(co*s*u+si*v)-.22*(co*v-si*s*u)+(vga?0:.16*f*sin(11*a+s*stride));
                int color=coat;
                region=0;
                if(j<=2 || i==1 || i==64 || i==31)color=joint;
                if(z>=2 && z<=6)color=boot;
                if(z>=24 && u>.37){color=trim;l+=.17;}
                if(z>10 && z<29 && v>0 && fabs(u-(z-10)*.032)<.13){color=plate;l+=.22;}
                if(z>=20 && z<=25 && u>.52 && u<.96){region=3;}
                if(vga){
                    // Stitched storm flap, turned lapels, belt and side pockets.
                    color=0x343b4a;
                    l+=.14*cos(9*a+stride*s)*f;
                    if(i==1 || i==64 || i==31 || j<=2)color=0x131927;
                    if(i==2 || i==63 || j==3)color=0x677792;
                    if(z>=2 && z<=6)color=z==6?0x697287:0x151721;
                    if(z<1 && z>-5 && i>=13 && i<=24 && abs(i+2*(int)z-12)<3)
                        color=0x0e1520;
                    if(z>19 && v<0)color=z<22?0x151c29:0x4c5768;
                    if(z>9 && z<29 && v>0 && fabs(u-(z-9)*.031)<.15)color=0x7e8da1;
                    if(z>7 && v>0 && u<.12)color=0x161b29;
                    if(z>7 && z<20 && i==6 && j%5<2)color=0xb3a282;
                    // Fold valleys, double-stitched hem, storm yoke and piping.
                    if(z<1 && i>3 && i<62){
                        double ridge=sin(pleat);
                        double valley=fmax(0,-cos(pleat));
                        l+=f*(.17*ridge-.24*valley*valley+.075*sin(2*pleat));
                        if(j==3)l*=.71;
                        if(j==4)l+=.12;
                        if(j==5 && (i%4)<2)color=0x797e88;
                        if(i==32)color=0x192132;
                        if(i==33)color=0x5b6573;
                    }
                    if(z>8 && v<0 && j==49+(int)(4*u))color=0x8995a2;
                    if(z>8 && v<0 && j==48+(int)(4*u))color=0x171e2a;
                    if(z>10 && z<27 && v>0 && fabs(u-(z-9)*.031-.135)<.036)
                        color=0xc0c7ca;
                    if(z>=2 && z<=6 && (i==12 || i==51))color=0x939098;
                    if(region==3)color=0x4e5e70;
                    region|=cloth_mark(i,j,s)<<3;
                    if(leg_side==s && j<15)region|=128;
                }
                triangle(last[i-1],last[i],row[i],color,l);
                triangle(last[i-1],row[i],row[i-1],color,l);
            }
            memcpy(last,row,sizeof row);
        }
    }
    region=0;
    if(hips)yaw_frame(angle*M_PI/4+hips*.7);
    part(0,8.6,h+4,3.8,1.3,2.4,trim);
    if(vga){
        part(0,9.5,h+4,2.2,1.1,1.5,glass);
        for(int s=-1;s<=1;s+=2){
            part(s*9,-6,h+4,3,2.6,4,boot);
            part(s*9,-7,h+6,3,2.4,1,0x788898);
        }
    }
    if(hips)yaw_frame(angle*M_PI/4);
    part(0,lean,h+28,13,9,3.7,coat);
    part(0,lean-2,h+30,10.4,8.4,6.2,joint);
    for(int s=-1;s<=1;s+=2)
        part(s*8,lean+1,h+31,2.3,6,5,plate);
    // Exposed jaw, cropped hair, ears and two separate sunglass lenses.
    lean+=4*stagger;
    if(idling)head_angle=glance;
    if(kinetic)head_angle=.28*turn+.065*pace*sin(swing);
    region=5;
    if(handling)head_angle=.20*service-.19*shock+.12*twist;
    part(0,lean+1,h+38,7.3,7.9,9.8,skin);
    part(0,lean+4,h+34,6.2,5.9,6.4,skin);
    part(0,lean+9.4,h+35.5,1.45,2,2.3,skin);
    region=0;
    part(0,lean,h+43,7.45,8.2,5.3,hair);
    if(vga)for(int i=-2;i<=2;i++)
        part(i*2.35,lean+1,h+46-.42*i*i,2,6,2.65,0x422c26+i*0x030201);
    part(0,lean-3,h+40,7,5.6,6.5,hair);
    if(vga){
        for(int i=-3;i<=3;i++)
            part(i*1.74,lean+3,h+47.95-.29*i*i,.58,4.2,.65,i==1?0x231e21:0x73534a);
        part(0,lean+9.54,h+33,2.94,.69,.65,0x9b694e);
    }
    part(0,lean+9,h+38,6.5,1.5,.9,glass);
    part(0,lean+9.7,h+32,2.5,.6,.48,joint);
    for(int s=-1;s<=1;s+=2){
        region=5;
        part(s*7,lean+1,h+36.5,1.35,1.7,2.4,skin);
        region=4;
        part(s*6.95,lean+4,h+38,1.1,4.6,1.2,glass);
        part(s*7.1,lean+1,h+39,1.15,2.6,2,hair);
        region=0;
        part(s*3.65,lean+8.6,h+37.5,3.7,2.1,2.4,glass);
        if(vga){
            part(s*3.65,lean+10.2,h+38.5,2.5,.7,.62,0x7daac2);
            part(s*3.65+1.23*sin(head_angle*4),lean+10.67,h+38.35,.8,.42,.81,0xd3efff);
        }
    }
    head_angle=0;
}
// Render the weapon against the existing depth buffer. The hand, coat
// and far leg obscure it naturally. Keep the same crop in every variant.
static void sidearm(int heavy){
    double y=grip_y,z=grip_z;
    part(16,y,z-3,2.2,2.4,5,0x282028);
    double r=heavy?4.1:2.5;
    for(int j=-3;j<=6;j++)
        part(17,y+2+j*.25,z-7-j,r,3.6,r,0x202936);
    part(17,y+2,z-6,r+.45,4.4,1.8,0xb7cfe0);
    if(kinetic)region=6;
    part(17,y+2,z-10,r+.65,4.7,2.1,0xff1305);
    region=0;
    if(heavy){
        part(17,y-2,z-9,3.5,3,5,0x65768a);
        for(int j=-1;j<=1;j++)
            part(17+j*1.95,y+5,z-18,1.5,1.9,7,j?0x9caec2:0x212835);
        part(17,y+5,z-21,4,3,1.6,0x242837);
    }else part(17,y+4,z-15,1.55,2,3.7,0x9cabbc);
}
#include "andatura.h"
static int combat_set(void){
    FILE *f=fopen("tiro.txt","w");
    if(!f)return 1;
    const double recoil[]={0,.48,1,.28};
    for(int n=0;n<96;n++){
        grip=1+n/32;kick=recoil[n/8%4];
        memset(rgb,0,sizeof rgb);memset(zone,0,sizeof zone);
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)depth[j][i]=1000;
        draw(n%8,-1);
        for(int y=0;y<256;y++)for(int x=0;x<256;x++){
            int i=(2*x+1)*N/512,j=(2*y+1)*N/512;
            memcpy(out[y][x],rgb[j][i],4);tags[y][x]=zone[j][i];
            if((x==0 || y==0 || x==255 || y==255) && out[y][x][3])return 2;
        }
        fprintf(f,"%d %.7f %.7f %.7f\n",n,muzzle.x/N,muzzle.y/N,atan2(muzzle.y-breech.y,muzzle.x-breech.x));
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=256;
        char name[64];
        snprintf(name,sizeof name,"tiro-%d.png",n);im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,name,0,out,0,NULL))return 1;
        snprintf(name,sizeof name,"settori-%d.png",n);im.format=PNG_FORMAT_GRAY;
        if(!png_image_write_to_file(&im,name,0,tags,0,NULL))return 1;
    }
    return fclose(f)!=0;
}
// Six independent stride frames per firing pose. Last bank is three
// stages of impact for each grip plus an unarmed agent, in eight views.
static int moving_set(int kind){
    int falls=kind==1,limbs=kind==2;
    const char *prefix=falls?"caduta":limbs?"arti":"moto";
    static unsigned char atlas[256][256][4],map[256][256];
    const double recoil[]={0,.48,1,.28},impact[]={.52,1,.27};
    FILE *f=fopen(falls?"caduta.txt":limbs?"arti.txt":"moto.txt","w");
    if(!f)return 1;
    for(int n=0;n<(kind?384:672);n++){
        int pose=n%96,run=!kind && n<576;
        grip=run?1+pose/32:(1+pose/24)%4;
        kick=run?recoil[pose/8%4]:0;
        stagger=run?0:impact[pose/8%3];
        memset(rgb,0,sizeof rgb);memset(zone,0,sizeof zone);
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)depth[j][i]=1000;
        muzzle=breech=(V){N/2,N/2,0};
        if(limbs){
            int side=n/96%2?1:-1;
            arm_side=n<192?side:0;leg_side=n>=192?side:0;
            impulse=stagger;stagger*=arm_side?.45:.22;
        }
        if(falls){grip=0;kick=stagger=0;fall_rig(n/96,pose/8);}
        draw(pose%8,run && !falls?n/96:-1);
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
            int i=(2*x+1)*N/256,j=(2*y+1)*N/256;
            int u=x+(n&1)*128,v=y+((n>>1)&1)*128;
            memcpy(atlas[v][u],rgb[j][i],4);map[v][u]=zone[j][i];
            if((x==0 || y==0 || x==127 || y==127) && rgb[j][i][3]){
                fprintf(stderr,"Clipped pose %d at %d,%d\n",n,x,y);return 2;
            }
        }
        if(falls)fprintf(f,"%d %.7f\n",n,offset_z*5*up/N);
        else fprintf(f,"%d %.7f %.7f %.7f %.7f %.7f\n",n,muzzle.x/N,muzzle.y/N,
            atan2(muzzle.y-breech.y,muzzle.x-breech.x),breech.x/N,breech.y/N);
        if(n%4!=3)continue;
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=256;
        char name[64];
        snprintf(name,sizeof name,"%s-%03d.png",prefix,n/4);im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,name,0,atlas,0,NULL))return 1;
        snprintf(name,sizeof name,"zone-%s-%03d.png",prefix,n/4);im.format=PNG_FORMAT_GRAY;
        if(!png_image_write_to_file(&im,name,0,map,0,NULL))return 1;
    }
    return fclose(f)!=0;
}
int main(int argc,char **argv){
    if(argc==3 && !strcmp(argv[1],"--andatura") && strspn(argv[2],"0123456789")==strlen(argv[2]) && strlen(argv[2])>0 && strlen(argv[2])<=2 && atoi(argv[2])<=LAST_BATCH){
        vga=1;return stride_set(atoi(argv[2]));
    }
    if(argc==2 && !strcmp(argv[1],"--arti")){vga=1;return moving_set(2);}
    if(argc==2 && !strcmp(argv[1],"--moto")){vga=1;return moving_set(0);}
    if(argc==2 && !strcmp(argv[1],"--caduta")){vga=1;return moving_set(1);}
    if(argc==2 && !strcmp(argv[1],"--tiro")){vga=1;return combat_set();}
    idling=argc==2 && !strcmp(argv[1],"--attesa");
    vga=idling || (argc==2 && !strcmp(argv[1],"--vga"));
    if(argc!=1 && !vga)return 1;
    int margin[8][4];
    for(int a=0;a<8;a++){margin[a][0]=margin[a][1]=N;margin[a][2]=margin[a][3]=0;}
    for(int frame_index=0;frame_index<(idling?256:56);frame_index++){
        int k=frame_index%128,n=idling?48+k%8:frame_index;
        if(idling){
            wind_phase=(k/8)*M_PI/8;
            breath=sin(wind_phase);
            glance=.34*sin(wind_phase-.42)+.083*sin(2*wind_phase+.36);
        }
        memset(rgb,0,sizeof rgb);memset(zone,0,sizeof zone);
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)depth[j][i]=1000;
        draw(n<48?n/6:n-48,n<48?n%6:-1);
        // A common envelope prevents clipping or a change in scale on
        // weapon switches. Save each visible layer before the final crop.
        static float saved[N][N];
        static unsigned char layers[3][N][N][4],body_zone[N][N];
        memcpy(layers[0],rgb,sizeof rgb);
        memcpy(body_zone,zone,sizeof zone);
        if(vga){
            memcpy(saved,depth,sizeof saved);
            for(int m=0;m<2;m++){
                memcpy(depth,saved,sizeof saved);
                memset(rgb,0,sizeof rgb);
                sidearm(m);
                memcpy(layers[m+1],rgb,sizeof rgb);
            }
        }
        int x0=N,y0=N,x1=0,y1=0;
        for(int m=0;m<(vga?3:1);m++)
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)if(layers[m][j][i][3]){
            x0=fmin(x0,i);x1=fmax(x1,i);y0=fmin(y0,j);y1=fmax(y1,j);
        }
        if(idling){
            int *b=margin[k%8];
            if(frame_index<128){
                b[0]=fmin(b[0],x0);b[1]=fmin(b[1],y0);b[2]=fmax(b[2],x1);b[3]=fmax(b[3],y1);
                continue;
            }
            x0=b[0]-1;y0=b[1]-1;x1=b[2]+1;y1=b[3]+1;
        }
        if(!x0 || !y0 || x1>=N-1 || y1>=N-1)return 2;
        for(int j=0;j<256;j++)for(int i=0;i<256;i++){
            int y=y0+j*(y1-y0+1)/256,x=x0+i*(x1-x0+1)/256;
            memcpy(out[j][i],layers[0][y][x],4);tags[j][i]=body_zone[y][x];
        }
        if(idling){
            // Resolve four subpixels with alpha-weighted colour. The masks
            // stay discrete so implant IDs never bleed across a seam.
            const char *names[]={"corpo","leggera","pesante","zone"};
            png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=256;
            for(int m=0;m<4;m++){
                if(m<3)for(int j=0;j<256;j++)for(int i=0;i<256;i++){
                    int sum[3]={0},hits=0;
                    for(int t=0;t<4;t++){
                        int x=x0+(4*i+1+2*(t&1))*(x1-x0+1)/1024;
                        int y=y0+(4*j+1+2*(t>>1))*(y1-y0+1)/1024;
                        unsigned char *p=layers[m][y][x];
                        if(!p[3])continue;
                        for(int c=0;c<3;c++)sum[c]+=p[c];
                        hits++;
                    }
                    for(int c=0;c<3;c++)out[j][i][c]=(sum[c]+2)/4;
                    out[j][i][3]=(255*hits+2)/4;
                }
                char path[80];snprintf(path,sizeof path,"attesa-%s-%03d.png",names[m],k);
                im.format=m==3?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
                if(!png_image_write_to_file(&im,path,0,m==3?(void*)tags:(void*)out,0,NULL))return 1;
            }
            continue;
        }
        char name[64];snprintf(name,sizeof name,"sagoma-%d.png",n<48?n+1:273+n-48);
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=256;im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,name,0,out,0,NULL))return 1;
        snprintf(name,sizeof name,"zone-%d.png",n<48?n+1:273+n-48);
        im.format=PNG_FORMAT_GRAY;
        if(!png_image_write_to_file(&im,name,0,tags,0,NULL))return 1;
        if(!vga)continue;
        for(int m=0;m<2;m++){
            for(int j=0;j<256;j++)for(int i=0;i<256;i++){
                int y=y0+j*(y1-y0+1)/256,x=x0+i*(x1-x0+1)/256;
                memcpy(out[j][i],layers[m+1][y][x],4);
            }
            im.format=PNG_FORMAT_RGBA;
            snprintf(name,sizeof name,"arma%d-%d.png",m,n<48?n+1:273+n-48);
            if(!png_image_write_to_file(&im,name,0,out,0,NULL))return 1;
        }
    }
}
