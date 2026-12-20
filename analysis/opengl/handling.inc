// SPDX-License-Identifier: GPL-2.0-or-later
// Visual transitions only. The native shot always wins over a gesture.
static int handling_test;
static int handle_pose(int model,int stage,int angle){
    int group=model==1?0:model==2?1:2;
    return HANDLE_FIRST+256*group+8*stage+angle;
}
static int standing_kick(int model,int phase,int angle){
    int group=model==1?0:model==2?1:2;
    return KICK_FIRST+24*group+8*(phase-1)+angle;
}
static int service_pose(int weapon,int frame,int angle){
    int p=aim_profile(weapon);
    return p<0?handle_pose(held_model(weapon),8+frame,angle):
        STEP_FIRST+SERVICE_BASE+p*96+frame*8+angle;
}
static unsigned service_period(int weapon){
    static const unsigned duration[]={112,192,176,160,184,120,128,144,208};
    int p=aim_profile(weapon);
    return p<0?128:duration[p];
}
static int weapon_move(const struct Thing *t,int angle,int weapon,int aiming,int phase){
    int id=t->ThingOffset,uid=t->U.UPerson.UniqueID,model=held_model(weapon);
    Handling *h=hands+id;
    Uint32 now=render_anim_turn;
    if(!h->valid || h->uid!=uid || now-h->seen>1024)
        *h=(Handling){.valid=1,.uid=uid,.weapon=weapon};
    h->seen=now;
    if(h->weapon!=weapon){
        *h=(Handling){.valid=1,.uid=uid,.weapon=weapon,.seen=now,.raising=1,.start=now};
    }
    if(!model || gait[id].stage>=0){h->raising=h->raised=h->lowering=0;return -1;}
    if(phase || aiming)h->lowering=0;
    if(phase){
        h->raising=0;h->raised=1;
        return standing_kick(model,phase,angle);
    }
    if(aiming && !h->raised && !h->raising){h->raising=1;h->start=now;}
    if(h->raising){
        unsigned frame=(now-h->start)/128;
        if(frame<8)return handle_pose(model,frame,angle);
        h->raising=0;h->raised=1;
    }
    if(!h->raised)return -1;
    if(aiming)return handle_pose(model,7,angle);
    if(!h->lowering){
        h->lowering=1;h->start=now;
        // A short burst or a long refire delay warrants a handling cycle.
        h->service=recoil[id].uid==uid && recoil[id].weapon==weapon &&
            now-recoil[id].turn<=1536 && (recoil[id].burst>=3 || t->U.UPerson.WeaponTurn>=4);
    }
    unsigned age=now-h->start;
    if(h->service){
        unsigned period=service_period(weapon);
        if(age<12*period)return service_pose(weapon,age/period,angle);
        age-=12*period;
    }
    if(age<1024)return handle_pose(model,7-age/128,angle);
    h->raised=h->lowering=0;
    return -1;
}
static int handling_fixture(int *weapon){
    static const int arms[]={WEP_BEAM,WEP_UZI,WEP_MINIGUN,WEP_LASER};
    int slot=shape_count%4,i=(frames-80)/2;
    *weapon=arms[slot];
    int model=held_model(*weapon),a=3;
    if(i<8)return handle_pose(model,i,a);
    if(i<12)return standing_kick(model,kick_phase(i-8),a);
    if(i<24)return handle_pose(model,i-4,a);
    if(i<32)return handle_pose(model,7,a);
    if(i<38)return handle_pose(model,20+(slot%2)*6+i-32,a);
    if(i<46)return handle_pose(model,7-(i-38),a);
    return SIDE_FIRST+(slot%2)*96+8*SDL_min(i-46,11)+a;
}
