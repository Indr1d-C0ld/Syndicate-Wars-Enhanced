// SPDX-License-Identifier: GPL-2.0-or-later
// Plan one facade at fracture time, in map units. Each contact circle
// represents the central mass, leaving chipped edges free to overlap.
enum { SLIDE_STEPS=12 };
typedef struct {float x,z;} Slip;
typedef struct {
    Slip path[SLIDE_STEPS+1],velocity;
    float radius,drag;
    int landing;
} Slider;
static int separate_sliders(Slip *a,Slip *b,Slider *s,Slider *t,int free_a,int free_b){
    float x=a->x-b->x,z=a->z-b->z,r=s->radius+t->radius;
    if(x*x+z*z>=r*r || !(free_a || free_b))return 0;
    float d=hypotf(x,z);
    if(d>.001f){x/=d;z/=d;}else{x=1;z=0;}
    float wa=free_a/(float)(free_a+free_b),wb=1-wa;
    a->x+=x*(r-d)*wa;a->z+=z*(r-d)*wa;
    b->x-=x*(r-d)*wb;b->z-=z*(r-d)*wb;
    float closing=(s->velocity.x-t->velocity.x)*x+(s->velocity.z-t->velocity.z)*z;
    float impulse=SDL_max(0.f,-1.24f*closing);
    s->velocity.x+=x*wa*impulse;s->velocity.z+=z*wa*impulse;
    t->velocity.x-=x*wb*impulse;t->velocity.z-=z*wb*impulse;
    return 1;
}
static void slide_course(Slider *s,int owner){
    // Six pieces per floor, staggered by bay. Freeze completed paths.
    for(int tick=1;tick<=14+SLIDE_STEPS;tick++){
        Slip p[6];int step[6];
        for(int i=0;i<6;i++){
            int n=step[i]=tick-s[i].landing;
            if(n<=0)continue;
            p[i]=s[i].path[SDL_min(n-1,SLIDE_STEPS)];
            if(n>SLIDE_STEPS)continue;
            p[i].x+=s[i].velocity.x;p[i].z+=s[i].velocity.z;
        }
        for(int iter=0;iter<4;iter++)for(int i=0;i<6;i++)if(step[i]>0)
            for(int j=0;j<i;j++)if(step[j]>0)
                separate_sliders(p+i,p+j,s+i,s+j,step[i]<=SLIDE_STEPS,step[j]<=SLIDE_STEPS);
        for(int i=0;i<6;i++){
            int n=step[i];
            if(n<=0 || n>SLIDE_STEPS)continue;
            Slip a=s[i].path[n-1];
            float dx=p[i].x-a.x,dz=p[i].z-a.z,k=s[i].radius/SDL_max(.01f,hypotf(dx,dz));
            float f=sweep_piece((PanelPoint){a.x,0,a.z},dx,dz,-dz*k,dx*k,owner);
            s[i].path[n]=(Slip){a.x+dx*f,a.z+dz*f};
            float drag=n==SLIDE_STEPS?0:f<1?-.22f:s[i].drag;
            s[i].velocity.x*=drag;s[i].velocity.z*=drag;
        }
    }
}
