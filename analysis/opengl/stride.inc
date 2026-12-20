// SPDX-License-Identifier: GPL-2.0-or-later
// Velocities use map units per simulation turn. Angle is the actor's
// world heading. A rotating camera must not start a pivot.
static void advance_gait(Gait *g,int uid,int x,int z,int facing,Uint32 now){
    Uint32 dt=now-g->stamp;
    if(!g->valid || g->uid!=uid || dt>1024 || hypotf(x-g->x,z-g->z)>=384){
        *g=(Gait){.uid=uid,.x=x,.z=z,.stamp=now,.valid=1,.facing=facing,.stage=-1};
        return;
    }
    if(!dt)return;
    float d=hypotf(x-g->x,z-g->z);
    int delta=(facing-g->facing+12)%8-4;
    int was=g->active;
    if(d>0){
        // Signed travel relative to native aim, independent of camera yaw.
        float a=facing*.7853981634f;
        float side=((x-g->x)*cosf(a)-(z-g->z)*sinf(a))/d;
        float threshold=g->cross?.27f:.43f;
        g->cross=side>threshold?1:side<-threshold?-1:0;
        if(!was){g->start=now;g->travel=0;g->velocity=0;}
        g->active=1;g->moved=now;
        g->travel=fmodf(g->travel+d,192.f);
        g->velocity+=(d*256.f/dt-g->velocity)*dt/(dt+256.f);
    }else if(was && now-g->moved>=384){
        g->active=0;g->stopping=1;g->stop=now;
    }
    if(g->active || now-g->stop>=512)g->stopping=0;
    if(delta && (g->active || was)){
        g->pivot=now;
        g->turn=delta>0?1:-1;
    }
    if(now-g->pivot>=512)g->turn=0;
    g->running=g->active && g->velocity>(g->running?19.f:23.f);
    int phase=(int)(g->travel/16);
    if(g->stopping)g->stage=28+(now-g->stop)/128;
    else if(!g->active)g->stage=-1;
    else if(g->turn)g->stage=(g->turn>0?36:32)+(now-g->pivot)/128;
    else if(now-g->start<512)g->stage=24+(now-g->start)/128;
    else g->stage=phase+(g->running?12:0);
    g->x=x;g->z=z;g->stamp=now;g->facing=facing;
}
static int run_bank(const struct Thing *t){
    Gait *g=gait+t->ThingOffset;
    advance_gait(g,t->U.UPerson.UniqueID,t->X>>8,t->Z>>8,t->U.UPerson.Angle&7,render_anim_turn);
    return g->active?1+(int)(g->travel/32):0;
}
static int stride_pose(const Gait *g,int angle,int weapon){
    if(g->stage<0)return -1;
    int model=held_model(weapon);
    int group=!model?0:model==1 || model==3?1:2;
    return STEP_FIRST+320*group+8*g->stage+angle;
}
static int running_shot(const Gait *g,int angle,int grip,int recoil_phase){
    // The firing atlas starts with running, then walking and transitions.
    int group=g->stage<12?g->stage+12:g->stage<24?g->stage-12:g->stage;
    return STEP_AIM+96*group+grip*32+recoil_phase*8+angle;
}
// Fixed increments recorded against the same selector as live play.
// The fixture moves the rig in place. No mission data is written.
static int stride_fixture(const struct Thing *t,int angle,int *weapon){
    int i=frames/2-40;
    int slot=shape_count%4;
    int side=slot%2?-1:1;
    int turn=i>=24 && i<58?side:0;
    int ramp=SDL_clamp(i+1,0,4);
    int x=2*ramp*(ramp+1)+16*SDL_clamp(i-3,0,20);
    int z=SDL_clamp(i-23,0,34)*16;
    int tm=(i+2+SDL_clamp(i-3,0,20))*128;
    Gait *g=gait+t->ThingOffset;
    advance_gait(g,t->U.UPerson.UniqueID,x,z,(4+turn)&7,tm);
    angle=(angle+turn+8)&7;
    static const int sample[]={WEP_BEAM,WEP_UZI,WEP_MINIGUN,0};
    *weapon=sample[slot];
    if(g->stage>=0 && (slot==0 || slot==2 || (slot==1 && i>=30 && i<56))){
        int tick=(frames-42)%24;
        int phase=tick<6?0:kick_phase((tick-6)/2);
        return running_shot(g,angle,slot==0?2:slot-1,phase);
    }
    return stride_pose(g,angle,*weapon);
}
