// SPDX-License-Identifier: GPL-2.0-or-later
// Deterministic orthographic model, shared by the renderer and contact sheet.
#include <math.h>
#include <stdint.h>
#include <string.h>
typedef struct {
    uint32_t key;
    int type,age,face,hair,build,skin,locks,coat,pants,accent,glasses;
} Citizen;

static uint32_t mix_citizen(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
static Citizen citizen_traits(uint32_t key,int type){
    static const int skin[]={0x8e573d,0xc58b66,0xe6b28c,0x684335,0xd39872,0xb97850};
    static const int locks[]={0x352422,0x241d21,0x93492e,0x654032,0xd8af63,0x463537};
    static const int coats[]={0xbe5451,0x44877c,0x755382,0x49577b,0x95724f,0x386486,
        0xb18949,0x697747,0x4c969e,0x82464f,0x737882,0xaa6542,0x514f68,0x346655};
    static const int pants[]={0x30374c,0x453944,0x384950,0x594537,0x252631,0x666054};
    uint32_t r=mix_citizen(key+0xa320fc19u);
    Citizen p={.key=key,.type=type,.age=(key>>16)%3,.face=(key>>18)&3,
        .hair=(key>>20)%6,.build=(key>>24)&3,.skin=skin[(key>>26)%6],
        .locks=locks[(r>>4)%6],.coat=coats[(key&255)%14],.pants=pants[(r>>13)%6],
        .accent=coats[(r>>20)%14],.glasses=(r&7)==0};
    if(type==3 || type==9){p.hair=(r&1)?5:3;p.locks=p.accent;}
    if(type==10){p.coat=0xc6ceca;p.glasses=1;}
    if(type==11 || type==14)p.coat=pants[(r>>9)%6];
    if(type==13 || type==15){p.locks=0xd7b068;p.hair=1+(r%3);}
    if(type==5)p.hair=(r%4);
    if(p.age==2)p.locks=(r&2)?0xb2aaa2:0x787777;
    return p;
}
typedef struct {float dx,dy,z[128][128];uint8_t pixel[128][128][4];} CivilView;
static CivilView cv;
static int citizen_vga;
static float sweepY,sweepZ;

// Intersect parallel rays with axis-aligned ellipsoids. Local Y is forward.
static void civ_part(float x,float y,float z,float a,float b,float c,int color){
    const float up=.8660254f,co=cv.dx,si=cv.dy;
    float px=64+co*x+si*y,py=64-up*(z-50)-.5f*(co*y-si*x);
    float r=fmaxf(a,fmaxf(b,c))+1;
    float vx=-si*up/a,vy=co*up/b,vz=-.5f/c;
    float A=vx*vx+vy*vy+vz*vz;
    int xmin=fmaxf(0,px-r),xmax=fminf(127,px+r);
    int ymin=fmaxf(0,py-r),ymax=fminf(127,py+r);
    for(int j=ymin;j<=ymax;j++)for(int i=xmin;i<=xmax;i++){
        float u=i-px,v=py-j;
        float X=(co*u-si*.5f*v)/a,Y=(si*u+co*.5f*v)/b,Z=up*v/c;
        float B=X*vx+Y*vy+Z*vz,D=B*B-A*(X*X+Y*Y+Z*Z-1);
        if(D<0)continue;
        float t=(-B-sqrtf(D))/A,d=t+up*(co*y-si*x)-.5f*z;
        if(d>cv.z[j][i])continue;
        cv.z[j][i]=d;
        float nx=(X+t*vx)/a,ny=(Y+t*vy)/b,nz=(Z+t*vz)/c;
        // Smooth normals along a swept sleeve, leg or torso.
        float along=ny*sweepY+nz*sweepZ;
        ny-=along*sweepY;nz-=along*sweepZ;
        float light=(-.45f*(co*nx+si*ny)-.42f*(co*ny-si*nx)+.78f*nz)/sqrtf(.000001f+nx*nx+ny*ny+nz*nz);
        float k=.51f+.64f*fmaxf(0,light);
        if(citizen_vga)k=light<.03f?.42f:light<.35f?.65f:light<.74f?.9f:1.19f;
        for(int m=0;m<3;m++)cv.pixel[j][i][m]=fminf(255,((color>>(16-8*m))&255)*k);
        cv.pixel[j][i][3]=255;
    }
}
static void civ_link(float x,float y,float z,float Y,float Z,float a,float b,int col){
    float len=hypotf(Y-y,Z-z);
    for(int i=0;i<=12;i++){
        if(i>0 && i<12 && len>0){sweepY=(Y-y)/len;sweepZ=(Z-z)/len;}
        else sweepY=sweepZ=0;
        float t=i/12.f,w=a+(b-a)*t;
        civ_part(x,y+(Y-y)*t,z+(Z-z)*t,w,w,w,col);
    }
}
static void citizen_render(Citizen p,int angle,int phase,uint8_t out[128][128][4]){
    memset(cv.pixel,0,sizeof cv.pixel);
    for(int j=0;j<128;j++)for(int i=0;i<128;i++)cv.z[j][i]=1000;
    cv.dx=cosf(angle*.7853981634f);cv.dy=sinf(angle*.7853981634f);
    // Each gait phase has 16 mirrored shelter poses, with the near forearm
    // raised first. Shorten the stride as the pelvis lowers.
    float guard=phase>6?1+((phase-7)%8):0;
    int side=guard && (phase-7)%16>=8?1:-1;
    if(guard)phase=(phase-7)/16;
    float stride=phase==6?0:cosf(phase*1.04719755f),lift=phase==6?0:sinf(phase*1.04719755f);
    float build=.82f+.126f*p.build,hip=46+2*lift*lift,lean=(phase==6?0:3)+(p.age==2?4:0);
    stride*=1-.063f*guard;lift*=1-.074f*guard;
    hip-=guard*1.65f;lean+=guard*1.24f;
    float shoulder=hip+25-(p.age==2?2:0),width=10.4f*build;
    if(p.type==3 || p.type==5 || p.type==13 || p.type==15)width*=.88f;
    int dark=0x232332;
    for(int s=-1;s<=1;s+=2){
        float x=s*5.4f,knee=3+stride*s*9+fmaxf(0,lift*s)*7;
        float foot=phase==6?s*2:stride*s*20-2,heel=4+fmaxf(0,lift*s)*11;
        knee+=guard*1.28f;foot-=guard*.65f;
        civ_link(x,0,hip,knee,26,5.4f*build,4.2f,p.pants);
        civ_link(x,knee,26,foot,heel,4.3f,3.2f,p.pants);
        civ_part(x,foot+3,heel,4.7f,8.6f,4.1f,dark);
        civ_part(x,foot+3,heel-2,4.7f,8.8f,1.65f,p.accent);
        float arm=s*(width+2.7f),elbow=lean-2-s*stride*8,hand=elbow+5-s*stride*7;
        if(p.type==4 && s==1)hand=elbow=1;
        float cover=p.type==4 && s==1?0:fminf(1,guard*(s==side?.165f:.112f));
        float elbowZ=hip+11+cover*11, wrist=hip+cover*37;
        elbow+=cover*16;
        hand+=cover*2;
        arm*=1-.17f*cover;
        civ_link(arm,lean-s*stride*3,shoulder,elbow,elbowZ,4.7f*build,3.6f,p.coat);
        civ_link(arm,elbow,elbowZ,hand,wrist,3.7f,3.1f,p.coat);
        civ_part(arm,hand,wrist+1,3.6f,3.6f,2,p.accent);
        civ_part(arm,hand,wrist-3+cover*6,3.2f,3,4.8f,p.skin);
        if(p.type==4 && s==1){
            civ_part(arm,hand,hip-9,1.5f,5,4,dark);
            for(int j=-5;j<=5;j++)civ_part(arm,hand,hip-16+j,3.6f,12,3,0x624436);
            civ_part(arm,hand,hip-13,3.8f,12.2f,1.1f,0xbf9662);
        }
    }
    civ_part(0,0,hip,10.6f*build,7,9,p.pants);
    for(int i=0;i<=12;i++){
        sweepZ=(i>0 && i<12)?1:0;
        float f=i/12.f;
        civ_part(0,lean*f,hip+4+f*(shoulder-hip-4),width*(.87f+.33f*f),7.6f*build,6,p.coat);
    }
    if(p.type==10 || p.type==11){
        sweepZ=1;
        for(int i=0;i<14;i++)civ_part(0,0,hip-i,11*build+i*.2f,9+i*.33f,5,p.coat);
        sweepZ=0;
    }
    civ_part(0,0,hip+3,width,8.2f*build,2.4f,dark);
    if(p.key&1)civ_part(0,lean,shoulder-2,width*1.24f,8*build,2,p.accent);
    else for(int i=0;i<9;i++)civ_part(0,7.6f*build+lean*i/8.f,hip+6+2*i,1.2f,1,1.7f,p.accent);
    civ_part(0,lean,shoulder+6,5,5,6,p.skin);
    civ_part(0,lean,shoulder+5,9,7.8f,3,p.accent);
    if(citizen_vga){
        // Leave the hands free. These accessories follow torso pitch.
        switch((p.key>>10)&3){
        case 0: // Cross-body satchel, contrasting strap on both sides.
            for(int j=0;j<=16;j++){
                float t=j/16.f;
                for(int s=-1;s<=1;s+=2)
                    civ_part(width*(1-2*t)*.76f,lean*t+s*build*7.1f,hip+5+21*t,1.8f,1.6f,2,dark);
            }
            civ_part(width*.62f,7,hip+3,6,4,6,p.accent);
            civ_part(width*.62f,10,hip+5,5.8f,2,1.5f,0xb7af8e);
            break;
        case 1: // High scarf with a hanging end.
            civ_part(0,lean,shoulder+5,10,9,4,p.accent);
            civ_link(-4,lean+8,shoulder+5,8,hip+11,3.3f,2.4f,p.accent);
            break;
        case 2:
            civ_part(0,lean-8,hip+15,9,6,13,dark);
            civ_part(0,lean-11,hip+16,8,5,10,p.accent);
            for(int s=-1;s<=1;s+=2)
                civ_link(s*width*.58f,lean+6,shoulder+3,7,hip+7,2,1.5f,dark);
            break;
        case 3:
            for(int s=-1;s<=1;s+=2){
                civ_part(s*width*.51f,lean+6,shoulder-5,4,3,4,dark);
                civ_part(s*width*.51f,lean+7,shoulder-4,4,3,1.8f,p.accent);
            }
            break;
        }
    }
    float h=shoulder+15-guard*.44f,y=lean+1+guard*.41f,a=6.4f+.48f*p.face;
    civ_part(0,y,h,a,7.5f,9,p.skin);
    civ_part(0,y+3,h-3,a*(.73f+.06f*p.face),5.3f,5.9f,p.skin);
    if(p.age==1 && (p.key&128) && (p.type==4 || p.type==9 || p.type==11 || p.type==14))
        civ_part(0,y+3,h-5,a*.82f,5.35f,4.7f,p.locks);
    civ_part(0,y+8,h-1,1.3f,1.8f,2,p.skin);
    civ_part(0,y+8,h-4,2.2f,.77f,.7f,0x723e37);
    for(int s=-1;s<=1;s+=2){
        civ_part(s*a,y,h-1,1.2f,1.6f,2.6f,p.skin);
        civ_part(s*3,y+7,h+1,p.glasses?3.5f:1.55f,1.25f,p.glasses?2.45f:.98f,dark);
        civ_part(s*3,y+6.6f,h+3,2.4f,1.2f,.8f,p.locks);
        if(p.age==2)civ_part(s*5,y+5,h-2,1.3f,1,.65f,0x875747);
    }
    if(p.age==2 && (p.key&8)){
        for(int s=-1;s<=1;s+=2)civ_part(s*a,y+2,h+2,1.3f,3,2,0xe1dfd7);
    }
    if(p.hair!=4 && p.hair!=5)civ_part(0,y-1,h+5,a+.85f,8.5f,5.3f,p.locks);
    if(p.hair!=5)civ_part(0,y-4,h+1,a+.6f,5,7,p.locks);
    switch(p.hair){
    case 1:
        civ_part(0,y-8,h+6,5.6f,5.6f,6,p.locks);
        if(p.key&4)civ_part(0,y-11,h-1,4,4,8,p.locks);
        break;
    case 2: for(int s=-1;s<=1;s+=2)civ_part(s*a,y-2,h,2.6f,6,9,p.locks);break;
    case 3: for(int i=-2;i<=2;i++)civ_part(i*3,y,h+6,4,8,5+(i&1),p.locks);break;
    case 4: for(int s=-1;s<=1;s+=2)civ_part(s*a,y-2,h+2,1.45f,5,3,p.locks);break;
    case 5: civ_part(0,y-1,h+8,2.8f,9.5f,6.1f,p.locks);break;
    }
    if(!out)return; // The offline gallery uses the unscaled projection.
    // Fit the animation rectangle, retaining individual shoulder and height differences.
    int x0=128,x1=0,y0=128,y1=0;
    for(int j=0;j<128;j++)for(int i=0;i<128;i++)if(cv.pixel[j][i][3]){
        if(i<x0)x0=i;
        if(i>x1)x1=i;
        if(j<y0)y0=j;
        if(j>y1)y1=j;
    }
    int w=105+p.build*6,ht=124-(int)(guard*2)-3*((p.key>>14)&3)-(p.age==2?4:0);
    memset(out,0,128*128*4);
    for(int j=0;j<ht;j++)for(int i=0;i<w;i++){
        int sy=y0+j*(y1-y0+1)/ht,sx=x0+i*(x1-x0+1)/w;
        memcpy(out[126-ht+j][(128-w)/2+i],cv.pixel[sy][sx],4);
    }
}
