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
static int field_vision(void){
    if(!arc_active() || ingame.DisplayMode!=DpM_ENGINEPLY || local_player_no>=PLAYERS_LIMIT)return 0;
    for(int a=0;a<4;a++){
        struct Thing *t=arc_person(a);
        if(t && (unsigned)t->ThingOffset==players[local_player_no].DirectControl[0]){
            if(bus[a].plain_view || !drive_level(a,MODGRP_BRAIN))return 0;
            return body_of(a)->fitted[EYES];
        }
    }
    return 0;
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
// Preview and simulation share the same eligibility, discount and reserve rules.
static PulsePlan active_plan_after_ticks(int a,const struct Thing *t,int ticks){
    Bus *b=bus+a;
    Augment *c=aug+staff_id(a);
    int total=0,mask=0;
    for(int z=0;z<5;z++){
        if(b->solo && b->solo!=z+1)continue;
        int n=implant_level(a,z);
        if(n && body_of(a)->wear[z]<100 && (c->enabled&(1<<z)) && c->recovery[z]<=ticks && b->fault[z]<=ticks){
            total+=circuit_cost(a,z,n);mask|=1<<z;
        }
    }
    if((mask&(1<<MODGRP_CHEST)) && body_of(a)->fitted[CORE]==2)
        total-=(total-circuit_cost(a,MODGRP_CHEST,implant_level(a,MODGRP_CHEST)))/5;
    // Only the player's chosen socket may stay powered below the bank budget.
    int demand=total;
    int available=drive_margin(a,t);
    if(total>available && b->priority && (mask&(1<<(b->priority-1)))){
        int z=b->priority-1;
        total=circuit_cost(a,z,implant_level(a,z));
        mask=1<<z;
    }
    if(!total || available<total)return (PulsePlan){0,0,demand};
    return (PulsePlan){mask,total,demand};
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
static int clinic_compare;
typedef struct {int cost,stride,damage;long balance;} CareQuote;
static CareQuote care_quote(int op){
    int a=arc_agent,z=clinic_zone,cost=clinic_cost(op);
    int left=wounds[staff_id(a)],grade=body_of(a)->trauma[z];
    int general=op==LOCAL_OP?0:stride_penalty(a);
    int local=op==PHYSIO_OP?0:trauma_penalty(a,z);
    if(op==PHYSIO_OP && left)general/=left;
    if(op==LOCAL_OP && grade)local/=grade;
    return (CareQuote){cost,general+(z==MODGRP_LEGS?local:0),
        z==MODGRP_ARMS?local:0,ingame.Credits-cost};
}
static void clinic_select(void){
    clinic_compare=0;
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
static void clinic_key(SDL_Keycode k){
    int enter=k==SDLK_RETURN || k==SDLK_KP_ENTER;
    if(k==SDLK_q && arc_roster(arc_agent) && ingame.DisplayMode==DpM_PURPLEMNU && screentype==SCRT_CRYO){
        clinic_compare=!clinic_compare;clinic_confirm=0;arc_msg="";return;
    }
    if(enter && clinic_compare)return;
    clinic_compare=0;
    if(!enter)clinic_confirm=0;
    arc_msg="";
    if(k==SDLK_LEFT || k==SDLK_RIGHT){
        arc_agent=(arc_agent+(k==SDLK_LEFT?3:1))%4;arc_select();clinic_select();return;
    }
    if(k==SDLK_g){clinic_triage();return;}
    if(!arc_roster(arc_agent))return;
    if(k==SDLK_o && arc_person(arc_agent)){
        if(!body_of(arc_agent)->fitted[EYES]){arc_msg="NESSUN VISORE INSTALLATO";return;}
        Bus *b=bus+arc_agent;
        b->plain_view=!b->plain_view;
        arc_msg=b->plain_view?"VISTA BASE - CONSUMO INVARIATO":"VISORE ABILITATO - RICHIEDE ENERGIA NEURALE";
        return;
    }
    if(k==SDLK_s && arc_person(arc_agent)){
        Bus *b=bus+arc_agent;
        b->one_pulse=0;
        b->standby=!b->standby;
        arc_msg=b->standby?"SOSPENSIONE DAL PROSSIMO IMPULSO":"RIPRESA DAL PROSSIMO IMPULSO";
        return;
    }
    if(k==SDLK_u && arc_person(arc_agent)){
        Bus *b=bus+arc_agent;
        if(!b->standby){arc_msg="PREMI S PER SOSPENDERE I CIRCUITI";return;}
        b->one_pulse=!b->one_pulse;
        arc_msg=b->one_pulse?"UN SOLO IMPULSO IN CODA":"IMPULSO SINGOLO ANNULLATO";
        return;
    }
    if(k==SDLK_b && arc_person(arc_agent)){
        Bus *b=bus+arc_agent;
        b->reserve_mode=(b->reserve_mode+1)%SDL_arraysize(reserve_pct);
        arc_msg="RISERVA DAL PROSSIMO IMPULSO";
        return;
    }
    if(k==SDLK_p || k==SDLK_i){
        if(!arc_person(arc_agent)){arc_msg="COMANDO DISPONIBILE IN MISSIONE";return;}
        Bus *b=bus+arc_agent;
        int *target=k==SDLK_i?&b->solo:&b->priority;
        if(*target==clinic_zone+1){
            *target=0;
            arc_msg=k==SDLK_i?"GRUPPO DAL PROSSIMO IMPULSO":"PRIORITA ANNULLATA";
            return;
        }
        if(!implant_level(arc_agent,clinic_zone) || !(aug[staff_id(arc_agent)].enabled&(1<<clinic_zone))){
            arc_msg="ATTIVA PRIMA IL CIRCUITO CON SPAZIO";return;
        }
        *target=clinic_zone+1;
        arc_msg=k==SDLK_i?"ISOLAMENTO DAL PROSSIMO IMPULSO":"PRIORITA DAL PROSSIMO IMPULSO";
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
        if(bus[arc_agent].priority==clinic_zone+1)bus[arc_agent].priority=0;
    }
    if(enter){
        const char *err=clinic_order(clinic_confirm);
        if(err){arc_msg=err;clinic_confirm=0;}
        else if(!clinic_confirm)clinic_confirm=1;
        else {clinic_select();arc_msg="INTERVENTO ESEGUITO - RECUPERO IN MISSIONE";}
    }
}
