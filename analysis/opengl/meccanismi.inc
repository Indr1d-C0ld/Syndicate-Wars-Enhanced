// SPDX-License-Identifier: GPL-2.0-or-later
// One heat history per agent and weapon. All evolution is evaluated
// from shot timestamps, independent of camera culling and draw frequency.
typedef struct {
    int uid,valid;
    Uint32 last;
    float heat,speed,angle;
} Mechanism;
static Mechanism mechanisms[THINGS_LIMIT][9];
static float coast(float speed,float dt){
    return speed*(1-expf(-.19f*dt))/.19f;
}
static float cooled(float heat,float dt){
    return SDL_max(0.f,heat-.029f*dt);
}
static void heat_shot(int id,int uid,int profile,Uint32 now){
    static const float gain[]={.177f,.215f,.274f,.237f,.184f,.163f,.195f,.26f,.31f};
    if(profile<0 || id<=0 || id>=THINGS_LIMIT)return;
    Mechanism *m=&mechanisms[id][profile];
    if(!m->valid || m->uid!=uid || (Sint32)(now-m->last)<0)
        *m=(Mechanism){.uid=uid};
    else if(m->last==now)return;
    float dt=(now-m->last)/256.f;
    m->angle=fmodf(m->angle+coast(m->speed,dt),8.f);
    m->speed=SDL_min(2.75f,m->speed*expf(-.19f*dt)+1.2f);
    m->heat=SDL_min(1.f,cooled(m->heat,dt)+gain[profile]);
    m->valid=1;m->last=now;
}
static int weapon_surface(const struct Thing *t,int weapon,int *pose){
    int id=t->ThingOffset,uid=t->U.UPerson.UniqueID,p=aim_profile(weapon);
    if(p<0 || id<=0 || id>=THINGS_LIMIT || *pose<STEP_FIRST)return 0;
    Uint32 now=aim_test?(Uint32)frames*128:render_anim_turn;
    if(aim_test && aim_tick()==0)heat_shot(id,uid,p,now);
    Mechanism *m=&mechanisms[id][p];
    int active=m->valid && m->uid==uid && (Sint32)(now-m->last)>=0;
    float dt=active?(now-m->last)/256.f:1000.f;
    int heat=lrintf(255*cooled(m->heat,dt));
    int rotor=active?((int)(m->angle+coast(m->speed,dt))&7):0;
    int bolt=dt>=3?0:lrintf(3*sinf(dt*1.04719755f));
    int pulse=(now/96+uid)&7;
    int base=STEP_FIRST+RECOIL_BASE+AIM_MINI*64;
    if(p==AIM_MINI && *pose>=base && *pose<base+64)
        *pose=STEP_FIRST+ROTOR_BASE+64*rotor+(*pose-base);
    if(aim_test==3 && !(frames&1))fprintf(stderr,
        "GL mechanism frame=%d slot=%d profile=%d heat=%d rotor=%d bolt=%d pulse=%d pose=%d\n",
        frames,shape_count+1,p,heat,rotor,bolt,pulse,*pose);
    // Low 13 bits of wear remain available to damage and atlas indexing.
    int phase=p==AIM_MINI?rotor:p>=AIM_LASER?pulse:bolt;
    return (heat<<13)|(phase<<21)|((p+1)<<24);
}
