// SPDX-License-Identifier: GPL-2.0-or-later
// In city mode damage and ignition advance on the simulation clock.
static float room_age(const Wing *w){
    return w->body.fire.born?(env_tick-w->body.fire.born)*1.35f:
        (render_anim_turn-w->start)/256.f*1.35f;
}
static unsigned room_seed(unsigned seed,int l,int side,int k){
    return mix_citizen(seed+l*131+side*7+k);
}
static void damage_contents(Wing *w,int hp,int peak){
    Ruin *r=&w->body;
    if(!r->solo || peak<=0)return;
    float now=room_age(w);
    for(int l=0;l<r->box.levels;l++)for(int i=0;i<6;i++){
        unsigned seed=room_seed(r->seed,l,i/3,i%3);
        float *due=&r->damage[l*6+i];
        int resistance=16+(seed>>9)%58;
        if(*due || 100*(peak-hp)<resistance*peak)continue;
        float exposed=r->release[l][r->solo-1]+24;
        *due=SDL_max(exposed,now)+3+(seed%19);
    }
}
typedef struct {float crush,heat,steam,arc,light,age;int kind,empty;} Fault;
static Fault room_fault(float now,float due,unsigned seed){
    Fault f={.kind=(seed>>12)%4,.light=1};
    if(!due || now<due)return f;
    float age=now-due;
    f.age=age;
    f.crush=ease_break(age/8);
    int tick=(int)age;
    unsigned noise=mix_citizen(seed+tick);
    f.light=(tick<45 && (noise&7)>3)?.87f:.12f;
    if(age<40 && (tick<4 || (noise%11)<3))f.arc=1;
    if(f.kind==3)f.steam=ease_break(age/5)*(1-ease_break((age-104)/47));
    if(f.kind!=3 && ((seed>>3)%3==0 || f.kind==0))
        f.heat=ease_break((age-9)/12)*(1-ease_break((age-109)/50));
    return f;
}
