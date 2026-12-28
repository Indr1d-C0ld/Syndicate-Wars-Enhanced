// SPDX-License-Identifier: GPL-2.0-or-later
// Configuration and wear follow the person. Live cycle timers follow the sortie.
static const int bench_types[]={WEP_UZI,WEP_MINIGUN,WEP_LONGRANGE,WEP_LASER,WEP_ELLASER,WEP_BEAM};
static const int bench_damage[]={DMG_UZI,DMG_MINIGUN,DMG_LONGRANGE,DMG_LASER,DMG_ELLASER,DMG_BEAM};
static const int bench_capacity[]={16,30,5,8,7,6},gain_heat[]={94,84,290,232,242,285};
static const int lock_time[]={18,30,96,22,24,28};
static int bench_cursor,bench_confirm;
enum { READY_GUN,FEED_GUN,VENT_GUN,JAM_GUN };
static int bench_index(int w){
    for(int j=0;j<BENCH_COUNT;j++)if(bench_types[j]==w)return j;
    return -1;
}
static Tuning *tuning(int a,int j){return bench[staff_id(a)]+j;}
static int mag_size(int j,Tuning g){return bench_capacity[j]+(g.fitting==2?(bench_capacity[j]+1)/2:0);}
static int feed_time(int j,Tuning g){return lock_time[j]+(g.fitting==2?7:0);}
static int heat_gain(int j,Tuning g){return gain_heat[j]+(g.load?23:0)+(g.fitting==3?42:0);}
static int bench_bonus(Tuning g,int hard){
    return (g.fitting==3?10:0)+(g.load==1?(hard?35:-12):g.load==2?(hard?-22:18):0);
}
static void begin_service(GunCycle *s,int kind,int ticks){
    s->delay=s->period=ticks;s->reason=kind;s->stamp=render_anim_turn;
}
static int needs_followup(const GunCycle *s,int capacity){
    return s->reason!=FEED_GUN && (s->feed_after_vent || s->used>=capacity);
}
static int cooling_rate(int a,int j,Tuning g){
    return (g.fitting==1?21:10)+(j<2 && expertise(a,1)?4:0)+(powered(a,CORE,3)?5:0);
}
static void service_step(GunCycle *s,int j,Tuning g,int cooling){
    s->heat=SDL_max(0,s->heat-cooling);
    if(s->delay && !--s->delay){
        if(s->reason==FEED_GUN)s->used=0;
        if(s->reason==VENT_GUN)s->heat=SDL_min(s->heat,175);
        int reload=needs_followup(s,mag_size(j,g));
        s->feed_after_vent=0;
        s->reason=READY_GUN;
        if(reload)begin_service(s,FEED_GUN,feed_time(j,g));
    }
}
static void workshop_step(int a){
    for(int j=0;j<BENCH_COUNT;j++){
        GunCycle *s=cycle_gun[a]+j;
        if(!s->heat && !s->delay)continue;
        Tuning g=*tuning(a,j);
        service_step(s,j,g,cooling_rate(a,j,g));
    }
}
int workshop_blocked(struct Thing *p,int w){
    int j=bench_index(w);
    if(j<0)return 0;
    int a=career_slot(p);
    return a>=0 && cycle_gun[a][j].delay>0;
}
static int jam_threshold(int a,int j){return j==2 && expertise(a,4)?700:550;}
static void apply_shot(int a,int j,Tuning *g,GunCycle *s){
    s->heat=SDL_min(1000,s->heat+heat_gain(j,*g));
    s->used++;
    g->wear=SDL_min(1000,g->wear+2+(j>=2?4:0)+(g->fitting==3?3:0)+(g->load && !expertise(a,5)?1:0));
    // Deterministic failure accumulator. Never consume the simulation RNG.
    s->jam+=SDL_max(0,(int)g->wear-jam_threshold(a,j));
    if(s->heat>=1000)begin_service(s,VENT_GUN,32);
    else if(s->jam>=2800){s->jam-=2800;begin_service(s,JAM_GUN,26+(j==2?80:0));}
    else if(s->used>=mag_size(j,*g))begin_service(s,FEED_GUN,feed_time(j,*g));
}
void workshop_fired(struct Thing *p,int w){
    int a=career_slot(p),j=bench_index(w);
    if(a<0 || j<0 || p->U.UPerson.CurrentWeapon!=w)return;
    Tuning *g=tuning(a,j);GunCycle *s=cycle_gun[a]+j;
    apply_shot(a,j,g,s);
}
typedef struct {int shots,reason,steps;} BurstEstimate;
// Worst thermal case: no cooling between rounds. Never mutate the live gun.
static BurstEstimate burst_from(int a,int j,Tuning g,GunCycle s){
    int shots=0,capacity=mag_size(j,g);
    while(!s.delay && shots<capacity){
        apply_shot(a,j,&g,&s);
        shots++;
    }
    int steps=s.delay;
    if(needs_followup(&s,capacity))steps+=feed_time(j,g);
    return (BurstEstimate){shots,s.reason,steps};
}
static BurstEstimate burst_estimate(int a,int j){
    return burst_from(a,j,*tuning(a,j),cycle_gun[a][j]);
}
typedef struct {int remaining,heat;BurstEstimate burst;} ServiceForecast;
// Hold the current cooling bonuses constant until the weapon is ready.
static ServiceForecast forecast_cycle(int a,int j,Tuning g,GunCycle s){
    int cooling=cooling_rate(a,j,g);
    while(s.delay>0)service_step(&s,j,g,cooling);
    return (ServiceForecast){mag_size(j,g)-s.used,s.heat,burst_from(a,j,g,s)};
}
static ServiceForecast after_service(int a,int j){
    return forecast_cycle(a,j,*tuning(a,j),cycle_gun[a][j]);
}
short workshop_damage(struct Thing *src,struct Thing *dst,short hp,ushort type){
    if(!src || !dst || src==dst || hp<=0 || src->Type!=TT_PERSON)return hp;
    int j=bench_index(src->U.UPerson.CurrentWeapon);
    if(j<0 || bench_damage[j]!=type)return hp;
    int a=career_slot(src);
    if(a<0 || (dst->Type==TT_PERSON && career_slot(dst)>=0))return hp;
    int hard=dst->Type==TT_VEHICLE || dst->Type==TT_BUILDING;
    if(!hard && dst->Type!=TT_PERSON)return hp;
    return SDL_clamp((hp*(100+bench_bonus(*tuning(a,j),hard))+50)/100,1,32767);
}
int workshop_vector(struct Thing *src,int w){
    int a=career_slot(src),j=bench_index(w);
    if(a<0 || j<0)return 4;
    Tuning g=*tuning(a,j);
    return (g.load==1?6:g.load==2?3:4)+(g.fitting==3);
}
static Trace *workshop_trace(struct Thing *t,int w,int x,int y,int z,int ex,int ey,int ez){
    int a=career_slot(t),j=bench_index(w);
    if(a<0 || j<0 || !fx_active)return NULL;
    static unsigned serial;
    Trace *q=record_trace(0x10000+(++serial&65535),shot_look(0,w),
        (PanelPoint){x,y*8.f,z},(PanelPoint){ex,ey*8.f,ez});
    q->owner=t->ThingOffset;q->uid=t->U.UPerson.UniqueID;q->load=tuning(a,j)->load;
    return q;
}
static int weapon_details(const struct Thing *t){
    int a=career_slot(t);
    if(a<0)return 0;
    int j=bench_index(t->U.UPerson.CurrentWeapon);
    if(j<0)return 0;
    Tuning g=*tuning(a,j);
    GunCycle *s=cycle_gun[a]+j;
    return g.fitting|(g.load<<2)|(s->heat<<4)|(s->reason<<14)|((g.wear/125)<<16);
}
// The native charge flag stays set through trigger release until the shot
// resolves. A held trigger alone also occurs during ordinary automatic fire.
static int shot_charge(const struct Thing *t){
    if(!t || !(t->Flag&TngF_WepCharging) || bench_index(t->U.UPerson.CurrentWeapon)<3)return -1;
    return SDL_clamp((int)t->U.UPerson.WeaponTimer,0,15);
}
// Only manual orders need an available operator. Passive cooling and work
// already in progress continue while the agent is unable to handle the gun.
static const char *service_restriction(const struct Thing *t){
    if(t && (t->Flag2&TgF2_ExistsOffMap))return "AGENTE FUORI MAPPA - SOLO CONSULTAZIONE";
    if(t && (t->Flag2&TgF2_KnockedOut))return "AGENTE PRIVO DI SENSI - SOLO CONSULTAZIONE";
    if(!t || !arc_active() || t->Health<=0 || (t->Flag&TngF_InVehicle))return "MANUTENZIONE DISPONIBILE A PIEDI";
    if(shot_charge(t)>=0)return "COLPO IN CARICA - ESC PER RIPRENDERE IL GIOCO";
    return NULL;
}
static int service_frame(const struct Thing *t,int weapon){
    int a=career_slot(t),j=bench_index(weapon);
    if(a<0 || j<0)return -1;
    GunCycle *s=cycle_gun[a]+j;
    if(!s->delay || service_restriction(t))return -1;
    hands[t->ThingOffset].start=s->stamp;
    int frame=(s->period-s->delay)*12/s->period;
    if(s->reason==VENT_GUN)return SDL_min(3,SDL_min(frame,11-frame));
    if(s->reason==JAM_GUN)return frame%4;
    return frame;
}
static int repair_cost(Tuning g){return g.wear*2;}
// Only equipped, worn weapons enter the quote. The Dossier pauses play.
// Low bits select weapons. A budget quote can be edited without ever
// converting its threshold prices into full repairs.
enum { REPAIR_TO_LIMIT=1<<BENCH_COUNT, REPAIR_BUDGET=2<<BENCH_COUNT,
       REPAIR_ROWS=REPAIR_TO_LIMIT-1, REPAIR_MODES=REPAIR_TO_LIMIT|REPAIR_BUDGET };
static int repair_target(int a,int j,int mask){
    return mask&REPAIR_TO_LIMIT?jam_threshold(a,j):0;
}
typedef struct { int mask,count,cost; } RepairQuote;
static RepairQuote repair_quote(int a,int mask){
    RepairQuote q={0};
    for(int j=0;j<BENCH_COUNT;j++){
        if(!(mask&(1<<j)) || !arm_amount(a,bench_types[j]))continue;
        Tuning item=*tuning(a,j);
        int target=repair_target(a,j,mask);
        if(item.wear<=target)continue;
        item.wear-=target;
        int cost=repair_cost(item);
        q.mask|=mask&REPAIR_MODES;
        q.mask|=1<<j;q.count++;q.cost+=cost;
    }
    return q;
}
// Every intervention brings exactly one weapon back to its own threshold.
// Cheapest first maximises the number covered and keeps the most credits.
static int budget_repairs(int a,int cursor,long credits){
    int prices[BENCH_COUNT],mask=REPAIR_TO_LIMIT|REPAIR_BUDGET;
    for(int i=0;i<BENCH_COUNT;i++)prices[i]=repair_quote(a,mask|(1<<i)).cost;
    for(;;){
        int next=-1;
        for(int i=0;i<BENCH_COUNT;i++){
            if(!prices[i] || prices[i]>credits)continue;
            if(next<0 || prices[i]<prices[next] || (prices[i]==prices[next] && i==cursor))next=i;
        }
        if(next<0)return mask;
        mask|=1<<next;
        credits-=prices[next];
        prices[next]=0;
    }
}
static int priority_repairs(int a){
    int mask=0;
    for(int j=0;j<BENCH_COUNT;j++)
        if(tuning(a,j)->wear>jam_threshold(a,j))mask|=1<<j;
    return mask;
}
enum { VENT_MIN_HEAT=600, VENT_EARLY_TIME=20 };
static const char *handling_error(int a,int j){
    struct Thing *t=arc_person(a);
    const char *restriction=service_restriction(t);
    if(restriction)return restriction;
    if(t->U.UPerson.CurrentWeapon!=bench_types[j] || !arm_amount(a,bench_types[j]))return "SELEZIONA L'ARMA IN MANO";
    return NULL;
}
static int can_queue_reload(int a,int j){
    GunCycle *s=cycle_gun[a]+j;
    return s->reason==VENT_GUN && s->delay && s->used>0 &&
        s->used<mag_size(j,*tuning(a,j)) && !handling_error(a,j);
}
static const char *service_error(int a,int j,int vent){
    const char *err=handling_error(a,j);
    if(err)return err;
    GunCycle *s=cycle_gun[a]+j;
    if(s->delay)return "ATTENDI LA FINE DEL BLOCCO";
    if(vent)return s->heat<VENT_MIN_HEAT?"CALORE INFERIORE AL 60%":NULL;
    if(!s->used)return "CARICA COMPLETA";
    return NULL;
}
// Preview and execution start the same operation on a copy or on the live gun.
static void start_field_service(GunCycle *s,int j,Tuning g,SDL_Keycode key){
    if(key==SDLK_f)begin_service(s,FEED_GUN,feed_time(j,g));
    else begin_service(s,VENT_GUN,VENT_EARLY_TIME);
    s->feed_after_vent=key==SDLK_c;
}
static ServiceForecast preview_service(int a,int j,SDL_Keycode key){
    Tuning g=*tuning(a,j);
    GunCycle s=cycle_gun[a][j];
    start_field_service(&s,j,g,key);
    return forecast_cycle(a,j,g,s);
}
static int bench_in_hand(int a){
    struct Thing *t=arc_person(a);
    if(!t)return -1;
    int j=bench_index(t->U.UPerson.CurrentWeapon);
    return j>=0 && arm_amount(a,bench_types[j])?j:-1;
}
// The paused workshop and the live shortcuts use the same eligibility
// checks, timers and optional follow-up. Neither path switches weapons.
static const char *request_service(int a,int j,SDL_Keycode key){
    if(key==SDLK_q){
        if(can_queue_reload(a,j)){
            GunCycle *s=cycle_gun[a]+j;
            s->feed_after_vent=!s->feed_after_vent;
        }
        return NULL;
    }
    const char *err=service_error(a,j,key!=SDLK_f);
    if(!err && key==SDLK_c)err=service_error(a,j,0);
    if(!err)start_field_service(cycle_gun[a]+j,j,*tuning(a,j),key);
    return err;
}
static int controlled_agent(void);
static int field_service_key(const SDL_KeyboardEvent *key){
    int mod=key->keysym.mod;
    SDL_Keycode sym=key->keysym.sym;
    if(key->type!=SDL_KEYDOWN || (sym!=SDLK_F4 && sym!=SDLK_F5 && sym!=SDLK_F6) ||
       !(mod&KMOD_SHIFT) || (mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI|KMOD_MODE)) ||
       !execute_commands || !(ingame.Flags&TngF_ProgressAction))return 0;
    int a=controlled_agent();
    if(a<0)return 0;
    if(sym==SDLK_F4){
        if(!key->repeat)weapon_monitor=!weapon_monitor;
        return 1;
    }
    int j=bench_in_hand(a);
    if(j<0)return 0;
    if(!key->repeat){
        int cooling=cycle_gun[a][j].reason==VENT_GUN;
        request_service(a,j,sym==SDLK_F5?SDLK_v:cooling?SDLK_q:SDLK_f);
    }
    return 1;
}
static void bench_key(SDL_Keycode k){
    if(k==SDLK_q){
        request_service(arc_agent,bench_cursor,k);
        return;
    }
    // Inspection only. Never change weapons or disturb a repair quote.
    if(k==SDLK_u){
        int j=bench_in_hand(arc_agent);
        if(j>=0){bench_cursor=j;arc_msg="";}
        return;
    }
    int yes=k==SDLK_RETURN || k==SDLK_KP_ENTER;
    int previous=bench_confirm;
    int pending=yes?previous:0;
    bench_confirm=0;
    arc_msg="";
    if(k==SDLK_UP || k==SDLK_DOWN){bench_cursor=(bench_cursor+(k==SDLK_UP?5:1))%BENCH_COUNT;return;}
    int j=bench_cursor,a=arc_agent;
    if(!arc_roster(a)){arc_msg="POSTO VACANTE";return;}
    if((k==SDLK_f || k==SDLK_v || k==SDLK_c) && ingame.DisplayMode==DpM_ENGINEPLY){
        const char *err=request_service(a,j,k);
        if(err)arc_msg=err;
        return;
    }
    if(!arc_shop()){arc_msg="MODIFICHE SOLO IN EQUIPAGGIAMENTO";return;}
    if(k==SDLK_b){
        if(!repair_quote(a,REPAIR_ROWS|REPAIR_TO_LIMIT).count){arc_msg="NESSUNA ARMA OLTRE LA SOGLIA";return;}
        bench_confirm=budget_repairs(a,j,ingame.Credits);
        return;
    }
    if(k>=SDLK_1 && k<=SDLK_6){
        // A partial quote must never turn into a full repair by accident.
        bench_confirm=previous;
        if((previous&REPAIR_TO_LIMIT) && !(previous&REPAIR_BUDGET))return;
        int bit=1<<(k-SDLK_1);
        if(!repair_quote(a,bit|(previous&REPAIR_MODES)).count){
            arc_msg="NESSUNA REVISIONE DISPONIBILE PER QUESTA RIGA";
            return;
        }
        bench_confirm=previous^bit;
        if(!bench_confirm)arc_msg="PREVENTIVO ANNULLATO";
        return;
    }
    if(k==SDLK_t || k==SDLK_g || (yes && pending)){
        if(pending && !(pending&REPAIR_ROWS)){bench_confirm=pending;return;}
        int mask=k==SDLK_g?priority_repairs(a):REPAIR_ROWS;
        RepairQuote q=repair_quote(a,pending?pending:mask);
        if(!q.count){arc_msg=k==SDLK_g?"NESSUNA ARMA OLTRE LA SOGLIA":"NESSUNA ARMA DA REVISIONARE";return;}
        if(!yes){bench_confirm=q.mask;return;}
        if(q.mask!=pending){arc_msg="DOTAZIONE CAMBIATA - RIPETI REVISIONE";return;}
        if(ingame.Credits<q.cost){
            if(pending&REPAIR_BUDGET)bench_confirm=pending;
            arc_msg="CREDITI INSUFFICIENTI";return;
        }
        ingame.Credits-=q.cost;ingame.Expenditure+=q.cost;
        for(int i=0;i<BENCH_COUNT;i++)if(q.mask&(1<<i))tuning(a,i)->wear=repair_target(a,i,q.mask);
        arc_msg=q.mask&REPAIR_TO_LIMIT?"USURA RIDOTTA ALLA SOGLIA":"REVISIONE COMPLETATA";
        return;
    }
    if(!arm_amount(a,bench_types[j])){arc_msg="ARMA NON IN DOTAZIONE";return;}
    Tuning *g=tuning(a,j);
    if(k==SDLK_a)g->fitting=(g->fitting+1)%4;
    if(k==SDLK_m)g->load=(g->load+1)%3;
    if(k==SDLK_s){
        bench_confirm=repair_quote(a,(1<<j)|REPAIR_TO_LIMIT).mask;
        if(!bench_confirm)arc_msg="USURA ENTRO LA SOGLIA";
    }
    if(k==SDLK_r){
        if(g->wear)bench_confirm=1<<j;
        else arc_msg="ARMA IN PERFETTO STATO";
    }
}
