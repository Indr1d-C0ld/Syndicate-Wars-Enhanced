// SPDX-License-Identifier: GPL-2.0-or-later
// Renderer-owned state. A reused thing index must never inherit a costume.
typedef struct {int uid,peak,stage,family,dead,hp,height,zone,side,type; float lateral,forward; Uint32 hit,death;} Wear;
static Wear worn[THINGS_LIMIT];
static GLint damage[128];
static int skid_test,wear_test,wear_draws,remnant_test,reaction_test;
typedef struct {
    int index,age,pixel,score,zone,type,metal,side,id,uid,size;
    Uint32 stamp;
    float dx,dy;
    unsigned seed;
} ImpactPoint;
static ImpactPoint arcs[128];
static Wear *agent_wear(const struct Thing *t){
    int id=t->ThingOffset;
    if(!combat_on || id<=0 || id>=THINGS_LIMIT || t->Type!=TT_PERSON ||
       t->SubType!=SubTT_PERS_AGENT)return NULL;
    Wear *w=worn+id;
    if(w->uid!=t->U.UPerson.UniqueID || (w->dead && t->Health>0 && !(t->Flag&TngF_Destroyed)))
        *w=(Wear){.uid=t->U.UPerson.UniqueID};
    return w;
}
void agent_hit(struct Thing *t,int prior,int type){
    Wear *w=agent_wear(t);
    if(!w || w->dead || prior<=0 || t->Health>=prior)return;
    w->peak=SDL_max(w->peak,SDL_max(prior,t->U.UPerson.MaxHealth));
    w->hp=t->Health;
    int stage=w->hp*100<=35*w->peak?3:w->hp*100<=70*w->peak?2:1;
    w->stage=SDL_max(stage,w->stage);
    w->family=type==DMG_RAP || type==DMG_LONGRANGE?1:type==DMG_LASER || type==DMG_BEAM?2:
              type==DMG_ELLASER || type==DMG_ELSTRAND?3:0;
    w->type=type;w->zone=3;w->side=0;w->lateral=w->forward=0;
    w->hit=render_anim_turn;
    if(w->hp<=0){w->dead=1;w->death=render_anim_turn;}
}
// The native callback carries a ray, not a bone. Choose a visual contact
// in the victim's local frame without consuming any simulation RNG.
void agent_impact(struct Thing *t,int prior,int type,int vx,int vy,int vz){
    Wear *w=agent_wear(t);
    if(!w || w->dead || prior<=0 || prior<=t->Health)return;
    agent_hit(t,prior,type);
    float d=hypotf(vx,vz);
    if(d>0){
        float a=t->U.UPerson.Angle*.7853981634f;
        w->lateral=(vx*cosf(a)-vz*sinf(a))/d;
        w->forward=(vx*sinf(a)+vz*cosf(a))/d;
        unsigned seed=mix_citizen((unsigned)w->uid*37u+render_anim_turn+prior*19u);
        w->side=fabsf(w->lateral)>.18f?(w->lateral>0?-1:1):(seed&1?1:-1);
        w->zone=vy<-.24f*d || seed%100<18?1:fabsf(w->lateral)>.68f || seed%100<40?2:3;
    }
    if(motion_on && !w->dead)flinch[t->ThingOffset]=(Flinch){w->uid,prior-t->Health,render_anim_turn};
}
static int reaction_pose(int model,int angle,int age,int loss,int zone,int side){
    int pose=hurt_pose(model,angle,age,loss);
    if(!limb_on || pose<0 || zone==3 || !side)return pose;
    return (12+2*(zone==1)+(side>0))*96+pose%96;
}
static int trial_wave(void){return remnant_test?(frames<126?2:3):((frames-90)/36)&3;}
static int trial_age(void){return remnant_test?(frames<126?frames-94:frames-130):(frames-90)%36-4;}
static int trial_zone(void){
    static const int zones[]={3,2,1,2};
    return zones[trial_wave()];
}
static int trial_side(void){return (trial_wave()==3?1:-1)*(wear_draws%2?1:-1);}
static void blast_direction(const struct Thing *,Wear *);
static int fall_pose(const struct Thing *t,int angle){
    Wear *w=agent_wear(t);
    if(!fall_on || !w || (t->Flag&TngF_InVehicle))return -1;
    if(skid_test && frames>=110){
        int step=SDL_min(11,(frames-110)/4);
        if(step_on && wear_draws==1)return SIDE_FIRST+96+8*step+angle;
        return 768+96*(wear_draws%4)+8*step+angle;
    }
    if(wear_test && frames>=170)
        return 768+96*(wear_draws%4)+8*SDL_min(11,(frames-170)/4)+angle;
    if(!w->dead)return -1;
    if(!w->forward && !w->lateral)blast_direction(t,w);
    unsigned step=(render_anim_turn-w->death)/256;
    if(step_on && fabsf(w->lateral)>.707107f)
        return SIDE_FIRST+96*(w->lateral>0)+8*SDL_min(step,11u)+angle;
    return 768+96*w->family+8*SDL_min(step,11u)+angle;
}
static unsigned costume_mods(const struct Thing *t){
    return (wear_test || limb_test)?(wear_draws%4==0?0:0x46db):t->U.UPerson.UMod.Mods&32767;
}
static void start_wear(const struct Thing *t,int pose,int civil,int angle){
    int slot=shape_count;
    damage[slot]=0;arcs[slot].age=-1;
    Wear *w=civil?NULL:agent_wear(t);
    if(!w)return;
    int stage=w->stage,family=w->family,age=(render_anim_turn-w->hit)/128;
    if(wear_test){
        family=wear_draws++%4;
        stage=frames<96?0:frames<128?1:frames<148?2:3;
        age=frames-(frames>=170?170:frames>=148?148:128);
    }
    int zone=w->zone,side=w->side,type=w->type;
    float a=angle*.7853981634f;
    float dx=w->lateral*cosf(a)+w->forward*sinf(a);
    float dy=.5f*(w->lateral*sinf(a)-w->forward*cosf(a));
    unsigned seed=mix_citizen(w->hit+37u*w->uid);
    if(limb_test && frames>=90){
        static const int types[]={DMG_UZI,DMG_RAP,DMG_LASER,DMG_ELLASER};
        zone=trial_zone();side=trial_side();family=trial_wave();
        type=types[family];age=trial_age()<0?-1:trial_age()/2;
        stage=age>=0?2:0;dx=-side;dy=-.15f;seed=37u*wear_draws++;
    }
    damage[slot]=stage|(family<<2);
    int tail=(!limb_test || remnant_test) && !wear_test && (family==3 || stage>=2);
    if(!skid_test && stage && age>=0 && age<(tail?72:12) && (!wear_test || (stage>=2 && costume_mods(t)))){
        arcs[slot]=(ImpactPoint){.id=t->ThingOffset,.uid=w->uid,.size=bh*5/4,
            .stamp=limb_test?(Uint32)(frames-trial_age())*(reaction_test?192:64):w->hit,.index=pose,.age=age,.zone=wear_test?0:zone,.type=type,
            .side=side*lrintf(100*cosf(a)),.dx=dx,.dy=dy,.seed=seed};
    }
}
// Pick a visible implant texel after occlusion. No sparks on bare clothing.
static void arc_point(int i){
    Shape s=shapes[i];
    int k=(s.pose&127)-1;
    if(k<0 || k>=shape_count || arcs[k].age<0)return;
    int mask=body_zones[arcs[k].index][s.v/4][s.u/4];
    unsigned mods=(unsigned)identities[k]>>8;
    ImpactPoint *h=arcs+k;
    int zone=mask&7;
    // Bit 7 follows the struck limb and the coat panel in front of it.
    if(h->index>=56+1152 && h->index<56+STEP_FIRST){
        if(!(mask&128))return;
    }else if(zone<1 || zone>5 || (h->zone && zone!=h->zone))return;
    int metal=zone>=1 && zone<=5 && ((mods>>(3*(zone-1)))&7)!=0;
    if(!metal && !h->zone)return;
    int score=(zone==3?512:zone==2?384:256)-abs(s.u-128)-abs(s.v-112);
    if(h->zone){
        zone=h->zone;
        int u=128+h->side*(zone==2?32:zone==1?17:0)/100;
        score=512+256*metal-abs(s.u-u)-abs(s.v-(zone==1?202:zone==2?124:91));
    }
    if(score>h->score){h->score=score;h->pixel=i;h->metal=metal;}
}
