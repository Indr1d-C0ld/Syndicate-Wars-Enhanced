// SPDX-License-Identifier: GPL-2.0-or-later
static int aim_profile(int weapon){
    switch(weapon){
    case WEP_UZI:return AIM_UZI;
    case WEP_MINIGUN:return AIM_MINI;
    case WEP_RAP:return AIM_RAP;
    case WEP_LONGRANGE:return AIM_RIFLE;
    case WEP_FLAMER:return AIM_FIRE;
    case WEP_LASER:return AIM_LASER;
    case WEP_BEAM:return AIM_BEAM;
    case WEP_ELLASER:return AIM_ELECTRIC;
    case WEP_QDEVASTATOR:return AIM_Q;
    default:return -1;
    }
}
static int recoil_sample(int profile,Uint32 elapsed){
    if(profile<0 || elapsed>=8u*responses[profile].period)return -1;
    return elapsed/responses[profile].period;
}
static int aimed_stance(int profile,int sample,int angle){
    return STEP_FIRST+RECOIL_BASE+64*profile+8*(sample<0?7:sample)+angle;
}
static int lift_period(int profile){
    return 100+lrintf(responses[profile].mass*75);
}
static int carry_to_aim(Gait *g,int angle,int weapon,int request,int sample,Uint32 now){
    int profile=aim_profile(weapon);
    if(profile<0 || g->stage<0){
        g->level=0;g->aimWeapon=0;
        return -1;
    }
    const GunMotion *m=responses+profile;
    if(g->aimWeapon!=weapon || now-g->aimTime>1024){
        g->aimWeapon=weapon;g->aimTime=now;g->level=0;
    }
    // Never postpone a native discharge. Otherwise reverse a partial
    // lift from its current level, even when the draw list is repeated.
    Uint32 elapsed=now-g->aimTime;
    g->aimTime=now;
    int amount=(int)elapsed;
    int period=lift_period(profile);
    if(sample>=0)g->level=period*3;
    else if(request)g->level=SDL_min(period*3,g->level+amount);
    else g->level=SDL_max(0,g->level-amount);
    if(!request && !g->level)return -1;
    int phase=0;
    if(sample>=0){
        float force=m->curve[sample]*(.6f+.1f*m->pull);
        phase=force>.76f?2:force>.35f?1:force>.08f?3:0;
    }
    int grip=m->grip-1;
    if(g->stage>=24)return running_shot(g,angle,grip,phase);
    int slot=192*grip+8*g->stage+angle;
    if(g->level<2*period)
        return STEP_FIRST+LIFT_BASE+576*(g->level/period)+slot;
    if(g->stage>=12){
        int step=(g->stage-12)*8+angle;
        if(!g->cross)return STEP_FIRST+SPRINT_BASE+384*profile+96*phase+step;
        int channel=3*(g->cross>0)+(phase==3?1:phase);
        return STEP_FIRST+STRAFE_BASE+576*profile+96*channel+step;
    }
    if(!g->cross)return running_shot(g,angle,grip,phase);
    int channel=(g->cross>0?3:0)+(phase==3?1:phase);
    return STEP_FIRST+CROSS_BASE+576*channel+slot;
}
// The fixture exercises the live motion selectors on four stationary
// actors. The target direction is held fixed across the changes of gait.
static int aim_tick(void){
    if(frames<80 || frames>=224)return -1;
    int i=(frames-80)/2;
    if(aim_test==4)return i%24-4;
    if(aim_test==3)return i<6?-1:i<42?(i-6)%4:i-38;
    if(aim_test==1)return i%24-8;
    return i==16 || i==28 || i==52 || i==64?0:-1;
}
static int aim_fixture(int *weapon){
    static const int arms[]={WEP_UZI,WEP_MINIGUN,WEP_LONGRANGE,WEP_BEAM,
        WEP_RAP,WEP_FLAMER,WEP_LASER,WEP_ELLASER,
        WEP_QDEVASTATOR,WEP_UZI,WEP_MINIGUN,WEP_LONGRANGE};
    int slot=shape_count%4,i=(frames-80)/2;
    if(frames<80 || frames>=224)return -1;
    *weapon=arms[slot+((aim_test==1 || aim_test==4)?4*(i/24):0)];
    int profile=aim_profile(*weapon),tick=aim_tick();
    int angle=3,pose;
    if(aim_test==4){
        int frame=i%24;
        angle=2;
        Gait g={.stage=12+frame%12,.aimWeapon=*weapon,.aimTime=256,.level=3*lift_period(profile)};
        pose=frame<12?carry_to_aim(&g,angle,*weapon,1,tick<0?-1:recoil_sample(profile,tick*128),256):
            service_pose(*weapon,frame-12,angle);
    }else if(aim_test==3){
        angle=2;
        pose=aimed_stance(profile,tick<0?-1:recoil_sample(profile,tick*256),angle);
    }else if(aim_test==1){
        pose=tick<0?handle_pose(held_model(*weapon),tick+8,angle):
            aimed_stance(profile,recoil_sample(profile,tick*96),angle);
    }else{
        static Gait sample[4];
        Gait *g=sample+slot;
        int n=i%36;
        int dir=(slot%2?1:-1)*(i<36?1:-1);
        Uint32 now=(i+1)*128;
        if(!g->valid)advance_gait(g,slot,0,0,0,0);
        advance_gait(g,slot,dir*16*(i<36?i+1:i-71),0,0,now);
        int delta=n>=28?n-28:n-16;
        int kick=delta<0?-1:recoil_sample(profile,delta*128);
        pose=carry_to_aim(g,angle,*weapon,n>=6 && n<28,kick,now);
        if(pose<0)pose=stride_pose(g,angle,*weapon);
    }
    if(!(frames&1))fprintf(stderr,"GL aim frame=%d slot=%d profile=%d pose=%d tick=%d\n",
        frames,slot+1,profile,pose,tick);
    return pose;
}
