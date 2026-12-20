// SPDX-License-Identifier: GPL-2.0-or-later
// Distances relative to the pose, times in simulation turns.
typedef struct {
    float speed,lift,spin,rebound,slide,radius,width,life,jet;
    int smoke,brass;
} CaseProfile;
static CaseProfile case_profile(int weapon){
    if(weapon==WEP_MINIGUN)
        return (CaseProfile){1.25f,.068f,1.08f,.32f,.62f,.046f,.41f,26,.17f,0x939eaf,0xe4963a};
    if(weapon==WEP_LONGRANGE)
        return (CaseProfile){.91f,.154f,.84f,.44f,.48f,.051f,.32f,31,.26f,0xc0b9ac,0xeecd76};
    return (CaseProfile){1,.095f,1.64f,.39f,.52f,.033f,.48f,19,.105f,0xbabdc9,0xffba45};
}
typedef struct {float height,travel,spin,time;int contacts;} CasePath;
static CasePath case_path(CaseProfile c,float age,unsigned seed){
    float h=1,v=c.lift+(seed>>28)*.004f,gravity=.076f;
    float t=age,travel=0,speed=1,spin=0;
    int contacts=0;
    for(;contacts<3;contacts++){
        float hit=(v+sqrtf(v*v+2*gravity*h))/gravity;
        float dt=SDL_min(hit,t);
        travel+=speed*dt;
        spin+=dt*c.spin*(contacts==0?1:contacts==1?-.61f:.28f);
        if(t<hit){h+=t*(v-.5f*gravity*t);break;}
        t-=hit;v=(gravity*hit-v)*c.rebound;speed*=c.slide;h=0;
    }
    return (CasePath){SDL_max(0.f,h),travel,spin,t,contacts};
}

// Shorter, heavier than cases. Keep the same analytic time integration.
static CaseProfile magazine_profile(int weapon){
    int rifle=weapon==WEP_LONGRANGE;
    return (CaseProfile){.lift=.012f,.spin=rifle?.46f:.63f,
        .rebound=rifle?.28f:.34f,.slide=.41f,.radius=rifle?.073f:.062f,
        .width=rifle?.52f:.39f,.brass=rifle?0x667182:0x465465};
}
static int magazine_release(int weapon){
    return weapon==WEP_UZI?5:weapon==WEP_LONGRANGE?4:-1;
}
