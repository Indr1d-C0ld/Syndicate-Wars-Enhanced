// SPDX-License-Identifier: GPL-2.0-or-later
// One representative contact per fragment shower, one per large object.
// Store the first impact separately from the resting footprint.
enum { STREET_FALLS=192, FALL_LIFE=300 };
typedef struct {
    PanelPoint hit,stop;
    unsigned born,due,rest;
    int owner,type,hot,landed,solid;
    float radius;
} StreetFall;
static StreetFall street_falls[STREET_FALLS];
static struct {int planned,hits,heavy,solid,glass,blocked,injury,shield,lit,heated;unsigned hash;} fallout;
static void reset_falls(void){
    memset(street_falls,0,sizeof street_falls);
    memset(&fallout,0,sizeof fallout);
}
static void schedule_fall(const Spill *s,int owner,unsigned launch,int hot){
    for(int i=0;i<STREET_FALLS;i++){
        StreetFall *f=street_falls+i;
        if(f->born)continue;
        *f=(StreetFall){.born=launch,.due=launch+(unsigned)ceilf(s->time[1]),
            .rest=launch+(unsigned)ceilf(s->time[3]),.owner=owner,.type=s->type,
            .hot=hot,.radius=SDL_clamp(s->size*1.35f,12.f,46.f),
            .hit=spill_pose(s,s->time[1]).pos,.stop=spill_pose(s,s->time[3]).pos};
        fallout.planned++;
        return;
    }
}
static int avoid_falls(float x,float y,float z,float radius,float *vx,float *vz){
    int hits=0;
    for(int i=0;i<STREET_FALLS;i++){
        StreetFall *f=street_falls+i;
        if(!f->solid || fabsf(y-f->stop.y)>110)continue;
        hits+=deflect(x-f->stop.x,z-f->stop.z,radius+f->radius,vx,vz);
    }
    fallout.blocked+=hits>0;
    return hits;
}
static void bruise(struct Thing *t,int loss){
    if(t->Flag&TngF_Unkn00200000){
        int absorbed=SDL_min(loss,SDL_max(0,t->U.UPerson.ShieldEnergy));
        t->U.UPerson.ShieldEnergy-=absorbed;
        if(absorbed)t->U.UPerson.ShieldGlowTimer=4;
        fallout.shield+=absorbed;loss-=absorbed;
    }
    loss=SDL_min(loss,SDL_max(0,t->Health-1));
    t->Health-=loss;fallout.injury+=loss;
}
