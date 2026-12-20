// SPDX-License-Identifier: GPL-2.0-or-later
// Native UMod remains authoritative. Only the optional drive can be interrupted.
static const int drive_cost[]={4,5,7,3,6};
static int clinic_zone=2,clinic_level=1,clinic_confirm;
static int implant_level(int a,int z){return cybmod_level(arc_mods(a),z);}
static int drive_state(int a,int z){
    if(!implant_level(a,z))return 0;
    Augment *c=aug+staff_id(a);
    if(c->recovery[z])return 1;
    if(bus[a].fault[z])return 2;
    if(!(c->enabled&(1<<z)))return 3;
    return (bus[a].online&(1<<z))?5:4;
}
static int drive_level(int a,int z){
    return a>=0 && drive_state(a,z)==5?implant_level(a,z):0;
}
static void drive_pulse(int a,struct Thing *t){
    Bus *b=bus+a;
    Augment *c=aug+staff_id(a);
    b->online=0;
    int total=0,mask=0;
    for(int z=0;z<5;z++){
        int n=implant_level(a,z);
        if(n && (c->enabled&(1<<z)) && !c->recovery[z] && !b->fault[z]){
            total+=drive_cost[z]+n;mask|=1<<z;
        }
    }
    // Preserve a tenth of the battery. Suspend the bank as a unit.
    if(total && t->U.UPerson.Energy>=total+t->U.UPerson.MaxEnergy/10){
        t->U.UPerson.Energy-=total;b->online=mask;
    }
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
    }
}
void cyber_stride(struct Thing *t,int *dx,int *dz){
    if(!(t->Flag&TngF_PlayerAgent) || (t->Flag&TngF_InVehicle))return;
    int n=drive_level(career_slot(t),MODGRP_LEGS);
    if(n){*dx=*dx*(100+5*n)/100;*dz=*dz*(100+5*n)/100;}
}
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
    if(!n)return;
    Bus *b=bus+a;
    int severity=SDL_min(100,loss*100/SDL_max(1,t->U.UPerson.MaxHealth));
    b->stress[z]+=1+severity;
    if(b->stress[z]>=9+3*n){
        b->stress[z]=0;b->fault[z]=SDL_min(160,48+severity*3);
        b->online&=~(1<<z);
    }
}
static int cyber_visual(int a){
    int state=0;
    for(int z=0;z<5;z++)state|=drive_state(a,z)<<(3*z);
    return state|((bus[a].clock&63)<<15);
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
        refresh_equip_list=1;
        if(!verify && (selected_agent==a || selected_agent==4))mod_draw_update_on_change(type);
    }
    return NULL;
}
static void clinic_select(void){
    clinic_confirm=0;arc_msg="";
    int cur=arc_roster(arc_agent)?implant_level(arc_agent,clinic_zone):0;
    clinic_level=SDL_min(clinic_zone==4?4:3,cur+1);
}
static void clinic_key(SDL_Keycode k){
    int enter=k==SDLK_RETURN || k==SDLK_KP_ENTER;
    if(!enter)clinic_confirm=0;
    arc_msg="";
    if(k==SDLK_LEFT || k==SDLK_RIGHT){
        arc_agent=(arc_agent+(k==SDLK_LEFT?3:1))%4;arc_select();clinic_select();return;
    }
    if(!arc_roster(arc_agent))return;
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
    }
    if(enter){
        const char *err=clinic_order(clinic_confirm);
        if(err){arc_msg=err;clinic_confirm=0;}
        else if(!clinic_confirm)clinic_confirm=1;
        else {clinic_select();arc_msg="INTERVENTO ESEGUITO - RECUPERO IN MISSIONE";}
    }
}
