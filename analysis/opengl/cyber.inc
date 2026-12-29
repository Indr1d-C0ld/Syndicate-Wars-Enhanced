// SPDX-License-Identifier: GPL-2.0-or-later
// Native UMod remains authoritative. Only the optional drive can be interrupted.
static int drive_state(int a,int z){
    if(!implant_level(a,z))return 0;
    Augment *c=aug+staff_id(a);
    if(body_of(a)->wear[z]>=100)return 6;
    if(c->recovery[z])return 1;
    if(bus[a].fault[z])return 2;
    if(!(c->enabled&(1<<z)))return 3;
    return (bus[a].online&(1<<z))?5:4;
}
static int drive_level(int a,int z){
    return a>=0 && drive_state(a,z)==5?implant_level(a,z):0;
}
static int eye_fixture(void){
    return verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_EYE_TEST");
}
// A world draw may be presented after changing control or restoring power.
// Prepare only visible native pixels if any deployed agent has thermal optics.
static int thermal_equipped(void){
    if(!arc_active() || ingame.DisplayMode!=DpM_ENGINEPLY)return 0;
    for(int a=0;a<4;a++)if(arc_person(a) && body_of(a)->fitted[EYES]==1)return 1;
    return 0;
}
static int prepare_native_heat(void){
    return eye_fixture() || thermal_equipped();
}
static int controlled_agent(void){
    if(!arc_active() || ingame.DisplayMode!=DpM_ENGINEPLY || local_player_no>=PLAYERS_LIMIT)return -1;
    for(int a=0;a<4;a++){
        struct Thing *t=arc_person(a);
        if(t && t->Health>0 && (unsigned)t->ThingOffset==players[local_player_no].DirectControl[0])return a;
    }
    return -1;
}
static int field_vision(void){
    int a=controlled_agent();
    if(a<0 || bus[a].plain_view || !drive_level(a,MODGRP_BRAIN))return 0;
    return body_of(a)->fitted[EYES];
}
static int toggle_visor(int a){
    if(a<0 || !body_of(a)->fitted[EYES])return 0;
    bus[a].plain_view=!bus[a].plain_view;
    return 1;
}
// Leave native F10 and Ctrl+F10 alone. The field key follows direct control,
// independently of the Dossier selection and the pinned power monitor.
static int field_visor_key(const SDL_KeyboardEvent *key){
    int mod=key->keysym.mod;
    if(key->type!=SDL_KEYDOWN || key->keysym.sym!=SDLK_F10 || !(mod&KMOD_SHIFT) ||
       (mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI|KMOD_MODE)) || !execute_commands)return 0;
    int a=controlled_agent();
    if(key->repeat)return a>=0 && body_of(a)->fitted[EYES];
    return toggle_visor(a);
}
static int ocular_mode(void){
    if(eye_fixture())return frames==60?1:frames==120?2:frames==180?3:0;
    return field_vision();
}
static int bio_pose(const struct Thing *t){
    int a=career_slot(t);
    if(a<0)return 0;
    return (powered(a,ARMS,1)?1:0) | (body_of(a)->trauma[0]?2:0) | (powered(a,SHELL,3)?4:0);
}
typedef struct { int mask, cost, demand; } PulsePlan;
static const int reserve_pct[]={10,25,50};
// Energy is integral. Keep the smallest whole amount that meets the
// selected percentage, including the native 1536 and 2048 energy banks.
static int drive_reserve(int a,const struct Thing *t){
    return (t->U.UPerson.MaxEnergy*reserve_pct[bus[a].reserve_mode]+99)/100;
}
static int drive_margin(int a,const struct Thing *t){
    return SDL_max(0,t->U.UPerson.Energy-drive_reserve(a,t));
}
// A chest battery reduces the draw of the other sockets in this set only.
static int bank_cost(int a,int mask,const int costs[5]){
    int total=0;
    for(int z=0;z<5;z++)if(mask&(1<<z))total+=costs[z];
    if((mask&(1<<MODGRP_CHEST)) && body_of(a)->fitted[CORE]==2)
        total-=(total-costs[MODGRP_CHEST])/5;
    return total;
}
// Preview and simulation share eligibility, discounts and the reserve floor.
static PulsePlan active_plan_after_ticks(int a,const struct Thing *t,int ticks){
    const Bus *b=bus+a;
    const Augment *c=aug+staff_id(a);
    int costs[5]={0},mask=0;
    for(int z=0;z<5;z++){
        if(b->solo && b->solo!=z+1)continue;
        int n=implant_level(a,z);
        if(n && body_of(a)->wear[z]<100 && (c->enabled&(1<<z)) && c->recovery[z]<=ticks && b->fault[z]<=ticks){
            costs[z]=circuit_cost(a,z,n);mask|=1<<z;
        }
    }
    int demand=bank_cost(a,mask,costs),available=drive_margin(a,t);
    if(demand<=available)return (PulsePlan){mask,demand,demand};
    // With no second choice this retains the original all-or-primary rule.
    // Do not spend spare energy on circuits the player did not prioritise.
    if(b->priority){
        int first=b->priority-1,second=b->secondary-1;
        if(second>=0 && costs[first] && costs[second]){
            int pair=(1<<first)|(1<<second);
            int draw=bank_cost(a,pair,costs);
            if(draw<=available)return (PulsePlan){pair,draw,demand};
        }
        if(costs[first] && costs[first]<=available)return (PulsePlan){1<<first,costs[first],demand};
        if(second>=0 && costs[second] && costs[second]<=available)
            return (PulsePlan){1<<second,costs[second],demand};
    }
    return (PulsePlan){0,0,demand};
}
static PulsePlan plan_after_ticks(int a,const struct Thing *t,int ticks){
    return bus[a].standby && !bus[a].one_pulse?(PulsePlan){0}:active_plan_after_ticks(a,t,ticks);
}
static PulsePlan pulse_plan(int a,const struct Thing *t){
    return plan_after_ticks(a,t,0);
}
static int ticks_to_pulse(int a){
    // Timers decrease before the pulse on the step with clock % 16 == 0.
    return 1+((0u-bus[a].clock)&15u);
}
static void drive_pulse(int a,struct Thing *t){
    PulsePlan plan=pulse_plan(a,t);
    // A missed opportunity must not trigger an unexpected later charge.
    bus[a].one_pulse=0;
    bus[a].online=plan.mask;
    t->U.UPerson.Energy-=plan.cost;
}
static void cyber_step(void){
    if(!arc_active() || ingame.DisplayMode!=DpM_ENGINEPLY || !execute_commands ||
       !(ingame.Flags&TngF_ProgressAction) || ((ingame.Flags&GamF_Unkn0004) && (gameturn&15)))return;
    for(int a=0;a<4;a++){
        struct Thing *t=arc_person(a);
        if(!t)continue;
        workshop_step(a);
        Bus *b=bus+a;
        Augment *c=aug+staff_id(a);
        for(int z=0;z<5;z++){
            if(c->recovery[z])c->recovery[z]--;
            if(b->fault[z])b->fault[z]--;
        }
        if(!(b->clock++&15))drive_pulse(a,t);
        if(!(b->clock&31) && powered(a,CORE,1) && t->Health>0 && t->Health*5<t->U.UPerson.MaxHealth*3)t->Health++;
        if(!(b->clock&63) && powered(a,BLOOD,1)){
            Anatomy *p=body_of(a);
            for(int z=0;z<5;z++)if(p->wear[z] && p->wear[z]<100)p->wear[z]--;
        }
    }
}
void cyber_stride(struct Thing *t,int *dx,int *dz){
    if(!(t->Flag&TngF_PlayerAgent) || (t->Flag&TngF_InVehicle))return;
    int a=career_slot(t);
    int speed=100+5*drive_level(a,MODGRP_LEGS)-stride_penalty(a);
    if(a>=0){
        speed-=trauma_penalty(a,MODGRP_LEGS);
        if(powered(a,MOTOR,2) && t->U.UPerson.Energy*2>t->U.UPerson.MaxEnergy)speed+=12;
        if(powered(a,SPINE,2) && drive_level(a,MODGRP_LEGS))speed+=5;
    }
    if(speed!=100){*dx=*dx*speed/100;*dz=*dz*speed/100;}
}
static int stress_limit(int level){return 9+3*level;}
// The original damage call provides direction, not a skeletal contact point.
void cyber_trauma(struct Thing *t,int prior,int type,int vx,int vy,int vz){
    int a=career_slot(t),loss=prior-t->Health;
    if(a<0 || loss<1 || t->Health<=0)return;
    float d=hypotf(vx,vz),angle=t->U.UPerson.Angle*.7853981634f;
    float side=fabsf(vx*cosf(angle)-vz*sinf(angle));
    int z=type==DMG_ELLASER || type==DMG_ELSTRAND?MODGRP_BRAIN:
        type==DMG_LASER || type==DMG_BEAM?MODGRP_EPIDERM:
        vy<-.24f*d?MODGRP_LEGS:side>.68f*d?MODGRP_ARMS:MODGRP_CHEST;
    int n=implant_level(a,z);
    Bus *b=bus+a;
    int severity=SDL_min(100,loss*100/SDL_max(1,t->U.UPerson.MaxHealth));
    if((z==0 && powered(a,MOTOR,1)) || (z==3 && powered(a,SPINE,1)))severity/=2;
    Anatomy *p=body_of(a);
    if(severity>=15){
        p->trauma[z]=SDL_min(3,p->trauma[z]+1);
        b->injured|=1<<z;
        p->scars|=1<<z;
    }
    if(!n)return;
    if(z==3){
        int duration=powered(a,BLOOD,2)?8:16;
        for(int j=0;j<5;j++)if(j!=z && (b->online&(1<<j))){
            b->fault[j]=SDL_max(b->fault[j],duration);b->online&=~(1<<j);
        }
    }
    b->stress[z]+=1+severity;
    if(b->stress[z]>=stress_limit(n)){
        b->stress[z]=0;b->fault[z]=SDL_min(160,48+severity*3);
        if(powered(a,MIND,2))b->fault[z]=b->fault[z]*3/4;
        p->wear[z]=SDL_min(100,p->wear[z]+2+severity/4);
        b->online&=~(1<<z);
    }
}
static int cyber_visual(int a){
    int state=0;
    for(int z=0;z<5;z++)state|=drive_state(a,z)<<(3*z);
    int mods=0;
    for(int b=0;b<BRANCHES;b++)if(body_of(a)->fitted[b])mods|=1<<socket_for[b];
    return state|((bus[a].clock&63)<<15)|(mods<<21)|(body_of(a)->scars<<26);
}
extern TbBool __real_player_cryo_add_cybmod(ushort,ubyte);
TbBool __wrap_player_cryo_add_cybmod(ushort a,ubyte type){
    TbBool ok=__real_player_cryo_add_cybmod(a,type);
    if(ok && a<32 && arc_active() && ingame.DisplayMode==DpM_PURPLEMNU){
        int z=cybmod_group_type(type);
        if(z<5)aug[staff_id(a)].recovery[z]=64+32*cybmod_version(type);
    }
    return ok;
}
extern TbBool mod_draw_update_on_change(ushort);
static const char *clinic_order(int apply){
    int a=arc_agent,z=clinic_zone;
    if(!arc_active() || ingame.DisplayMode!=DpM_PURPLEMNU || screentype!=SCRT_CRYO)
        return "INTERVENTI SOLO IN CRIOLABORATORIO";
    if(!arc_roster(a) || local_player_no>=PLAYERS_LIMIT)return "POSTO VACANTE";
    int type=cybmod_type(z,clinic_level);
    if(clinic_level<=implant_level(a,z))return "SELEZIONA UN LIVELLO SUPERIORE";
    if(!is_research_cymod_completed(type))return "RICERCA INCOMPLETA";
    if(z!=MODGRP_CHEST && !implant_level(a,MODGRP_CHEST))return "INSTALLA PRIMA IL TORACE";
    if(!check_mod_allowed_to_flags(arc_mods(a),type))return "TORACE NON COMPATIBILE";
    int cost=10*mod_defs[type].Cost;
    if(ingame.Credits<cost)return "CREDITI INSUFFICIENTI";
    if(apply){
        if(!player_cryo_add_cybmod(a,type))return "INTERVENTO ANNULLATO";
        ingame.Credits-=cost;ingame.Expenditure+=cost;
        surgery(a,z);body_of(a)->wear[z]=0;
        refresh_equip_list=1;
        if(!verify && (selected_agent==a || selected_agent==4))mod_draw_update_on_change(type);
    }
    return NULL;
}
static int clinic_compare,clinic_board;
typedef struct {int cost,stride,damage;long balance;} CareQuote;
static CareQuote care_quote(int op){
    int a=arc_agent,z=clinic_zone,cost=clinic_cost(op);
    int left=wounds[staff_id(a)],grade=body_of(a)->trauma[z];
    int general=op==LOCAL_OP?0:stride_penalty(a);
    int local=op==PHYSIO_OP?0:trauma_penalty(a,z);
    if(op==PHYSIO_OP && left)general/=left;
    if(op==LOCAL_OP && grade)local/=grade;
    if(op==PLAN_OP){
        general=left?general/left*care_plan.physio:0;
        local=grade?local/grade*care_plan.local:0;
    }
    return (CareQuote){cost,general+(z==MODGRP_LEGS?local:0),
        z==MODGRP_ARMS?local:0,ingame.Credits-cost};
}
static void clinic_select(void){
    clinic_board=clinic_compare=0;
    clinic_confirm=0;arc_msg="";
    if(clinic_lab)lab_select();
    int cur=arc_roster(arc_agent)?implant_level(arc_agent,clinic_zone):0;
    clinic_level=SDL_min(clinic_zone==4?4:3,cur+1);
}
// Walk the current squad in descending trauma order, then by agent and zone.
static void clinic_triage(void){
    int order[4*5],count=0,next=0;
    for(int grade=3;grade>0;grade--)
        for(int a=0;a<4;a++)if(arc_roster(a))
            for(int z=0;z<5;z++)if(body_of(a)->trauma[z]==grade){
                order[count++]=5*a+z;
                if(!clinic_lab && a==arc_agent && z==clinic_zone)next=count;
            }
    if(!count){arc_msg="NESSUN TRAUMA LOCALE IN SQUADRA";return;}
    int id=order[next%count];
    if(arc_agent!=id/5){arc_agent=id/5;arc_select();}
    clinic_lab=0;clinic_zone=id%5;clinic_select();
    arc_msg="G  TRAUMA SUCCESSIVO IN ORDINE DI GRAVITA";
}
// Only the choices are reversible. Never restore credits, treatment effects,
// the patient's identity or the view currently used to compare outcomes.
typedef struct {int local,physio,ceiling;} CareEdit;
enum {CARE_UNDO=16};
static CareEdit care_history[CARE_UNDO+1];
static int care_cursor,care_last;
static int care_editable(void){
    return clinic_confirm==PLAN_OP && arc_active() && ingame.DisplayMode==DpM_PURPLEMNU &&
           screentype==SCRT_CRYO && arc_roster(arc_agent) && care_matches(arc_agent,clinic_zone);
}
static void care_restore(int index){
    CareEdit e=care_history[index];
    care_plan.local=e.local;care_plan.physio=e.physio;care_plan.ceiling=e.ceiling;
    care_cursor=index;
}
static void care_edit(int local,int physio,int ceiling){
    if(!care_editable() || (local==care_plan.local && physio==care_plan.physio &&
                            ceiling==care_plan.ceiling))return;
    if(care_cursor==CARE_UNDO){
        memmove(care_history,care_history+1,CARE_UNDO*sizeof *care_history);
        care_cursor--;
    }
    care_last=care_cursor+1;
    care_history[care_last]=(CareEdit){local,physio,ceiling};
    care_restore(care_last);
}
static void care_adjust(int row,int delta){
    int value=row?care_plan.physio:care_plan.local;
    int max=row?care_plan.left:care_plan.grade;
    value=delta?SDL_clamp(value+delta,0,max):(value+1)%(max+1);
    care_edit(row?care_plan.local:value,row?value:care_plan.physio,care_plan.ceiling);
}
// Compare the same unit quotes used in the treatment table. Leave credits
// unspent if another session would not improve the requested outcome.
typedef struct {int local,physio,gain,cost;} CareChoice;
static int care_better(CareChoice pick,CareChoice best){
    // A fresh hit can prevent local recovery on victory. Prefer local
    // treatment for equal benefit and price. Keep the first slot on a tie.
    return pick.gain>best.gain || (pick.gain==best.gain && (pick.cost<best.cost ||
           (pick.cost==best.cost && pick.local>best.local)));
}
// Quote a particular patient without changing the open draft or selection.
static CareChoice care_best_for(int a,int z,int damage,long budget){
    CareChoice best={0};
    CarePlan p=care_start(a,z);
    int local=p.grade?trauma_penalty(a,z)/p.grade:0;
    int physio=p.left?stride_penalty(a)/p.left:0;
    for(int l=0;l<=p.grade;l++)for(int f=0;f<=p.left;f++){
        int cost=care_price(l,f);
        if(cost>budget)continue;
        int gain=damage?(z==MODGRP_ARMS?l*local:0):(z==MODGRP_LEGS?l*local:0)+f*physio;
        CareChoice pick={l,f,gain,cost};
        if(care_better(pick,best))best=pick;
    }
    return best;
}
static CareChoice care_best(int damage){
    return care_editable()?care_best_for(arc_agent,clinic_zone,damage,care_budget()):(CareChoice){0};
}
// Keep the live shortcuts and the paused Dossier on the same commands.
// The pin belongs to one squad slot and survives a change of direct control.
static int pin_monitor(int a){
    int pin=!bus[a].monitor;
    for(int i=0;i<4;i++)bus[i].monitor=pin && i==a;
    return pin;
}
static int monitored_agent(void){
    for(int a=0;a<4;a++)if(bus[a].monitor){
        const struct Thing *t=arc_person(a);
        if(t && t->Health>0)return a;
    }
    return -1;
}
static const char *power_command(int a,SDL_Keycode k){
    Bus *b=bus+a;
    if(k==SDLK_s){
        b->one_pulse=0;
        b->standby=!b->standby;
        return b->standby?"SOSPENSIONE DAL PROSSIMO IMPULSO":"RIPRESA DAL PROSSIMO IMPULSO";
    }
    if(!b->standby)return "PREMI S PER SOSPENDERE I CIRCUITI";
    b->one_pulse=!b->one_pulse;
    return b->one_pulse?"UN SOLO IMPULSO IN CODA":"IMPULSO SINGOLO ANNULLATO";
}
static int field_power_key(const SDL_KeyboardEvent *key){
    int mod=key->keysym.mod;
    SDL_Keycode k=key->keysym.sym;
    if(key->type!=SDL_KEYDOWN || (k!=SDLK_F1 && k!=SDLK_F2 && k!=SDLK_F3) ||
       !(mod&KMOD_SHIFT) || (mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI|KMOD_MODE)) ||
       !execute_commands || !(ingame.Flags&TngF_ProgressAction) ||
       !arc_active() || ingame.DisplayMode!=DpM_ENGINEPLY)return 0;
    // Never redirect a command to the current agent when the pin disappears.
    int a=k==SDLK_F1?controlled_agent():monitored_agent();
    if(a<0 || (k==SDLK_F3 && !bus[a].standby))return 0;
    if(!key->repeat){
        if(k==SDLK_F1)pin_monitor(a);
        else power_command(a,k==SDLK_F2?SDLK_s:SDLK_u);
    }
    return 1;
}
static void clinic_key(SDL_Keycode k){
    if(k==SDLK_m){
        if(!arc_person(arc_agent))return;
        int pin=pin_monitor(arc_agent);
        arc_msg=pin?"MONITOR INNESTI SUL CAMPO - M PER NASCONDERE":"MONITOR INNESTI NASCOSTO";
        return;
    }
    int enter=k==SDLK_RETURN || k==SDLK_KP_ENTER;
    if(k==SDLK_p && arc_active() && ingame.DisplayMode==DpM_PURPLEMNU &&
       screentype==SCRT_CRYO && arc_roster(arc_agent)){
        int cancel=clinic_confirm==PLAN_OP;
        clinic_confirm=clinic_compare=0;arc_msg="";
        if(cancel)return;
        care_plan=care_start(arc_agent,clinic_zone);
        if(!care_plan.grade && !care_plan.left){arc_msg="NESSUNA TERAPIA NECESSARIA";return;}
        care_cursor=care_last=0;
        care_history[0]=(CareEdit){0};
        clinic_confirm=PLAN_OP;
        return;
    }
    if(clinic_confirm==PLAN_OP){
        if(k==SDLK_8 || k==SDLK_KP_8 || k==SDLK_9 || k==SDLK_KP_9){
            int index=care_cursor+((k==SDLK_8 || k==SDLK_KP_8)?-1:1);
            if(index>=0 && index<=care_last && care_editable())care_restore(index);
            return;
        }
        if(k==SDLK_7 || k==SDLK_KP_7){
            if(care_plan.forecast || (arc_roster(arc_agent) && care_matches(arc_agent,clinic_zone)))
                care_plan.forecast=!care_plan.forecast;
            return;
        }
        if(k==SDLK_1 || k==SDLK_KP_1){care_adjust(0,0);return;}
        if(k==SDLK_2 || k==SDLK_KP_2){care_adjust(1,0);return;}
        if(k==SDLK_5 || k==SDLK_KP_5 || k==SDLK_6 || k==SDLK_KP_6 || k==SDLK_b){
            care_edit(care_plan.local,care_plan.physio,
                      k==SDLK_b?0:care_limit_step(k==SDLK_6 || k==SDLK_KP_6));
            return;
        }
        if(k==SDLK_3 || k==SDLK_KP_3 || k==SDLK_4 || k==SDLK_KP_4){
            CareChoice best=care_best(k==SDLK_4 || k==SDLK_KP_4);
            if(best.gain)care_edit(best.local,best.physio,care_plan.ceiling);
            return;
        }
        if(enter && arc_roster(arc_agent) && care_matches(arc_agent,clinic_zone)){
            int cost=clinic_cost(PLAN_OP);
            if(!cost || cost>care_budget())return;
        }
    }
    if(k==SDLK_q && arc_roster(arc_agent) && ingame.DisplayMode==DpM_PURPLEMNU && screentype==SCRT_CRYO){
        clinic_compare=!clinic_compare;clinic_confirm=0;arc_msg="";return;
    }
    if(enter && clinic_compare)return;
    clinic_compare=0;
    if(!enter)clinic_confirm=0;
    arc_msg="";
    if(k==SDLK_g){clinic_triage();return;}
    if(!arc_roster(arc_agent))return;
    if(k==SDLK_o && arc_person(arc_agent)){
        if(!toggle_visor(arc_agent)){arc_msg="NESSUN VISORE INSTALLATO";return;}
        arc_msg=bus[arc_agent].plain_view?"VISTA BASE - CONSUMO INVARIATO":"VISORE ABILITATO - RICHIEDE ENERGIA NEURALE";
        return;
    }
    if((k==SDLK_s || k==SDLK_u) && arc_person(arc_agent)){
        arc_msg=power_command(arc_agent,k);
        return;
    }
    if(k==SDLK_b && arc_person(arc_agent)){
        Bus *b=bus+arc_agent;
        b->reserve_mode=(b->reserve_mode+1)%SDL_arraysize(reserve_pct);
        arc_msg="RISERVA DAL PROSSIMO IMPULSO";
        return;
    }
    if(k==SDLK_p || k==SDLK_i || k==SDLK_2 || k==SDLK_KP_2){
        if(!arc_person(arc_agent)){arc_msg="COMANDO DISPONIBILE IN MISSIONE";return;}
        Bus *b=bus+arc_agent;
        int slot=clinic_zone+1;
        if(k==SDLK_p && b->priority==slot){
            b->priority=b->secondary=0;arc_msg="PRIORITA ANNULLATE";return;
        }
        if(k==SDLK_i && b->solo==slot){
            b->solo=0;arc_msg="GRUPPO DAL PROSSIMO IMPULSO";return;
        }
        if(!implant_level(arc_agent,clinic_zone) || !(aug[staff_id(arc_agent)].enabled&(1<<clinic_zone))){
            arc_msg="ATTIVA PRIMA IL CIRCUITO CON SPAZIO";return;
        }
        if(k==SDLK_i){
            b->solo=slot;arc_msg="ISOLAMENTO DAL PROSSIMO IMPULSO";
        }else if(k==SDLK_p){
            if(b->secondary==slot)b->secondary=b->priority;
            b->priority=slot;arc_msg="PRIORITA DAL PROSSIMO IMPULSO";
        }else if(!b->priority)arc_msg="SCEGLI PRIMA LA PRIORITA CON P";
        else if(b->priority==slot)arc_msg="SCEGLI UN ALTRO CIRCUITO PER LA SECONDA PRIORITA";
        else{
            b->secondary=b->secondary==slot?0:slot;
            arc_msg=b->secondary?"SECONDA PRIORITA DAL PROSSIMO IMPULSO":"SECONDA PRIORITA ANNULLATA";
        }
        return;
    }
    if(k==SDLK_l){clinic_lab=!clinic_lab;clinic_select();return;}
    if(k==SDLK_v){clinic_view=(clinic_view+1)%3;return;}
    if(k==SDLK_c){clinic_layer=(clinic_layer+1)%4;return;}
    if(k==SDLK_z){clinic_zoom=!clinic_zoom;return;}
    if(k==SDLK_r || k==SDLK_h || k==SDLK_f || k==SDLK_t || (clinic_lab && k==SDLK_e) || (enter && (clinic_confirm>=2 || clinic_lab))){
        int apply=enter && clinic_confirm>=2;
        int op=apply?clinic_confirm:k==SDLK_r?FIX_OP:k==SDLK_h?REHAB_OP:k==SDLK_f?PHYSIO_OP:k==SDLK_t?LOCAL_OP:k==SDLK_e?RESEARCH_OP:FIT_OP;
        const char *err=lab_order(op,apply);
        clinic_confirm=err || apply?0:op;
        if(err)arc_msg=err;
        else if(apply)arc_msg=op==RESEARCH_OP?"PROGETTO SVILUPPATO":"INTERVENTO COMPLETATO";
        return;
    }
    if(clinic_lab && k!=SDLK_SPACE){
        if(k==SDLK_UP || k==SDLK_DOWN){branch=(branch+(k==SDLK_UP?7:1))%BRANCHES;clinic_select();}
        int count=branch_count(branch)+1;
        if(k==SDLK_PLUS || k==SDLK_EQUALS || k==SDLK_KP_PLUS)choice=(choice+1)%count;
        if(k==SDLK_MINUS || k==SDLK_KP_MINUS)choice=(choice+count-1)%count;
        return;
    }
    if(k==SDLK_UP || k==SDLK_DOWN){
        clinic_zone=(clinic_zone+(k==SDLK_UP?4:1))%5;clinic_select();
    }
    if(k==SDLK_PLUS || k==SDLK_EQUALS || k==SDLK_KP_PLUS)
        clinic_level=SDL_min(clinic_zone==4?4:3,clinic_level+1);
    if(k==SDLK_MINUS || k==SDLK_KP_MINUS)clinic_level=SDL_max(1,clinic_level-1);
    if(k==SDLK_SPACE){
        if(!implant_level(arc_agent,clinic_zone)){arc_msg="NESSUN INNESTO INSTALLATO";return;}
        int bit=1<<clinic_zone;
        aug[staff_id(arc_agent)].enabled^=bit;
        bus[arc_agent].online&=~bit;
        if(bus[arc_agent].solo==clinic_zone+1)bus[arc_agent].solo=0;
        if(bus[arc_agent].priority==clinic_zone+1)bus[arc_agent].priority=bus[arc_agent].secondary=0;
        if(bus[arc_agent].secondary==clinic_zone+1)bus[arc_agent].secondary=0;
    }
    if(enter){
        const char *err=clinic_order(clinic_confirm);
        if(err){arc_msg=err;clinic_confirm=0;}
        else if(!clinic_confirm)clinic_confirm=1;
        else {clinic_select();arc_msg="INTERVENTO ESEGUITO - RECUPERO IN MISSIONE";}
    }
}
