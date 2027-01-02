// SPDX-License-Identifier: GPL-2.0-or-later
#include <stdarg.h>
#include "dossier.inc"
#include "dossier_pixels.inc"
// Keep the same four slots above the portrait, scanner and weapon list.
static SDL_Rect agent_rect(int a){return (SDL_Rect){61+39*a,46,36,18};}
static int worst_trauma(int a){
    const Anatomy *p=body_of(a);
    int worst=-1;
    for(int z=0;z<5;z++)
        if(p->trauma[z] && (worst<0 || p->trauma[z]>p->trauma[worst]))worst=z;
    return worst;
}
static void draw_agent_picker(void){
    label(16,47,1,142,"AGENTE");
    label(16,56,1,staff_edit?39:45,staff_edit?"BLOCCO":"DX INN.");
    for(int a=0;a<4;a++){
        SDL_Rect r=agent_rect(a);
        int x=r.x,y=r.y,selected=arc_agent==a,occupied=arc_roster(a);
        ink(x,y,r.w,r.h,selected?166:20);
        edge(x,y,r.w,r.h,selected?174:occupied?43:32);
        if(selected)ink(x+1,y+r.h-2,r.w-2,1,174);
        label(x+4,y+5,1,selected?15:occupied?142:43,"%02d",a+1);
        if(!occupied){ink(x+21,y+8,8,1,43);continue;}
        int injury=worst_trauma(a)>=0,rest=wounds[staff_id(a)]!=0;
        if(!injury && !rest){
            int h=trim(a);
            ink(x+22,y+3,6,6,h+9);ink(x+23,y+3,4,1,h+14);
            ink(x+22,y+5,6,2,17);ink(x+23,y+5,4,1,15);
            ink(x+21,y+10,8,1,h+14);ink(x+19,y+11,12,3,h+8);
            ink(x+24,y+10,2,4,19);
        }
        if(injury){
            int cx=x+(rest?21:25);
            ink(cx-3,y+7,7,3,222);ink(cx-1,y+5,3,7,222);
        }
        if(rest){
            int cx=x+(injury?30:25);
            ink(cx-3,y+4,7,1,254);ink(cx-3,y+12,7,1,254);
            for(int j=0;j<=3;j++){
                ink(cx-j,y+8-j,1,1,254);ink(cx+j,y+8-j,1,1,254);
                ink(cx-j,y+8+j,1,1,254);ink(cx+j,y+8+j,1,1,254);
            }
            ink(cx-2,y+11,5,1,254);
        }
    }
}
#include "career_ui.inc"
#include "cyber_ui.inc"
#include "workshop_ui.inc"
// Render and hit-test the same rectangles, leaving the gutters inactive.
static SDL_Rect arc_tab_rect(int i){return (SDL_Rect){150+97*i,9,94,23};}
static SDL_Rect arc_group_rect(int i){return (SDL_Rect){16,87+20*i,154,19};}
static SDL_Rect arc_badge_rect(int i){return (SDL_Rect){184+110*(i%4),87+75*(i/4),104,70};}
static void arc_frame(void){
    ink(0,0,AW,AH,17);
    for(int y=0;y<AH;y+=4)ink(0,y,AW,1,18);
    for(int x=0;x<AW;x+=20)ink(x,0,1,AH,18);
    ink(0,0,AW,42,19);ink(0,40,AW,2,168);
    for(int i=0;i<5;i++)ink(16+i*4,24-i*3,3,7+i*3,138+i);
    label(45,13,2,15,"DOSSIER");

    for(int i=0;i<5;i++){
        SDL_Rect r=arc_tab_rect(i);
        int x=r.x;
        ink(x,r.y,r.w,r.h,i==arc_tab?166:20);
        label(x+7,17,1,i==arc_tab?15:28,i==4?"05  OFFICINA":i==3?"04  INNESTI":i==2?"03  CARRIERA":i?"02  SQUADRA":"01  TRAGUARDI");
        if(i==arc_tab)ink(x,30,94,2,174);
    }
    ink(0,329,640,31,19);ink(0,329,640,1,166);
    // Reserve a strip under the tabs so alerts never displace field controls.
    if(staff_fault || arc_fault || arc_dirty){
        ink(0,32,AW,12,19);ink(0,44,AW,1,staff_fault || arc_fault?222:254);
        if(staff_fault)label(14,35,1,222,"SLOT %d   %s",staff_fault_slot,
            staff_fault==STAFF_WRITE_FAILED?"CARRIERA NON SALVATA":"DATI CARRIERA NON DISPONIBILI");
        int x=staff_fault?344:14;
        if(arc_fault)label(x,35,1,222,"PROFILO NON LETTO - SCRITTURA BLOCCATA");
        else if(arc_dirty)label(x,35,1,254,"PROFILO IN ATTESA DI SALVATAGGIO");
    }
}
// Compare by unlock time, then by badge number for simultaneous awards.
static int award_before(int a,int b){
    return archive.date[a]<archive.date[b] || (archive.date[a]==archive.date[b] && a<b);
}
static void award_history(int direction){
    int current=arc_group*8+arc_choice,best=-1;
    if(!archive.date[current])direction=0;
    for(int id=0;id<BADGES;id++){
        if(!archive.date[id])continue;
        if(direction<0 && !award_before(id,current))continue;
        if(direction>0 && !award_before(current,id))continue;
        if(best<0 || (direction>0?award_before(id,best):award_before(best,id)))best=id;
    }
    if(best>=0){arc_group=best/8;arc_choice=best%8;}
}
// Consuming a toast advances arc_read, but the session order remains intact.
static int session_index(int id){
    for(int i=arc_write-1;i>=0;i--)if(arc_queue[i]==id)return i;
    return -1;
}
static void session_previous(void){
    if(!arc_write)return;
    int index=session_index(arc_group*8+arc_choice);
    int id=arc_queue[index>0?index-1:arc_write-1];
    arc_group=id/8;arc_choice=id%8;
}
static void draw_awards(void){
    int g=arc_group,id=g*8+arc_choice,h=hues[g]*16,got=archive.date[id]!=0,n=arc_count(0,BADGES);
    label(17,57,2,15,"TRAGUARDI");
    label(159,62,1,142,"%02d / %02d",n,BADGES);
    ink(221,62,402,6,36);ink(221,62,402*n/BADGES,6,139);
    for(int j=0;j<11;j++){
        SDL_Rect r=arc_group_rect(j);
        int y=r.y;
        ink(r.x,y,r.w,r.h,j==g?h+5:19);ink(r.x,y,3,r.h,hues[j]*16+10);
        label(25,y+7,1,j==g?15:29,"%02d  %s",j+1,groups[j]);
        label(143,y+7,1,j==g?15:43,"%d/8",arc_count(j*8,8));
    }
    for(int j=0;j<8;j++){
        SDL_Rect r=arc_badge_rect(j);
        int x=r.x,y=r.y,num=g*8+j;
        ink(x,y,r.w,r.h,archive.date[num]?h+2:33);edge(x,y,r.w,r.h,j==arc_choice?h+14:37);
        if(j==arc_choice){ink(x,y,14,2,h+15);ink(x+90,y+68,14,2,h+15);}
        label(x+6,y+6,1,archive.date[num]?h+13:40,"%02d",num+1);
        badge(x+20,y+3,2,num,archive.date[num]!=0);
        if(archive.date[num] && session_index(num)>=0)label(x+92,y+6,1,254,"N");
    }
    ink(184,242,434,63,19);ink(184,242,3,63,h+12);
    label(197,251,1,h+14,"%s / %02d",groups[g],id+1);
    label(197,265,2,got?15:28,"%s",got?titles[id]:"RISERVATO");
    label(197,289,1,got?46:42,"%s",got?reasons[id]:"Icona e obiettivo nascosti fino allo sblocco");
    if(got){
        int rank=1;
        for(int i=0;i<BADGES;i++)if(archive.date[i] && award_before(i,id))rank++;
        label(415,251,1,142,"SBLOCCO %02d / %02d",rank,n);
        time_t t=archive.date[id];struct tm stamp;
        if(localtime_r(&t,&stamp))label(547,251,1,29,"%02d.%02d.%04d",stamp.tm_mday,stamp.tm_mon+1,stamp.tm_year+1900);
    }
    label(16,335,1,arc_write?254:45,"N  SBLOCCHI DELLA SESSIONE  %02d",arc_write);
    if(arc_read<arc_write)
        label(254,335,1,254,"D  CHIUDI AVVISI IN CODA  %02d",arc_write-arc_read);
    else label(254,335,1,45,"NESSUN AVVISO IN CODA");
    label(16,349,1,142,"Q E CATEGORIA   FRECCE SELEZIONA   U ULTIMO   J K CRONOLOGIA   TAB SQUADRA   ESC CHIUDI");
}
static const char *gun_label(int w){
    const char *name=weapon_codename(w);
    return name && *name?name:"---";
}
static int kit_first=1;
static void draw_squad(void){
    const Kit *plan=&kit_edit()->plan;
    const char *status=kit_plan(0);
    draw_agent_picker();
    label(230,52,1,143,"< > AGENTE");
    int changes=kit_changes();
    if(changes)label(317,52,1,254,"BOZZE %02d/12",changes);
    label(414,52,1,29,"CREDITI   %ld",ingame.Credits);
    for(int j=0;j<3;j++){
        int x=16+j*112;
        ink(x,84,108,22,j==arc_slot?166:20);
        int changed=kit_changed(&kit_edits[arc_agent][j]);
        label(x+7,92,1,changed?254:15,"%d  %s",j+1,changed?"BOZZA":archive.kits[arc_agent][j].amount[0]?"SALVATO":"LIBERO");
    }
    ink(16,111,332,191,19);
    label(26,121,1,175,"PIANO   %s",roles[plan->role]);
    label(199,121,1,29,"R PIANO  L RIPRISTINA");
    label(26,142,1,141,"CATALOGO         ORA   KIT   COSTO   RICERCA");
    label(298,142,1,142,"SX+ DX-");
    for(int i=0;i<9;i++){
        int w=kit_first+i,y=157+i*15;
        if(w==arc_gun)ink(20,y-4,322,14,38);
        label(26,y,1,w==arc_gun?15:30,"%02d %-13.13s %2d   %3d  %6d    %s",w,gun_label(w),
            arm_amount(arc_agent,w),plan->amount[w],100*weapon_defs[w].Cost,
            (research.WeaponsCompleted&GUN(w))?"SI":"--");
    }
    ink(357,84,267,218,33);edge(357,84,267,218,39);
    arc_portrait(368,94,arc_agent);
    label(410,96,1,142,"AGENTE %02d   /   PROFILO %d",arc_agent+1,arc_slot+1);
    label(410,111,1,15,"%.30s",arc_roster(arc_agent)?callsign(arc_agent):"POSTO VACANTE");
    static const char *body[]={"GAMBE","BRACCIA","TORACE","NEURO","PELLE"};
    for(int i=0;i<5;i++){
        int n=arc_roster(arc_agent)?cybmod_level(arc_mods(arc_agent),i):0;
        label(370+i*49,139,1,44,"%s",body[i]);
        for(int j=0;j<4;j++)ink(370+i*49+j*10,152,8,4,j<n?139:38);
    }
    int j=0;
    for(int w=1;w<=KIT_LIMIT;w++)if(plan->amount[w]){
        int missing=plan->amount[w]>arm_amount(arc_agent,w);
        label(370+(j%2)*120,172+j/2*14,1,missing?254:15,"%s%dx %.14s",missing?"+":" ",plan->amount[w],gun_label(w));j++;
    }
    label(370,219,1,kit_slots>WEAPONS_CARRIED_MAX_COUNT?222:142,"SLOT %d/%d   PESO KIT %d   ENERGIA %d",
        kit_slots,WEAPONS_CARRIED_MAX_COUNT,kit_weight,kit_energy);
    label(370,237,1,46,"DA COMPRARE %d     COSTO %d",kit_units,kit_cost);
    ink(366,254,249,39,19);
    label(374,261,1,arc_confirm?254:175,"%s",arc_confirm?"INVIO PER CONFERMARE LA SPESA":status?status:"INVIO PER ACQUISTARE LE MANCANZE");
    label(374,278,1,kit_balance<0?222:142,"EXTRA %d   %s %lld CR",kit_slots-j,
        kit_balance<0?"MANCANO":"RESIDUO",kit_balance<0?-kit_balance:kit_balance);
    label(20,312,1,254,"%s",arc_msg);
    label(16,337,1,143,"1 2 3  PROFILO   SU GIU  ARMA   + -  QUANTITA   S  SALVA    C  COPIA DOTAZIONE   P  SUGGERISCI");
    label(16,349,1,29,"B COPIA  V INCOLLA  Z ANNULLA  Y RIPETI  F ADATTA  R PIANO  INVIO ACQUISTO  TAB CARRIERA  ESC");
    if(kit_source)label(480,312,1,142,"BOZZA DA AGENTE %02d",kit_source);
}
static void arc_switch_tab(int next){
    if(staff_edit || next==arc_tab)return;
    arc_tab=next;
    bench_confirm=arc_confirm=0;
    clinic_select();
}
// Viewing another agent invalidates quotes. Never move a pending purchase
// to the new slot or touch the player's in-mission control selection.
static void arc_choose_agent(int a){
    if(arc_agent==a)return;
    arc_agent=a;
    arc_select();
    bench_confirm=0;
    clinic_select();
}
static void arc_inspect_agent(int a){
    if(!arc_roster(a))return;
    int z=worst_trauma(a);
    arc_choose_agent(a);
    arc_switch_tab(3);
    clinic_lab=0;
    clinic_zone=z<0?MODGRP_CHEST:z;
    clinic_select();
}
static void arc_key(SDL_Keycode k){
    if(staff_edit){career_key(k);return;}
    if(k==SDLK_TAB){arc_switch_tab((arc_tab+1)%5);return;}
    if(arc_tab==3 && (clinic_board || (k==SDLK_d && team_care_available()))){
        if(k==SDLK_d)team_care_toggle();
        else if(k==SDLK_7 || k==SDLK_KP_7)team_show(TEAM_RECOVERY);
        else if(k==SDLK_8 || k==SDLK_KP_8)team_show(TEAM_OPTIONS);
        else if(team_page==TEAM_OPTIONS && k==SDLK_v)team_wait=!team_wait;
        else if(team_wait){
            if(k==SDLK_0 || k==SDLK_KP_0)team_wait_toggle(-1);
            else if(k==SDLK_z || k==SDLK_y)team_group_step(k==SDLK_z?-1:1);
            else if(k==SDLK_m || k==SDLK_g)team_fit_apply(k==SDLK_g);
            else if(k==SDLK_LEFT || k==SDLK_RIGHT)team_fit_rest=(team_fit_rest+(k==SDLK_RIGHT?1:2))%3;
            else if(k==SDLK_UP || k==SDLK_DOWN)
                team_fit_target=(team_fit_target+(k==SDLK_UP?1:FIT_TARGETS-1))%FIT_TARGETS;
            else if(k>=SDLK_1 && k<=SDLK_4)team_wait_toggle(k-SDLK_1);
            else if(k>=SDLK_KP_1 && k<=SDLK_KP_4)team_wait_toggle(k-SDLK_KP_1);
        }
        else if(team_page==TEAM_OPTIONS && (k==SDLK_9 || k==SDLK_KP_9))team_zero=!team_zero;
        else if(team_page==TEAM_OPTIONS && (k==SDLK_LEFT || k==SDLK_RIGHT))team_focus=k==SDLK_RIGHT;
        else if(k==SDLK_MINUS || k==SDLK_KP_MINUS)team_limit=team_limit_step(-1);
        else if(k==SDLK_PLUS || k==SDLK_EQUALS || k==SDLK_KP_PLUS)team_limit=team_limit_step(1);
        else if(k==SDLK_b)team_limit=team_limit_step(0);
        else if(k==SDLK_5 || k==SDLK_KP_5)team_apply(team_goal(0));
        else if(k==SDLK_6 || k==SDLK_KP_6)team_apply(team_goal(1));
        else if(k>=SDLK_1 && k<=SDLK_4)team_slot(k-SDLK_1);
        else if(k>=SDLK_KP_1 && k<=SDLK_KP_4)team_slot(k-SDLK_KP_1);
        return;
    }
    if(arc_tab && (k==SDLK_LEFT || k==SDLK_RIGHT)){
        arc_choose_agent((arc_agent+(k==SDLK_RIGHT?1:3))%4);return;
    }
    if(arc_tab==4){bench_key(k);return;}
    if(arc_tab==3){clinic_key(k);return;}
    if(arc_tab==2){career_key(k);return;}
    if(!arc_tab){
        if(k==SDLK_d){
            // Keep the queue entries for session browsing and future unlocks.
            arc_read=arc_write;
            arc_start=0;
        }
        if(k==SDLK_n)session_previous();
        if(k==SDLK_u || k==SDLK_j || k==SDLK_k)award_history(k==SDLK_j?-1:k==SDLK_k?1:0);
        if(k==SDLK_q || k==SDLK_PAGEUP)arc_group=(arc_group+10)%11;
        if(k==SDLK_e || k==SDLK_PAGEDOWN)arc_group=(arc_group+1)%11;
        if(k==SDLK_RIGHT)arc_choice=(arc_choice+1)%8;
        if(k==SDLK_LEFT)arc_choice=(arc_choice+7)%8;
        if(k==SDLK_UP || k==SDLK_DOWN)arc_choice^=4;
        return;
    }
    if(k>=SDLK_1 && k<=SDLK_3){
        if(arc_slot!=k-SDLK_1){arc_slot=k-SDLK_1;arc_select();}
        return;
    }
    int enter=k==SDLK_RETURN || k==SDLK_KP_ENTER;
    if(!enter)arc_confirm=0;
    arc_msg="";
    if(k==SDLK_z || k==SDLK_y){kit_recall(k==SDLK_y);return;}
    KitEditor *ed=kit_edit();
    Kit *plan=&ed->plan;
    Kit before=*plan;
    if(k==SDLK_l){
        if(!kit_changed(ed)){arc_msg="PIANO GIA RIPRISTINATO";return;}
        *plan=ed->base;kit_record(before);
        arc_msg="PIANO RIPRISTINATO - Z ANNULLA";
        return;
    }
    if(k==SDLK_b){
        kit_clip=*plan;kit_source=arc_agent+1;
        arc_msg="BOZZA COPIATA - CAMBIA AGENTE O PROFILO E PREMI V";
        return;
    }
    if(k==SDLK_v){
        if(!kit_source){arc_msg="PREMI B PER COPIARE UNA BOZZA";return;}
        *plan=kit_clip;plan->amount[0]=before.amount[0];kit_record(before);
        arc_msg="BOZZA INCOLLATA - S PER SALVARE IL PROFILO";
        return;
    }
    if(k==SDLK_f)kit_fit();
    if(k==SDLK_r)plan->role=(plan->role+1)%6;
    if(k==SDLK_UP)arc_gun=arc_gun==1?KIT_LIMIT:arc_gun-1;
    if(k==SDLK_DOWN)arc_gun=arc_gun%KIT_LIMIT+1;
    if(k==SDLK_UP || k==SDLK_DOWN)kit_first=SDL_clamp(arc_gun-4,1,KIT_LIMIT-8);
    if(k==SDLK_p){
        static const Uint8 base[][3]={{1,0,0},{1,2,8},{7,11,1},{27,28,1},{15,3,1},{12,13,14}};
        memset(plan->amount+1,0,KIT_LIMIT);
        for(int i=0;i<3;i++)if(base[plan->role][i])plan->amount[base[plan->role][i]]=1;
        arc_msg="PROPOSTA PER IL RUOLO - BOZZA MODIFICABILE";
    }
    if(k==SDLK_c){
        for(int w=1;w<=KIT_LIMIT;w++)plan->amount[w]=arm_amount(arc_agent,w);
        arc_msg="DOTAZIONE COPIATA NELLA BOZZA";
    }
    if(arc_gun==WEP_ENERGYSHLD && (k==SDLK_PLUS || k==SDLK_EQUALS || k==SDLK_KP_PLUS)){arc_msg="SCUDO AUTOMATICO IN MISSIONE";return;}
    if(k==SDLK_PLUS || k==SDLK_EQUALS || k==SDLK_KP_PLUS){
        int n=0;
        for(int w=1;w<=KIT_LIMIT;w++)n+=plan->amount[w]>0;
        int cap=weapon_fourpack_index(arc_gun)<WFRPK_COUNT?WEAPONS_FOURPACK_MAX_COUNT:1;
        if(!plan->amount[arc_gun] && n>=6)arc_msg="SEI SLOT OCCUPATI";
        else if(plan->amount[arc_gun]<cap)plan->amount[arc_gun]++;
        else arc_msg="LIMITE RAGGIUNTO";
    }
    if((k==SDLK_MINUS || k==SDLK_KP_MINUS) && plan->amount[arc_gun])plan->amount[arc_gun]--;
    kit_record(before);
    if(k==SDLK_s){
        if(arc_fault){arc_msg="PROFILO NON LETTO - SCRITTURA BLOCCATA";return;}
        plan->amount[0]=1;
        ed->base=archive.kits[arc_agent][arc_slot]=*plan;
        int agents=0;
        for(int a=0;a<4;a++){
            int n=0;
            for(int j=0;j<3;j++)n+=archive.kits[a][j].amount[0];
            agents+=n>0;award(77,n==3);
        }
        award(76,1);award(78,agents==4);
        arc_msg=arc_save()?"PROFILO SALVATO":"ERRORE DI SCRITTURA";
    }
    if(enter){
        const char *err=kit_plan(arc_confirm);
        if(err){arc_msg=err;arc_confirm=0;}
        else if(!arc_confirm)arc_confirm=1;
        else {arc_msg="ACQUISTO COMPLETATO";arc_confirm=0;}
    }
}

// Keep the clicked row stationary for repeated changes to a multi-pack.
static void kit_click(int button,int x,int y){
    if(button==SDL_BUTTON_LEFT && y>=84 && y<106 && x>=16 && x<348 && (x-16)%112<108){
        arc_key(SDLK_1+(x-16)/112);
        return;
    }
    if(x<20 || x>=342 || y<153 || y>=288 || (y-153)%15==14)return;
    if(button!=SDL_BUTTON_LEFT && button!=SDL_BUTTON_RIGHT)return;
    arc_gun=kit_first+(y-153)/15;
    arc_key(button==SDL_BUTTON_LEFT?SDLK_PLUS:SDLK_MINUS);
}

static void arc_keydown(SDL_Keycode key,Uint16 mod){
    if(key==SDLK_TAB && (mod&KMOD_SHIFT))arc_switch_tab((arc_tab+4)%5);
    else arc_key(key);
}
static void arc_wheel(int dy){
    if(!dy || staff_edit)return;
    if(!arc_tab)arc_key(dy>0?SDLK_q:SDLK_e);
    else arc_key(dy>0?SDLK_UP:SDLK_DOWN);
}
static void arc_click(int button,int x,int y){
    if(staff_edit)return;
    SDL_Point mouse={x,y};
    if(arc_tab==3 && clinic_board && y>=42){team_care_click(button,mouse);return;}
    if(arc_tab)for(int a=0;a<4;a++){
        SDL_Rect r=agent_rect(a);
        if(!SDL_PointInRect(&mouse,&r))continue;
        if(button==SDL_BUTTON_LEFT)arc_choose_agent(a);
        else if(button==SDL_BUTTON_RIGHT)arc_inspect_agent(a);
        return;
    }
    if(button==SDL_BUTTON_LEFT){
        for(int i=0;i<5;i++){
            SDL_Rect r=arc_tab_rect(i);
            if(SDL_PointInRect(&mouse,&r)){arc_switch_tab(i);return;}
        }
        if(!arc_tab){
            for(int i=0;i<11;i++){
                SDL_Rect r=arc_group_rect(i);
                if(SDL_PointInRect(&mouse,&r)){arc_group=i;return;}
            }
            for(int i=0;i<8;i++){
                SDL_Rect r=arc_badge_rect(i);
                if(SDL_PointInRect(&mouse,&r)){arc_choice=i;return;}
            }
        }
    }
    if(arc_tab==1)kit_click(button,x,y);
    else if(arc_tab==3)clinic_click(button,x,y);
    else if(arc_tab==4)bench_click(button,x,y);
}
