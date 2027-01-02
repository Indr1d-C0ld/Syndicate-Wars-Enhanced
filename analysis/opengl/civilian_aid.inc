// SPDX-License-Identifier: GPL-2.0-or-later
// A helpful runner spends one of the ordinary witness slots on a wounded
// neighbour. At most one companion can influence the runner's pace.
static int civil_aid_priority(const struct Thing *runner,const struct Thing *peer){
    int max_hp=peer->U.UPerson.MaxHealth;
    return peer->Health>0 && peer->Health<max_hp && max_hp<=32767 &&
        civil_profile(runner)==CIV_HELPFUL;
}
static void civil_offer_aid(int runner,int peer){
    CivilFlight *f=civil_flights+runner,*p=civil_flights+peer;
    if(f->peer || !f->running || !p->running || p->cause!=CIV_WITNESS ||
       !civil_aid_priority(things+runner,things+peer))return;
    f->peer=peer;f->peer_uid=p->uid;
    civil_stats.aids++;
}
static void civil_aid_stride(struct Thing *t,int *dx,int *dz){
    CivilFlight *f=civil_flights+t->ThingOffset;
    if(!f->peer)return;
    struct Thing *peer=things+f->peer;
    CivilFlight *p=civil_flights+f->peer;
    if(env_tick-f->born>=24 || !p->running || p->uid!=f->peer_uid ||
       peer->Type!=TT_PERSON || peer->U.UPerson.UniqueID!=f->peer_uid ||
       !(peer->Flag&TngF_DangerFlee) || peer->U.UPerson.OnFace || civil_protected(peer) ||
       (peer->Flag&(TngF_Persuaded|TngF_Destroyed|TngF_InVehicle|TngF_PlayerAgent|TngF_WepRecoil)) ||
       (peer->Flag2&(TgF2_ExistsOffMap|TgF2_KnockedOut)) || !civil_aid_priority(t,peer)){
        f->peer=0;return;
    }
    NavPoint here=nav_pos(t),other=nav_pos(peer),danger={f->x,f->z},fire;
    float gap=nav_dist(here,other);
    if(gap>=384 || !city_index(here.x,here.z) || !civil_visible(here,other) ||
       !civil_visible(other,danger)){
        f->peer=0;return;
    }
    // Let a trailing companion catch up only while both are heading out
    // together. Never turn around, stop, or slow down near live danger.
    int turn=abs(t->U.UPerson.RecoilDir-peer->U.UPerson.RecoilDir);
    if(gap<=96 || SDL_min(turn,256-turn)>32 || nav_dist(here,danger)<416 ||
       (here.x-danger.x)*(*dx)+(here.z-danger.z)*(*dz)<=0 ||
       (here.x-other.x)*(*dx)+(here.z-other.z)*(*dz)<=0 ||
       (env_live && civil_fire_threat(t,&fire)))return;
    int qx=*dx/4,qz=*dz/4;
    if(!qx && !qz)return;
    *dx-=qx;*dz-=qz;
    civil_stats.paced++;
}
