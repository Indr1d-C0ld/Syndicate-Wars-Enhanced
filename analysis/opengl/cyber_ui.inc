// SPDX-License-Identifier: GPL-2.0-or-later
#include "clinic_detail.inc"
static const char *zones_ui[]={"GAMBE","BRACCIA","TORACE","NEURALE","PELLE"};
static const char *functions_ui[]={"SERVOMOTORI","ATTUATORI","CORAZZA","SINAPSI","DERMA"};
static const char *effects_ui[]={"VELOCITA'","DANNO INFLITTO","DANNO SUBITO","COSTO PERSUASIONE","DANNO DA FASCI"};
static const int drive_pct[]={5,3,-3,-6,-4};
static const char *conditions_ui[]={"ASSENTE","RECUPERO","GUASTO","STANDARD","IN ATTESA","ATTIVO","OFFLINE"};
static int clinic_color(int a,int z){
    static const int ramps[]={144,224,112,192,160};
    int s=drive_state(a,z);
    if(s==1)return 240;
    if(s==2 || s==6)return 208;
    return s==0?32:ramps[z];
}
// 64 x 80 diagnostic sprite. All mechanisms use integer coordinates.
static void clinic_body(int a){
    int tick=arc_tick%80,lift=(tick<20 || tick>=60),scan=(tick*2)%156;
    if(scan>78)scan=156-scan;
    int x0=22,y0=68;
#define CB(X,Y,W,H,C) ink(x0+(X)*3,y0+(Y)*3,3*(W),3*(H),C)
    CB(0,0,64,80,17);
    for(int i=1;i<64;i+=4)CB(i,0,1,80,18);
    for(int i=0;i<80;i+=4)CB(0,i,64,1,18);
    for(int i=0;i<18;i++){
        CB(1,5+i*4,i%4==0?4:2,1,39);
        CB(i%4==0?59:61,5+i*4,i%4==0?4:2,1,39);
    }
    int head=clinic_color(a,3),body=clinic_color(a,2),arm=clinic_color(a,1);
    int leg=clinic_color(a,0),skin=clinic_color(a,4);
    int tier[5],lamp[5];
    for(int z=0;z<5;z++){
        tier[z]=implant_level(a,z);
        int s=drive_state(a,z);
        lamp[z]=clinic_color(a,z)+(s==2?(tick%7<3?15:6):s==5?14:(z==clinic_zone?12:9));
    }
    // Cervical joint, cranial sockets, exposed optics.
    CB(28,14,8,7,37);CB(30,14,4,7,44);
    int y=3+lift;
    CB(28,y,8,13,39);CB(26,y+2,12,9,42);CB(27,y+2,10,8,skin+6);
    CB(28,y+1,8,4,head+6);CB(29,y,6,1,head+11);
    for(int k=0;k<tier[3];k++){CB(28+k*3,y+1,2,3,head+10);CB(28+k*3,y+1,1,2,lamp[3]);}
    CB(25,y+5,14,4,16);CB(27,y+6,10,1,lamp[3]);CB(29+(tick/2)%6,y+6,2,1,15);
    CB(29,y+9,6,3,34);CB(30,y+10,4,1,46);
    // Armoured rib plates, bilateral actuators, hydraulic struts and boots.
    for(int side=0;side<2;side++){
#define L(X,Y,W,H,C) CB((side?64-(X)-(W):(X)),Y,W,H,C)
        L(23,18+lift,9,21,35);L(20,19+lift,10,9,body+6);
        L(20,19+lift,9,1,body+12);L(21,20+lift,2,7,body+9);
        L(21,27+lift,9,2,body+4);L(23,22+lift,6,1,body+10);
        for(int i=0;i<3;i++){
            L(23+i,30+i*3,7-i,2,body+5);L(23+i,30+i*3,7-i,1,i<tier[2]?lamp[2]:40);
        }
        L(16,19+lift,5,6,arm+7);L(17,18+lift,4,1,arm+13);L(15,21+lift,2,3,arm+10);
        L(16,25,4,10,36);L(17,25+lift,2,7,45);
        L(14,26+lift,3,7,arm+8);L(14,26+lift,1,7,arm+12);
        L(13,33,6,5,35);L(14,34,4,3,arm+9);L(15,35,2,1,lamp[1]);
        L(12,38,6,9,arm+5);L(13,38,1,8,arm+10);L(16,38,2,8,arm+8);
        for(int j=0;j<tier[1];j++)L(14,39+j*2,3,1,lamp[1]);
        L(12,47,5,4,40);L(17,47,1,3,45);
        for(int j=0;j<3;j++)L(12+2*j,51,1,1+(j!=0),43);
        L(23,39,9,5,37);L(24,40,6,2,44);L(25,42,4,2,35);
        L(23,44,8,12,leg+6);L(24,45,2,9,leg+10);L(28,46,2,10,leg+4);
        L(23,56,7,5,34);L(24,57,5,3,leg+9);L(25,58,3,1,lamp[0]);
        L(23,61,6,11,leg+5);L(22,62,2,8,leg+10);L(27,62,1,8,44);
        for(int j=0;j<tier[0];j++)L(24,63+2*j,2,1,lamp[0]);
        L(21,72,8,4,37);L(19,74,9,2,42);L(19,76,10,1,leg+12);
        for(int j=0;j<tier[4];j++){
            L(20+j,24+lift,1,2,skin+12);L(23,47+j*2,1,1,lamp[4]);
        }
        for(int j=0;j<5;j++){
            int v=(tick+side*9+j*12)%64;
            if(drive_state(a,j)==5 && v<10)L(j==1?13:25,((int[]){61,36,19,5,43}[j]+v),1,1,15);
        }
#undef L
    }
    CB(30,19+lift,4,20,19);CB(31,20+lift,2,18,body+9);
    CB(29,23+lift,6,6,body+4);CB(30,24+lift,4,4,body+10);
    CB(31,25+lift,2,2,(tick%16)<5?15:lamp[2]);
    int z=clinic_zone,c=clinic_color(a,z),line=(int[]){58,35,26,9,47}[z];
    int start=(int[]){29,18,35,39,41}[z];
    CB(z==0?35:z==1?46:start,line,54-(z==0?35:z==1?46:start),1,c+8);
    CB(54,line-1,3,3,c+12);CB(55,line,1,1,15);
    for(int j=0;j<5;j++){
        int sy=(int[]){58,35,26,9,47}[j];
        if(drive_state(a,j)==2 && (tick+j)%5<3){
            for(int i=0;i<5;i++)CB(9+((tick+i*3)%6),sy-2+i,1,1,i==2?15:222);
        }
    }
    CB(3,scan,7,1,139);CB(54,scan,7,1,139);
    for(int i=10;i<54;i+=3)CB(i,scan,1,1,136);
    clinic_detail(tick,lift,scan,lamp,tier);
    edge(20,66,196,244,40);
#undef CB
}
#include "anatomy_ui.inc"
static void lab_panel(int a){
    Anatomy *p=body_of(a);
    label(231,71,1,142,"LABORATORIO  /  COMPONENTI %u",laboratory.parts);
    label(478,71,1,45,"CIRCUITO   %s",zones_ui[clinic_zone]);
    for(int b=0;b<BRANCHES;b++){
        int y=84+b*16,n=p->fitted[b],z=socket_for[b],c=clinic_color(a,z);
        ink(230,y,393,15,b==branch?166:19);ink(230,y,3,15,c+11);
        label(240,y+4,1,b==branch?15:45,"%s",branches[b]);
        label(324,y+4,1,n?142:41,"%s",n?devices[b][n-1].name:"LIBERO");
        label(473,y+4,1,45,"LV %d",implant_level(a,z));
        label(514,y+4,1,c+14,"%s",conditions_ui[drive_state(a,z)]);
    }
    const Device *d=choice?&devices[branch][choice-1]:NULL;
    int known=choice && (laboratory.plans&design_bit(branch,choice));
    label(241,220,1,15,"%d/%d  %s    %s",choice,branch_count(branch),d?d->name:"RIMOZIONE",
          !choice?"":known?"SVILUPPATO":choice==3?"PROTOTIPO":"DA SVILUPPARE");
    label(241,233,1,142,"%s",d?d->effect:"LIBERA IL POSTO SENZA PERDERE IL PROGETTO");
    int level=implant_level(a,clinic_zone),required=SDL_min(choice,2);
    int current=circuit_cost(a,clinic_zone,level);
    int proposed=circuit_preview(a,clinic_zone,SDL_max(level,required),branch,choice);
    label(241,246,1,level<required?254:45,"LV MIN %d   CIRCUITO %d > %d / 16 T   MODULO %d CR",
        required,current,proposed,choice==p->fitted[branch]?0:clinic_cost(FIT_OP));
    if(choice && !known){
        ResearchPlan plan=research_plan(branch,choice);
        int faction=prototype_faction(branch,choice);
        if(faction>=0 && faction!=background_type)
            label(241,259,1,222,"PROTOTIPO RISERVATO  /  SOLO %s",faction?"CHIESA":"EUROCORP");
        else if(plan.first!=choice)
            label(241,259,1,254,"PRIMA %s   TOTALE %d COMP.   MANCANO %d",
                devices[branch][plan.first-1].name,plan.total,plan.missing);
        else label(241,259,1,plan.missing?254:142,"%s  %d COMP.   MANCANO %d",
            arc_person(a)?"RICERCA IN CRIOLABORATORIO":"E  RICERCA",plan.total,plan.missing);
    }else if(choice==p->fitted[branch])label(241,259,1,142,"%s",choice?"MODULO INSTALLATO":"ALLOGGIAMENTO LIBERO");
    else if(arc_person(a))label(241,259,1,45,"MODIFICHE IN CRIOLABORATORIO");
    else label(241,259,1,254,"INVIO  %s    RECUPERO MINIMO 32 T",choice?"INSTALLA":"RIMUOVI");
}
static int stress_color(int amount,int limit){
    return amount*4>=limit*3?222:amount*2>=limit?254:142;
}
// Grade remains legible without colour and independently of implant status.
static void trauma_marker(int y,int grade){
    if(!grade)return;
    int color=grade==1?254:222;
    ink(240,y+19,5,1,color);ink(242,y+17,1,5,color);
    for(int i=0;i<grade;i++)ink(248+12*i,y+18,10,3,color);
}
static int power_controls(int a){
    return arc_person(a)!=NULL;
}
static const SDL_Keycode power_keys[]={SDLK_p,SDLK_i,SDLK_b,SDLK_s,SDLK_u};
static void draw_power_controls(int a,int z){
    const Bus *b=bus+a;
    const char *names[]={b->secondary==z+1?"2 SECONDA":"P PRIORITA",b->solo==z+1?"I GRUPPO":"I ISOLA","B RISERVA",
        b->standby?"S RIATTIVA":"S SOSPENDI",b->one_pulse?"U ANNULLA":"U IMPULSO"};
    int active[]={b->priority==z+1 || b->secondary==z+1,b->solo==z+1,b->reserve_mode,b->standby,b->one_pulse};
    for(int i=0;i<5;i++){
        int x=230+i*79,disabled=i==4 && !b->standby;
        ink(x,312,76,15,active[i]?166:20);
        edge(x,312,76,15,disabled?32:active[i]?174:43);
        label(x+6,316,1,disabled?39:active[i]?15:142,"%s",names[i]);
    }
}
static const SDL_Rect energy_button={479,46,144,24};
static const SDL_Rect visor_button={382,47,92,20}; // Forecast in the cryo lab, visor in the field.
static const SDL_Rect care_button={236,290,97,16};
static const SDL_Rect care_steps[]={{16,335,96,20},{118,335,96,20}};
static const SDL_Rect care_goals[]={{236,292,96,16},{336,292,96,16}};
static const SDL_Rect care_limits[]={{290,312,34,15},{393,312,34,15},{435,312,68,15}};
static SDL_Rect care_step_button(int row,int plus){
    return (SDL_Rect){356+plus*54,242+row*18,24,16};
}
// Recover each zone separately before adding up the grades. Count general
// recovery only once per patient, regardless of the number of injured zones.
static CareRemainder team_care_estimate(int a,int rest){
    if(!arc_roster(a))return (CareRemainder){0};
    int grades=0;
    for(int z=0;z<5;z++)grades+=after_rest(body_of(a)->trauma[z],rest);
    int left=after_rest(wounds[staff_id(a)],rest);
    return (CareRemainder){grades,left,care_price(grades,left)};
}
static int team_care_cost(int a){return team_care_estimate(a,0).cost;}
enum { TEAM_INJURIES, TEAM_RECOVERY, TEAM_OPTIONS };
// Only the comparison has a temporary limit. Browsing never edits the draft.
static int team_page,team_focus,team_limit,team_zero,team_wait;
// This mask filters only the forecast. It survives V to allow a budget
// change, but never follows the player out of this comparison.
static unsigned team_excluded;
// Store only the four excluded slots. Reprice the restored group using
// the current budget, goal and recovery scenario. Never edit the care plan.
static unsigned team_groups[CARE_UNDO+1];
static int team_cursor,team_last;
static void team_select_group(unsigned excluded){
    if(excluded==team_excluded)return;
    if(team_cursor==CARE_UNDO){
        memmove(team_groups,team_groups+1,CARE_UNDO*sizeof *team_groups);
        team_cursor--;
    }
    team_last=++team_cursor;
    team_groups[team_cursor]=team_excluded=excluded;
}
enum { FIT_BOTH, FIT_STRIDE, FIT_DAMAGE, FIT_TARGETS };
static int team_fit_rest,team_fit_target;
static void team_show(int page){
    team_page=team_page==page?TEAM_INJURIES:page;
    team_focus=team_limit=team_zero=team_wait=0;
    team_cursor=team_last=0;
    team_groups[0]=team_excluded=0;
    team_fit_rest=0;
    team_fit_target=FIT_BOTH;
}
static int team_care_available(void){
    return arc_active() && ingame.DisplayMode==DpM_PURPLEMNU && screentype==SCRT_CRYO;
}
static void team_care_toggle(void){
    if(!team_care_available())return;
    // Keep an editable draft across a quick look. A pending single purchase
    // must not be armed when coming back from the board.
    if(clinic_confirm!=PLAN_OP){clinic_confirm=0;arc_msg="";}
    team_show(TEAM_INJURIES);
    clinic_board=!clinic_board;
}
static void team_open_patient(int a,int z){
    clinic_board=0;
    if(a==arc_agent && z==clinic_zone && care_editable())return;
    if(a!=arc_agent){arc_agent=a;arc_select();}
    clinic_zone=z;clinic_lab=0;clinic_select();
    clinic_key(SDLK_p);
}
static void team_care_choose(int a,int z){
    if(!clinic_board || !team_care_available() || !team_care_cost(a))return;
    if(z<0){
        z=worst_trauma(a);
        if(z<0)z=MODGRP_CHEST;
    }else if(!body_of(a)->trauma[z])return;
    team_open_patient(a,z);
}
typedef struct {int agent,zone;CareChoice choice;} TeamGoal;
static int team_ceiling(void){
    int plan=clinic_confirm==PLAN_OP?care_plan.ceiling:0;
    return team_limit && (!plan || team_limit<plan)?team_limit:plan;
}
static long team_budget(void){
    int limit=team_ceiling();
    return limit?SDL_min(ingame.Credits,limit):ingame.Credits;
}
// Removing the entire penalty requires all local grades. Only stride
// depends on general wounds, so damage quotes never include physio.
static CareRemainder team_after_rest(int a,int damage,int rest){
    CarePlan p=care_start(a,damage?MODGRP_ARMS:MODGRP_LEGS);
    if(damage)p.left=0;
    return care_after_win(p,0,rest);
}
static int team_zero_price(int a,int damage){return team_after_rest(a,damage,0).cost;}
static CareChoice team_quote(int a,int damage,long budget){
    if(team_page==TEAM_OPTIONS && team_zero && team_zero_price(a,damage)>budget)
        return (CareChoice){0};
    return care_best_for(a,damage?MODGRP_ARMS:MODGRP_LEGS,damage,budget);
}
// Walk each patient's useful prices from high to low. One credit below a
// winning quote forces the next cheaper choice, skipping dominated mixes.
// The two largest distinct prices below the current budget tell us which
// lower limit will actually change an offer in at least one of the cells.
static int team_limit_step(int direction){
    if(!clinic_board || team_page!=TEAM_OPTIONS || !team_care_available() ||
       (clinic_confirm==PLAN_OP && !care_editable()))return team_limit;
    if(!direction)return 0;
    long top=clinic_confirm==PLAN_OP?care_budget():ingame.Credits;
    long budget=team_budget();
    int high=0,lower=0,higher=0;
    for(int a=0;a<4;a++)if(arc_roster(a))for(int i=0;i<2;i++){
        long price=top;
        while(price>0){
            int cost=team_quote(a,i,price).cost;
            if(!cost)break;
            if(cost>budget){
                if(!higher || cost<higher)higher=cost;
            }else if(cost>high){lower=high;high=cost;}
            else if(cost<high && cost>lower)lower=cost;
            price=cost-1;
        }
    }
    if(direction<0)return lower?lower:team_limit;
    return higher && higher<top?higher:0;
}
// An explicit slot uses exactly the same quote as the squad ranking.
// Recompute on activation so a changed balance cannot select a stale offer.
static TeamGoal team_offer(int damage,int slot){
    int z=damage?MODGRP_ARMS:MODGRP_LEGS;
    TeamGoal best={-1,z,{0}};
    if(!clinic_board || team_wait || team_page==TEAM_RECOVERY || !team_care_available() ||
       (clinic_confirm==PLAN_OP && !care_editable()))return best;
    long budget=team_budget();
    for(int a=0;a<4;a++)if((slot<0 || slot==a) && arc_roster(a)){
        CareChoice pick=team_quote(a,damage,budget);
        if(!pick.gain)continue;
        int by_price=team_page==TEAM_OPTIONS && team_zero && best.agent>=0 && pick.cost!=best.choice.cost;
        if(by_price?pick.cost<best.choice.cost:care_better(pick,best.choice))
            best=(TeamGoal){a,z,pick};
    }
    return best;
}
static TeamGoal team_goal(int damage){return team_offer(damage,-1);}
static void team_apply(TeamGoal goal){
    if(goal.agent<0)return;
    int ceiling=team_ceiling();
    int same=goal.agent==arc_agent && goal.zone==clinic_zone && care_editable();
    team_open_patient(goal.agent,goal.zone);
    // A cross-patient suggestion starts a fresh plan with the same cap.
    // Undoing its quantities must not remove the protected reserve.
    if(!same && ceiling)care_plan.ceiling=care_history[0].ceiling=ceiling;
    care_edit(goal.choice.local,goal.choice.physio,ceiling);
}
static void team_slot(int a){
    if(team_page==TEAM_OPTIONS)team_apply(team_offer(team_focus,a));
    else team_care_choose(a,-1);
}
static const int team_directions[]={-1,1,0};
static const SDL_Rect team_limits[]={{76,266,30,20},{110,266,30,20},{144,266,102,20}};
static const SDL_Rect team_objective={16,328,132,20};
static const SDL_Rect team_wait_button={402,328,94,20};
static const SDL_Rect team_all_button={306,328,88,20};
static const SDL_Rect team_fit_button={162,328,136,20};
static const SDL_Rect team_trim_button={16,328,136,20};
static const SDL_Rect team_history_buttons[]={{350,50,80,23},{436,50,80,23}};
static void team_group_step(int direction){
    if(!clinic_board || !team_wait || !team_care_available())return;
    int next=team_cursor+direction;
    if(next<0 || next>team_last)return;
    team_cursor=next;
    team_excluded=team_groups[next];
}
static SDL_Rect team_scenario(int target,int rest){
    if(target==FIT_BOTH)return (SDL_Rect){146+161*rest,310,156,14};
    return (SDL_Rect){150+242*(target-FIT_STRIDE)+76*rest,264,76,29};
}
static void team_fit_apply(int trim);
static void team_wait_toggle(int a){
    if(!clinic_board || !team_wait || !team_care_available())return;
    if(a<0)team_select_group(0);
    else if(a<4 && arc_roster(a))team_select_group(team_excluded^(1u<<a));
}
static const SDL_Rect team_compare={504,328,120,20};
static SDL_Rect team_option(int a,int damage){
    return (SDL_Rect){146+242*damage,104+40*a,236,36};
}
static const SDL_Rect team_back={524,50,100,23};
static const SDL_Rect team_goals[]={{16,305,238,21},{260,305,238,21}};
static SDL_Rect team_preview_button(void){
    return (SDL_Rect){108,50,team_wait?144:180,23};
}
static SDL_Rect team_cell(int a,int z){
    int y=104+40*a;
    return z<0?(SDL_Rect){16,y,124,36}:(SDL_Rect){146+62*z,y,58,36};
}
static void team_care_click(int button,SDL_Point mouse){
    if(button!=SDL_BUTTON_LEFT)return;
    if(SDL_PointInRect(&mouse,&team_back)){team_care_toggle();return;}
    SDL_Rect preview=team_preview_button();
    if(SDL_PointInRect(&mouse,&preview)){team_show(TEAM_RECOVERY);return;}
    if(SDL_PointInRect(&mouse,&team_compare)){team_show(TEAM_OPTIONS);return;}
    if(team_page==TEAM_OPTIONS){
        if(SDL_PointInRect(&mouse,&team_wait_button)){team_wait=!team_wait;return;}
        if(team_wait){
            for(int i=0;i<2;i++)if(SDL_PointInRect(&mouse,team_history_buttons+i)){
                team_group_step(i?1:-1);return;
            }
            if(SDL_PointInRect(&mouse,&team_all_button)){team_wait_toggle(-1);return;}
            if(SDL_PointInRect(&mouse,&team_trim_button)){team_fit_apply(1);return;}
            if(SDL_PointInRect(&mouse,&team_fit_button)){team_fit_apply(0);return;}
            for(int t=0;t<FIT_TARGETS;t++)for(int j=0;j<3;j++){
                SDL_Rect tile=team_scenario(t,j);
                if(SDL_PointInRect(&mouse,&tile)){team_fit_target=t;team_fit_rest=j;return;}
            }
            for(int a=0;a<4;a++){
                SDL_Rect name=team_cell(a,-1);
                if(SDL_PointInRect(&mouse,&name)){team_wait_toggle(a);return;}
            }
            return;
        }
        if(SDL_PointInRect(&mouse,&team_objective)){team_zero=!team_zero;return;}
    }
    if(team_page!=TEAM_RECOVERY)for(int i=0;i<2;i++)if(SDL_PointInRect(&mouse,team_goals+i)){
        team_apply(team_goal(i));return;
    }
    if(team_page==TEAM_OPTIONS){
        for(int i=0;i<3;i++)if(SDL_PointInRect(&mouse,team_limits+i)){
            team_limit=team_limit_step(team_directions[i]);return;
        }
        for(int a=0;a<4;a++)for(int i=0;i<2;i++){
            SDL_Rect r=team_option(a,i);
            if(SDL_PointInRect(&mouse,&r)){team_apply(team_offer(i,a));return;}
        }
        return;
    }
    // The projected rows cover the injury buttons. Only names stay active.
    for(int a=0;a<4;a++)for(int z=-1;z<(team_page==TEAM_RECOVERY?0:5);z++){
        SDL_Rect r=team_cell(a,z);
        if(SDL_PointInRect(&mouse,&r)){team_care_choose(a,z);return;}
    }
}
// Injury modifiers only. Powered implants, weapons and career bonuses
// depend on the mission and are deliberately outside this comparison.
typedef struct {int before,after,minimum;} TeamPenalty;
static TeamPenalty team_penalty(int a,int damage,CareChoice pick){
    int local=trauma_penalty(a,damage?MODGRP_ARMS:MODGRP_LEGS);
    int general=damage?0:stride_penalty(a);
    int minimum=local?care_price(1,0):general?care_price(0,1):0;
    return (TeamPenalty){local+general,local+general-pick.gain,minimum};
}
// One shared budget per scenario. The six columns are alternatives, not
// six separate allowances. Keep the unpaid draft out of this projection.
typedef struct {int price[4][2][3],total[2][3],included,occupied;long budget;unsigned roster;} TeamWait;
static TeamWait team_wait_prices(void){
    TeamWait q={.budget=team_budget()};
    for(int a=0;a<4;a++)if(arc_roster(a)){
        int include=!team_wait || !(team_excluded&(1u<<a));
        q.roster|=1u<<a;
        q.occupied++;
        q.included+=include;
        for(int i=0;i<2;i++)for(int rest=0;rest<3;rest++){
            int cost=team_after_rest(a,i,rest).cost;
            q.price[a][i][rest]=cost;
            if(include)q.total[i][rest]+=cost;
        }
    }
    return q;
}
// Walking covers legs and physiotherapy. Damage covers only arms.
// The two bills are disjoint, but draw on the very same spending limit.
typedef struct {int cost;long long balance;} TeamBill;
static TeamBill team_wait_both(const TeamWait *q,int rest){
    int cost=q->total[0][rest]+q->total[1][rest];
    return (TeamBill){cost,(long long)q->budget-cost};
}
// Every agent counts once. Taking the cheapest complete recoveries
// first maximises headcount at minimum cost. Equal prices keep HUD order.
// M considers everyone. G only searches within the current selection.
typedef struct {unsigned excluded;int count;} TeamFit;
static TeamFit team_affordable(const TeamWait *q,int rest,int target,unsigned skip){
    TeamFit fit={q->roster,0};
    long left=SDL_max(0L,q->budget);
    while(fit.excluded){
        int next=-1,price=0;
        for(int a=0;a<4;a++)if((fit.excluded&~skip)&(1u<<a)){
            int cost=0;
            if(target!=FIT_DAMAGE)cost+=q->price[a][0][rest];
            if(target!=FIT_STRIDE)cost+=q->price[a][1][rest];
            if(next<0 || cost<price){next=a;price=cost;}
        }
        if(next<0 || price>left)break;
        left-=price;
        fit.excluded&=~(1u<<next);
        fit.count++;
    }
    return fit;
}
static void team_fit_apply(int trim){
    if(!clinic_board || !team_wait || !team_care_available())return;
    TeamWait q=team_wait_prices();
    TeamFit fit=team_affordable(&q,team_fit_rest,team_fit_target,trim?team_excluded:0);
    // Keep the manual group for comparison if nobody qualifies.
    if(!trim || (fit.count && fit.count<q.included))team_select_group(fit.excluded);
}
static void draw_team_wait(int a,const TeamWait *q){
    for(int i=0;i<2;i++){
        SDL_Rect r=team_option(a,i);
        int cost=q->price[a][i][0];
        ink(r.x,r.y,r.w,r.h,cost?20:33);
        if(!cost){label(r.x+12,r.y+14,1,45,"NESSUNA PENALITA");continue;}
        for(int rest=0;rest<3;rest++){
            int x=r.x+8+76*rest;
            int price=q->price[a][i][rest];
            int color=!price?142:price<=q->budget?15:222;
            label(x,r.y+8,1,color,"%4d CR",price);
            ink(x,r.y+23,66,4,37);
            ink(x,r.y+23,66*price/cost,4,color);
        }
    }
}
static void draw_team_options(int a){
    for(int i=0;i<2;i++){
        SDL_Rect r=team_option(a,i);
        CareChoice pick=team_offer(i,a).choice;
        TeamPenalty loss=team_penalty(a,i,pick);
        int x=r.x,y=r.y,focus=i==team_focus;
        ink(x,y,r.w,r.h,!pick.gain?33:focus?166:20);
        if(!pick.gain){
            if(!loss.before)label(x+12,y+14,1,45,"NESSUNA PENALITA");
            else if(clinic_confirm==PLAN_OP && !care_editable())
                label(x+12,y+14,1,45,"PIANO CAMBIATO");
            else if(team_zero){
                int cost=team_zero_price(a,i);
                label(x+12,y+8,1,254,"PER ZERO %4d CR",cost);
                label(x+12,y+21,1,222,"MANCANO %4ld CR",cost-SDL_max(0L,team_budget()));
                label(x+156,y+14,1,222,"%3d%%", -loss.before);
            }else{
                label(x+12,y+14,1,254,"MINIMO %d CR",loss.minimum);
                label(x+156,y+14,1,222,"%3d%%", -loss.before);
            }
            continue;
        }
        edge(x,y,r.w,r.h,focus?174:43);
        label(x+12,y+8,1,142,"+%d%%",pick.gain);
        label(x+60,y+8,1,15,"GRADI %d    FISIO %d",pick.local,pick.physio);
        label(x+182,y+8,1,254,"%4d CR",pick.cost);
        // 126 divides evenly into both 18 stride and 6 damage points.
        int unit=i?21:7;
        ink(x+12,y+23,126,4,37);
        ink(x+12,y+23,unit*pick.gain,4,142);
        ink(x+12+unit*pick.gain,y+23,unit*loss.after,4,222);
        label(x+156,y+21,1,15,"%3d%% >", -loss.before);
        label(x+198,y+21,1,loss.after?222:142,"%3d%%", -loss.after);
    }
}
static void draw_team_care(void){
    int team_forecast=team_page==TEAM_RECOVERY,options=team_page==TEAM_OPTIONS;
    TeamWait wait={0};
    if(team_wait)wait=team_wait_prices();
    ink(team_compare.x,team_compare.y,team_compare.w,team_compare.h,options?166:20);
    edge(team_compare.x,team_compare.y,team_compare.w,team_compare.h,options?174:43);
    label(515,334,1,options?15:142,options?"8  TRAUMI":"8  CONFRONTA");
    int totals[3]={0};
    label(16,54,2,15,"TRIAGE");
    SDL_Rect preview=team_preview_button();
    ink(preview.x,preview.y,preview.w,preview.h,team_forecast?166:20);
    edge(preview.x,preview.y,preview.w,preview.h,team_forecast?174:43);
    label(team_wait?117:127,58,1,team_forecast?15:142,team_forecast?"7  TORNA AI TRAUMI":"7  PREVISIONE SQUADRA");
    if(team_wait){
        label(260,58,1,254,"%ld CR",ingame.Credits);
        for(int i=0;i<2;i++){
            SDL_Rect b=team_history_buttons[i];
            int steps=i?team_last-team_cursor:team_cursor;
            ink(b.x,b.y,b.w,b.h,steps?20:33);
            edge(b.x,b.y,b.w,b.h,steps?43:36);
            label(b.x+(i?7:4),b.y+8,1,steps?142:45,i?"Y RIPETI %2d":"Z ANNULLA %2d",steps);
        }
    }else label(337,58,1,254,"CREDITI %ld",ingame.Credits);
    ink(team_back.x,team_back.y,team_back.w,team_back.h,166);
    edge(team_back.x,team_back.y,team_back.w,team_back.h,174);
    label(541,58,1,15,"D  INDIETRO");
    if(team_wait)label(21,87,1,143,"1-4 O CLIC SUL NOME");
    else label(23,87,1,45,"AGENTE");
    if(options){
        SDL_Rect r=team_wait_button;
        ink(r.x,r.y,r.w,r.h,team_wait?166:20);edge(r.x,r.y,r.w,r.h,team_wait?174:43);
        label(r.x+10,r.y+6,1,team_wait?15:142,"%s",team_wait?"V  PROPOSTE":"V  ATTESA");
        for(int i=0;i<2;i++){
            if(team_wait){
                label(154+242*i,76,1,254,"%s",i?"DANNO":"PASSO");
                label(154+242*i,89,1,143,"OGGI         VITTORIA    SUPPORTO");
                continue;
            }
            label(158+242*i,87,1,i==team_focus?254:45,"%s  %s",i?"DANNO":"PASSO",i==team_focus?"[1 - 4]":"");
            label(302+242*i,87,1,45,"PENALITA");
        }
    }else if(team_forecast){
        const char *names[]={"OGGI","VITTORIA NORMALE","CON SUPPORTO VETERANO"};
        for(int i=0;i<3;i++){
            int x=146+161*i;
            label(x+5,78,1,i?142:254,"%s",names[i]);
            label(x+5,91,1,45,"GRADI   FISIO   COSTO CR");
        }
    }else{
        for(int z=0;z<5;z++)label(154+62*z,87,1,45,"%s",zones_ui[z]);
        label(463,87,1,45,"FISIO");
        label(542,87,1,45,"TOTALE CR");
    }
    for(int a=0;a<4;a++){
        SDL_Rect name=team_cell(a,-1);
        int cost=team_care_cost(a),y=name.y;
        totals[0]+=cost;
        ink(16,y,608,36,19);
        if(!arc_roster(a)){label(24,y+14,1,45,"%d  POSTO VACANTE",a+1);continue;}
        int excluded=team_wait && (team_excluded&(1u<<a));
        ink(16,y,124,36,excluded?33:a==arc_agent?166:20);
        edge(16,y,124,36,excluded?36:a==arc_agent?174:cost?43:36);
        label(24,y+7,1,15,"%d  %.12s",a+1,callsign(a));
        if(team_wait){
            label(42,y+21,1,excluded?222:142,"%s",excluded?"ESCLUSO":"INCLUSO");
            draw_team_wait(a,&wait);continue;
        }
        label(42,y+21,1,cost?142:45,"%s",!cost?"IN SALUTE":options?"CONFRONTO":"APRI PIANO");
        if(options){draw_team_options(a);continue;}
        if(team_forecast){
            for(int i=0;i<3;i++){
                int x=146+161*i;
                CareRemainder r=team_care_estimate(a,i);
                if(i)totals[i]+=r.cost;
                ink(x,y,156,36,i==1?33:20);
                label(x+11,y+9,1,r.grade?15:45,"%2d",r.grade);
                label(x+65,y+9,1,r.left?15:45,"%d",r.left);
                label(x+113,y+9,1,!r.cost?142:r.cost>ingame.Credits?222:15,"%5d",r.cost);
                ink(x+6,y+25,144,3,37);
                if(cost)ink(x+6,y+25,144*r.cost/cost,3,i?142:254);
            }
            continue;
        }
        for(int z=0;z<5;z++){
            SDL_Rect r=team_cell(a,z);
            int g=body_of(a)->trauma[z],color=g==3?222:g==2?254:142;
            ink(r.x,y,r.w,r.h,g?20:33);
            if(g)edge(r.x,y,r.w,r.h,43);
            label(r.x+26,y+7,1,g?color:45,"%d",g);
            for(int i=0;i<3;i++)ink(r.x+9+i*14,y+23,12,4,i<g?color:37);
        }
        int recovery=wounds[staff_id(a)];
        label(475,y+14,1,recovery?254:45,"%d",recovery);
        label(543,y+14,1,cost>ingame.Credits?222:cost?15:45,"%5d",cost);
    }
    if(team_forecast){
        ink(16,268,608,35,20);
        label(24,275,1,15,"CURE TOTALI");
        label(24,289,1,45,"SALDO DOPO LE CURE");
        for(int i=0;i<3;i++){
            int x=146+161*i;
            long long balance=(long long)ingame.Credits-totals[i];
            label(x+6,275,1,254,"%5d CR",totals[i]);
            label(x+6,289,1,balance<0?222:142,"%+lld CR",balance);
        }
        label(17,312,1,45,"BARRE  COSTO RESIDUO RISPETTO A OGGI     GRADI  SOMMA DEI TRAUMI DELLE CINQUE ZONE");
        label(17,336,1,143,"UNA VITTORIA SENZA NUOVE FERITE     SUPPORTO  VETERANO SCHIERATO E SOPRAVVISSUTO");
        label(17,350,1,45,"1 - 4 O CLIC SUL NOME  PIANO DI OGGI     7  TRAUMI     D  INDIETRO     INVIO BLOCCATO");
        return;
    }
    if(team_wait){
        ink(16,264,124,29,20);
        if(wait.included==wait.occupied)label(24,269,1,254,"SQUADRA CR");
        else label(24,269,1,254,"%d SU %d  CR",wait.included,wait.occupied);
        label(24,281,1,15,"SALDO BUDGET");
        for(int i=0;i<2;i++){
            ink(146+242*i,264,236,29,20);
            for(int j=0;j<3;j++){
                SDL_Rect tile=team_scenario(FIT_STRIDE+i,j);
                int x=tile.x+4,cost=wait.total[i][j];
                long long balance=(long long)wait.budget-cost;
                label(x,269,1,254,"%5d",cost);
                label(x,281,1,balance<0?222:142,"%+5lld",balance);
            }
        }
        label(24,299,1,15,"ENTRO IL BUDGET");
        label(158,299,1,222,"OLTRE IL BUDGET");
        label(302,299,1,142,"0 CR  RECUPERO NATURALE");
        label(460,299,1,15,"BUDGET %ld CR",wait.budget);
        ink(16,310,124,14,20);
        label(24,313,1,15,"PASSO + DANNO");
        const char *scenario[]={"OGGI","VITTORIA","SUPPORTO"};
        for(int j=0;j<3;j++){
            TeamBill bill=team_wait_both(&wait,j);
            SDL_Rect tile=team_scenario(FIT_BOTH,j);
            int x=tile.x+4;
            ink(tile.x,tile.y,tile.w,tile.h,20);
            label(x,313,1,15,"%s",scenario[j]);
            label(x+51,313,1,254,"%5d",bill.cost);
            label(x+86,313,1,bill.balance<0?222:142,"%+5lld",bill.balance);
        }
        SDL_Rect target=team_scenario(team_fit_target,team_fit_rest);
        edge(target.x,target.y,target.w,target.h,174);
        TeamFit group=team_affordable(&wait,team_fit_rest,team_fit_target,team_excluded);
        SDL_Rect trim=team_trim_button;
        int reduce=group.count && group.count<wait.included;
        ink(trim.x,trim.y,trim.w,trim.h,reduce?20:33);
        edge(trim.x,trim.y,trim.w,trim.h,reduce?43:36);
        if(!wait.included)label(trim.x+20,trim.y+6,1,45,"G  GRUPPO VUOTO");
        else if(!group.count)label(trim.x+20,trim.y+6,1,222,"G  FUORI BUDGET");
        else label(trim.x+20,trim.y+6,1,reduce?142:45,reduce?"G  RIDUCI A %d/%d":"G  GRUPPO OK %d/%d",
                   group.count,wait.included);
        TeamFit fit=team_affordable(&wait,team_fit_rest,team_fit_target,0);
        SDL_Rect pick=team_fit_button;
        int selected=fit.excluded==(team_excluded&wait.roster);
        ink(pick.x,pick.y,pick.w,pick.h,selected?166:20);
        edge(pick.x,pick.y,pick.w,pick.h,selected?174:43);
        if(team_fit_target==FIT_BOTH)
            label(pick.x+14,pick.y+6,1,selected?15:142,"M  %s %d SU %d",
                  team_fit_rest?scenario[team_fit_rest]:"MAX OGGI",fit.count,wait.occupied);
        else
            label(pick.x+(team_fit_rest?8:20),pick.y+6,1,selected?15:142,"M %s %s %d/%d",
                  team_fit_target==FIT_STRIDE?"PASSO":"DANNO",scenario[team_fit_rest],fit.count,wait.occupied);
        SDL_Rect all=team_all_button;
        int filtered=wait.included<wait.occupied;
        ink(all.x,all.y,all.w,all.h,filtered?20:33);
        edge(all.x,all.y,all.w,all.h,filtered?43:36);
        label(all.x+16,all.y+6,1,filtered?142:45,"0  TUTTI");
        label(17,350,1,143,"FRECCE O CLIC SUI TOTALI   STIMA SENZA NUOVE FERITE   SUPPORTO  VETERANO SCHIERATO E SOPRAVVISSUTO");
        return;
    }
    if(options){
        label(17,273,1,15,"LIMITE");
        for(int i=0;i<3;i++){
            SDL_Rect r=team_limits[i];
            int enabled=team_limit_step(team_directions[i])!=team_limit;
            ink(r.x,r.y,r.w,r.h,enabled?20:33);edge(r.x,r.y,r.w,r.h,enabled?43:36);
            label(r.x+12,r.y+7,1,enabled?142:45,"%s",i==0?"-":i==1?"+":"B RIPRISTINA");
        }
        label(261,273,1,team_limit?254:15,"RISERVA %ld CR",ingame.Credits-team_budget());
        label(442,273,1,142,"RECUPERO");
        label(516,273,1,222,"PENALITA RESIDUA");
        label(17,292,1,15,"CLIC SULLA PROPOSTA   O   SINISTRA / DESTRA  COLONNA     1 - 4  AGENTE     5 / 6  MIGLIORE");
    }else{
        int total=totals[0];
        long balance=ingame.Credits-total;
        ink(16,270,608,30,20);
        label(24,281,1,15,"TUTTE LE ZONE E FISIOTERAPIA");
        label(248,281,1,254,"%d CR",total);
        label(398,281,1,balance<0?222:142,"%s %ld CR",balance<0?"MANCANO":"RESTANO",labs(balance));
    }
    for(int i=0;i<2;i++){
        TeamGoal goal=team_goal(i);
        SDL_Rect r=team_goals[i];
        int enabled=goal.agent>=0;
        ink(r.x,r.y,r.w,r.h,enabled?20:33);edge(r.x,r.y,r.w,r.h,enabled?43:36);
        label(r.x+8,r.y+7,1,enabled?142:45,"%s",i?"6 DANNO":"5 PASSO");
        if(enabled){
            label(r.x+66,r.y+7,1,15,"AG %02d",goal.agent+1);
            label(r.x+120,r.y+7,1,142,"+%d%%",goal.choice.gain);
            label(r.x+178,r.y+7,1,254,"%4d CR",goal.choice.cost);
        }else label(r.x+66,r.y+7,1,45,"%s",options && team_zero?"NESSUNA PROPOSTA":"NESSUN GUADAGNO");
    }
    if(team_ceiling())
        label(508,312,1,254,"LIMITE %d CR",team_ceiling());
    else label(508,312,1,45,"LIMITE LIBERO");
    if(options){
        SDL_Rect r=team_objective;
        ink(r.x,r.y,r.w,r.h,team_zero?166:20);edge(r.x,r.y,r.w,r.h,team_zero?174:43);
        label(26,334,1,15,"9  OBIETTIVO %s",team_zero?"ZERO":"MAX");
        label(158,334,1,143,"%s",team_zero?"PENALITA ZERO   5 / 6  AL MINOR COSTO":"5 / 6  MASSIMO RECUPERO ENTRO IL LIMITE");
    }
    else label(17,336,1,143,"1 - 4 O CLIC SUL NOME  TRAUMA PIU GRAVE      CLIC SUL GRADO  SCEGLI LA ZONA");
    label(17,350,1,45,"D  INDIETRO     CAMBIARE AGENTE O ZONA SCARTA IL PIANO APERTO     INVIO BLOCCATO");
}
static void clinic_click(int button,int x,int y){
    SDL_Point mouse={x,y};
    if(button==SDL_BUTTON_LEFT && team_care_available() && !clinic_compare && !clinic_confirm &&
       SDL_PointInRect(&mouse,&visor_button)){team_care_toggle();return;}
    if(!arc_roster(arc_agent))return;
    if(clinic_confirm==PLAN_OP){
        if(button==SDL_BUTTON_LEFT)for(int i=0;i<2;i++)if(SDL_PointInRect(&mouse,care_steps+i)){
            clinic_key(i?SDLK_9:SDLK_8);return;
        }
        if(button==SDL_BUTTON_LEFT && SDL_PointInRect(&mouse,&visor_button)){
            clinic_key(SDLK_7);return;
        }
        // No click-through to zone or module rows beneath the preview.
        if(care_plan.forecast && x>=230 && x<623 && y>=74 && y<212)return;
    }
    if(button==SDL_BUTTON_LEFT && SDL_PointInRect(&mouse,&energy_button) && arc_person(arc_agent)){
        clinic_key(SDLK_m);return;
    }
    if(button==SDL_BUTTON_LEFT && SDL_PointInRect(&mouse,&visor_button) &&
       arc_person(arc_agent) && body_of(arc_agent)->fitted[EYES]){
        clinic_key(SDLK_o);return;
    }
    scanner_click(button,x,y);
    if(x<230 || x>=623)return;
    if(button==SDL_BUTTON_RIGHT && x<306 && y>=312 && y<327 && power_controls(arc_agent)){
        clinic_key(SDLK_2);return;
    }
    if(button==SDL_BUTTON_LEFT && y>=312 && y<327 && power_controls(arc_agent)){
        int i=(x-230)/79;
        if((x-230)%79<76 && (i!=4 || bus[arc_agent].standby))clinic_key(power_keys[i]);
        return;
    }
    int right=button==SDL_BUTTON_RIGHT;
    int field=arc_person(arc_agent)!=NULL;
    if(right && !field && (ingame.DisplayMode!=DpM_PURPLEMNU || screentype!=SCRT_CRYO))return;
    if(!right && button!=SDL_BUTTON_LEFT)return;
    if(!right && clinic_compare && SDL_PointInRect(&mouse,&care_button)){
        clinic_key(SDLK_p);return;
    }
    if(!right && clinic_confirm==PLAN_OP){
        for(int i=0;i<3;i++)if(SDL_PointInRect(&mouse,care_limits+i)){
            clinic_key(i==0?SDLK_5:i==1?SDLK_6:SDLK_b);return;
        }
        for(int i=0;i<2;i++)if(SDL_PointInRect(&mouse,care_goals+i)){
            clinic_key(i?SDLK_4:SDLK_3);return;
        }
        for(int i=0;i<2;i++)for(int plus=0;plus<2;plus++){
            SDL_Rect r=care_step_button(i,plus);
            if(SDL_PointInRect(&mouse,&r)){care_adjust(i,plus?1:-1);return;}
        }
    }
    if(!clinic_lab && y>=74 && y<209){
        if((y-74)%27>=24)return;
        clinic_zone=(y-74)/27;
    }else if(clinic_lab && y>=84 && y<212){
        if((y-84)%16>=15)return;
        branch=(y-84)/16;
    }else if(clinic_compare && !right && x>=236 && x<621 && y>=246 && y<288 && (y-246)%14<12){
        // A click can only request a quote. Enter remains the only way to pay.
        const SDL_Keycode keys[]={SDLK_t,SDLK_f,SDLK_h};
        const int ops[]={LOCAL_OP,PHYSIO_OP,REHAB_OP};
        int row=(y-246)/14;
        CareQuote q=care_quote(ops[row]);
        if(q.cost && q.balance>=0)clinic_key(keys[row]);
        return;
    }else return;
    clinic_select();
    if(right)clinic_key(field?SDLK_SPACE:SDLK_q);
}
static void draw_care_quotes(int z){
    const int ops[]={LOCAL_OP,PHYSIO_OP,REHAB_OP};
    const char *names[]={"T TRAUMA","F FISIO","H TERAPIA"};
    ink(236,217,385,91,33);
    label(241,220,1,15,"CONFRONTO CURE  /  %s   TRAUMA %d/3   RECUPERO %d VITT.",
        zones_ui[z],body_of(arc_agent)->trauma[z],wounds[staff_id(arc_agent)]);
    label(241,234,1,45,"CURA          COSTO     PASSO    DANNO     BILANCIO");
    for(int i=0;i<3;i++){
        CareQuote q=care_quote(ops[i]);
        int y=248+14*i;
        if(q.cost && q.balance>=0)ink(236,y-2,385,12,19);
        label(241,y,1,q.cost?15:45,"%s",names[i]);
        if(!q.cost){label(325,y,1,45,"NON NECESSARIA");continue;}
        label(325,y,1,142,"%4d CR   +%d%%      +%d%%",q.cost,q.stride,q.damage);
        label(499,y,1,q.balance<0?222:142,"%s %ld CR",q.balance<0?"MANCANO":"RESTANO",labs(q.balance));
    }
    SDL_Rect r=care_button;
    ink(r.x,r.y,r.w,r.h,20);edge(r.x,r.y,r.w,r.h,43);
    label(r.x+7,r.y+4,1,142,"P  PIANO CURE");
    label(342,294,1,254,"T F H  PREVENTIVO  Q  INDIETRO  INVIO BLOCCATO");
}
static void draw_care_plan(int z){
    CareQuote q=care_quote(PLAN_OP);
    int current=care_matches(arc_agent,z);
    ink(236,217,385,91,33);
    label(241,220,1,15,"PIANO CURE  /  %s",zones_ui[z]);
    label(431,220,1,142,"PASSO +%d%%    DANNO +%d%%",q.stride,q.damage);
    label(241,232,1,45,"TRATTAMENTO          QUANTITA      PRIMA > DOPO       COSTO");
    for(int i=0;i<2;i++){
        int n=i?care_plan.physio:care_plan.local,limit=i?care_plan.left:care_plan.grade;
        int y=246+18*i;
        label(241,y,1,limit?15:45,"%s",i?"2 FISIOTERAPIA":"1 TRAUMA LOCALE");
        for(int plus=0;plus<2;plus++){
            SDL_Rect r=care_step_button(i,plus);
            int enabled=plus?n<limit:n>0;
            ink(r.x,r.y,r.w,r.h,enabled?20:33);edge(r.x,r.y,r.w,r.h,enabled?43:36);
            label(r.x+9,r.y+4,1,enabled?142:45,"%s",plus?"+":"-");
        }
        label(392,y,1,n?254:45,"%d",n);
        label(451,y,1,n?142:45,"%d > %d %s",limit,limit-n,i?"VITT.":"GRADI");
        label(554,y,1,n?15:45,"%4d CR",i?care_price(0,n):care_price(n,0));
    }
    int limit=care_plan.ceiling,over=limit && q.cost>limit;
    label(241,281,1,254,"TOTALE %d CR",q.cost);
    if(over && q.balance>=0)label(432,281,1,222,"OLTRE LIMITE DI %d CR",q.cost-limit);
    else label(432,281,1,q.balance<0?222:142,"%s %ld CR",q.balance<0?"MANCANO":"RESTANO",labs(q.balance));
    for(int i=0;i<2;i++){
        SDL_Rect r=care_goals[i];
        CareChoice best=care_best(i);
        int active=best.gain && care_plan.local==best.local && care_plan.physio==best.physio;
        ink(r.x,r.y,r.w,r.h,active?166:best.gain?20:33);
        edge(r.x,r.y,r.w,r.h,active?174:best.gain?43:36);
        label(r.x+6,r.y+4,1,active?15:best.gain?142:45,"%s",i?"4 DANNO":"3 PASSO");
        if(best.gain)label(r.x+58,r.y+4,1,active?15:254,"+%d%%",best.gain);
        else label(r.x+58,r.y+4,1,45,"--");
    }
    const char *action=!current?"DIAGNOSI CAMBIATA":!q.cost?"SCEGLI LE QUANTITA":
        q.balance<0 || over?"RIDUCI IL TOTALE":"INVIO  CONFERMA";
    label(441,296,1,15,"P SCARTA   %s",action);
    label(236,316,1,15,"LIMITE");
    for(int i=0;i<3;i++){
        SDL_Rect r=care_limits[i];
        int enabled=current && (i==2?limit!=0:care_limit_step(i)!=limit);
        ink(r.x,r.y,r.w,r.h,enabled?20:33);edge(r.x,r.y,r.w,r.h,enabled?43:36);
        label(r.x+8,r.y+4,1,enabled?142:45,"%s",i==0?"5 -":i==1?"6 +":"B LIBERO");
    }
    if(limit){
        label(333,316,1,over?222:254,"%4d CR",limit);
        long reserved=ingame.Credits-care_budget();
        label(510,316,1,142,"%s %ld CR",reserved>9999999?"MIN":"RISERVA",reserved);
    }else label(336,316,1,45,"LIBERO");
}
static void draw_care_forecast(int z){
    ink(230,74,393,136,19);
    edge(230,74,393,136,43);
    if(!care_matches(arc_agent,z)){
        label(241,83,1,222,"DIAGNOSI CAMBIATA   /   RIAPRI IL PIANO");
        return;
    }
    label(241,82,1,15,"DOPO UNA VITTORIA  /  %s  /  SENZA NUOVE FERITE",zones_ui[z]);
    label(241,99,1,45,"SQUADRA");
    label(319,99,1,45,"OGGI");
    label(394,99,1,45,"TRAUMA");
    label(449,99,1,45,"RECUPERO");
    label(530,99,1,45,"CURE RESIDUE");
    for(int care=1;care<=2;care++)for(int apply=0;apply<2;apply++){
        CareRemainder r=care_after_win(care_plan,apply,care);
        int y=116+37*(care-1)+16*apply;
        int col=apply?142:15;
        ink(236,y-4,381,15,apply?20:33);
        if(!apply)label(241,y,1,care==2?254:15,care==2?"VETERANO":"NORMALE");
        label(319,y,1,col,apply?"PIANO":"ATTENDI");
        label(402,y,1,col,"%d/3",r.grade);
        label(449,y,1,col,"%d VITT.",r.left);
        label(548,y,1,col,"%4d CR",r.cost);
    }
    label(241,193,1,254,"VETERANO = SUPPORTO IN MISSIONE SOPRAVVISSUTO");
}
static void draw_clinic(void){
    if(clinic_board){draw_team_care();return;}
    int a=arc_agent,z=clinic_zone;
    draw_agent_picker();
    const char *panel=clinic_lab?"INNESTI":"MODULI";
    if(arc_person(a)){
        label(17,336,1,143,"L %s  V VISTA  C STRATO  Z ZOOM  P/2 PRIORITA  B RISERVA %d%%  SPAZIO/DX ON/OFF  TAB OFFICINA",
            panel,reserve_pct[bus[a].reserve_mode]);
        int solo=bus[a].solo,paused=bus[a].standby;
        const char *power=!paused?"S SOSPENDI":bus[a].one_pulse?"S RIATTIVA  U ANNULLA":"S RIATTIVA  U IMPULSO";
        label(17,350,1,paused?222:solo?254:45,"< > AGENTE  SU GIU ZONA  G TRAUMI  I ISOLA / RIPRISTINA  %s  %s  ESC",
            solo?zones_ui[solo-1]:"GRUPPO",power);
    }else if(clinic_confirm==PLAN_OP){
        for(int i=0;i<2;i++){
            SDL_Rect r=care_steps[i];
            int count=care_editable()?(i?care_last-care_cursor:care_cursor):0;
            ink(r.x,r.y,r.w,r.h,count?20:33);edge(r.x,r.y,r.w,r.h,count?43:36);
            label(r.x+8,r.y+6,1,count?142:45,"%s",i?"9 RIPETI":"8 ANNULLA");
            label(r.x+74,r.y+6,1,count?254:45,"%02d",count);
        }
        label(230,336,1,143,"1 2 QUANTITA    3 4 OBIETTIVO    5 6 LIMITE    B SENZA LIMITE");
        label(230,350,1,45,"7 PREVISIONE    P SCARTA PIANO    INVIO PAGA    ESC CHIUDI");
    }else{
        label(17,336,1,143,"L %s  V VISTA  C STRATO  Z ZOOM  R RIPARA  T TRAUMA  F FISIO  H TERAPIA  Q CURE  SPAZIO ON/OFF",panel);
        label(17,350,1,45,"< > AGENTE  SU GIU ZONA  G TRAUMI  + - %s  INVIO CONFERMA  TAB OFFICINA  ESC  SALVA LA CAMPAGNA",clinic_lab?"MODULO":"LIVELLO");
    }
    int team_button=team_care_available() && !clinic_compare && !clinic_confirm;
    if(team_button){
        SDL_Rect r=visor_button;
        ink(r.x,r.y,r.w,r.h,20);edge(r.x,r.y,r.w,r.h,43);
        label(r.x+18,r.y+6,1,142,"D  TRIAGE");
    }
    if(!arc_roster(a)){label(224,150,2,28,"POSTO VACANTE");return;}
    scanner(a);
    if(power_controls(a))draw_power_controls(a,z);
    struct Thing *t=arc_person(a);
    int visor=t && body_of(a)->fitted[EYES];
    int planning=clinic_confirm==PLAN_OP;
    label(230,49,2,15,visor || planning || team_button?"%.12s":"%.19s",callsign(a));
    if(planning){
        SDL_Rect r=visor_button;
        int show=care_plan.forecast;
        ink(r.x,r.y,r.w,r.h,show?166:20);
        edge(r.x,r.y,r.w,r.h,show?174:43);
        label(r.x+7,r.y+6,1,show?15:142,show?"7  INDIETRO":"7  PREVISIONE");
    }else if(visor){
        SDL_Rect r=visor_button;
        int plain=bus[a].plain_view,live=!plain && drive_level(a,MODGRP_BRAIN);
        ink(r.x,r.y,r.w,r.h,live?166:20);
        edge(r.x,r.y,r.w,r.h,live?174:43);
        label(r.x+5,r.y+7,1,live?15:plain?142:254,"%s",plain?"O  VISTA BASE":live?"O  VISORE ON":"O  IN ATTESA");
    }
    if(t){
        int minimum=drive_reserve(a,t),pin=bus[a].monitor;
        SDL_Rect r=energy_button;
        ink(r.x,r.y,r.w,r.h,pin?166:20);
        edge(r.x,r.y,r.w,r.h,pin?174:43);
        ink(611,49,10,18,pin?174:36);
        label(614,54,1,pin?17:15,"M");
        label(483,49,1,142,"ENERGIA %d/%d",t->U.UPerson.Energy,t->U.UPerson.MaxEnergy);
        label(483,60,1,t->U.UPerson.Energy<minimum?222:254,"RISERVA %d%% MIN %d",
            reserve_pct[bus[a].reserve_mode],minimum);
    }else label(482,53,1,254,"CREDITI %ld",ingame.Credits);
    Anatomy *p=body_of(a);
    int h=clinic_color(a,z);
    ink(230,214,393,96,33);ink(230,214,3,96,h+12);
    if(planning && care_plan.forecast){
        draw_care_forecast(z);
        draw_care_plan(z);
        return;
    }
    if(clinic_lab)lab_panel(a);
    else {
    Augment *c=aug+staff_id(a);
    int ticks=ticks_to_pulse(a);
    PulsePlan plan=t?plan_after_ticks(a,t,ticks):(PulsePlan){0};
    for(int j=0;j<5;j++){
        int y=74+27*j,n=implant_level(a,j),s=drive_state(a,j),h=clinic_color(a,j);
        int on=c->enabled&(1<<j);

        ink(230,y,393,24,j==z?h+3:19);ink(230,y,3,24,h+12);
        if(j==z)edge(230,y,393,24,h+10);
        label(240,y+8,1,15,"%s",zones_ui[j]);
        trauma_marker(y,p->trauma[j]);
        if(t && on && n)label(384,y+8,1,(plan.mask&(1<<j))?142:222,"%s",(plan.mask&(1<<j))?"+":"-");
        for(int k=0;k<(j==4?4:3);k++)ink(302+12*k,y+8,9,7,k<n?h+12:37);
        if(t && (bus[a].priority==j+1 || bus[a].secondary==j+1)){
            int first=bus[a].priority==j+1;
            ink(349,y+6,10,11,first?254:142);
            label(352,y+8,1,17,first?"1":"2");
        }
        label(362,y+8,1,on?142:42,"%s",on?"ON":"--");
        label(398,y+8,1,h+14,"%s",!t && s==4?"PRONTO":conditions_ui[s]);
        if(s==1 || s==2){
            int ticks=s==1?c->recovery[j]:bus[a].fault[j];
            ink(477,y+9,78,4,36);ink(477,y+9,78*ticks/192,4,h+12);
            label(563,y+8,1,15,"%3d T",ticks);
        }else if(n)label(495,y+8,1,45,"%s",functions_ui[j]);
        if(t && n){
            int limit=stress_limit(n),stress=bus[a].stress[j];
            // One segment per stress point, grouped in threes.
            for(int i=0;i<limit;i++)
                ink(302+6*i+2*(i/3),y+18,5,2,i<stress?stress_color(stress,limit):37);
        }
    }
    int cur=implant_level(a,z);
    int level=t?cur:clinic_level;
    label(241,220,1,15,"%s  /  %s LV %d",zones_ui[z],t?"INSTALLATO":"PROPOSTO",level);
    if(t && cur){
        int stress=bus[a].stress[z],limit=stress_limit(cur);
        label(478,220,1,stress_color(stress,limit),"STRESS %d / %d",stress,limit);
    }
    if(t)label(241,233,1,142,"%s %+d%%   CONSUMO %d / 16 T",effects_ui[z],drive_level(a,z)*drive_pct[z],drive_level(a,z)?circuit_cost(a,z,cur):0);
    else label(241,233,1,142,"%s %+d%% > %+d%%    CONSUMO %d > %d / 16 T",effects_ui[z],cur*drive_pct[z],level*drive_pct[z],
        cur?circuit_cost(a,z,cur):0,level?circuit_cost(a,z,level):0);
    if(t && bus[a].one_pulse)
        label(241,246,1,plan.cost?254:222,"IMPULSO SINGOLO TRA %d T   %d / %d   POI SOSPENSIONE",ticks,plan.cost,plan.demand);
    else if(t && bus[a].standby)
        label(241,246,1,222,"TRA %d T   ALIMENTAZIONE SOSPESA   CONSUMO 0   S RIATTIVA",ticks);
    else if(t)label(241,246,1,plan.cost<plan.demand?254:46,"IMPULSO TRA %d T   %d / %d   ENERGIA DOPO %d   RISERVA %d%%",
        ticks,plan.cost,plan.demand,t->U.UPerson.Energy-plan.cost,reserve_pct[bus[a].reserve_mode]);
    else label(241,246,1,254,"COSTO %d CR   RECUPERO %d T    ATTUALE LV %d",10*mod_defs[cybmod_type(z,level)].Cost,64+32*level,cur);
    const char *err=clinic_order(0);
    if(t && bus[a].standby){
        PulsePlan resume=active_plan_after_ticks(a,t,ticks);
        int ready=resume.mask&(1<<z);
        label(241,259,1,ready?142:254,"%s  %d / %d   ENERGIA %d   %s %s",
            bus[a].one_pulse?"IN CODA":"SE RIATTIVI",
            resume.cost,resume.demand,t->U.UPerson.Energy-resume.cost,zones_ui[z],ready?"SI":"NO");
    }else if(t){
        int available=drive_margin(a,t);
        int draw=cur?circuit_cost(a,z,cur):0;
        label(241,259,1,draw>available?222:142,"MARGINE %d   /   SOLO %s %d OGNI 16 T",available,zones_ui[z],draw);
    }else label(241,259,1,45,"%s",err?err:"INVIO PER PREPARARE L'INTERVENTO");
    }
    if(clinic_compare){draw_care_quotes(z);return;}
    if(clinic_confirm==PLAN_OP){draw_care_plan(z);return;}
    ink(240,273,370,1,39);
    if(t){
        int priority=bus[a].priority;
        if(bus[a].secondary)
            label(241,279,1,254,"USURA %d%%  TRAUMA %d/3  1 %s  2 %s",p->wear[z],p->trauma[z],
                zones_ui[priority-1],zones_ui[bus[a].secondary-1]);
        else label(241,279,1,priority?254:45,"USURA %d%%   TRAUMA %d/3   PRIORITA %s",p->wear[z],p->trauma[z],
            priority?zones_ui[priority-1]:"NESSUNA");
    }else label(241,279,1,p->wear[z]>=75?222:45,"USURA %d%%   TRAUMA %d/3   R %d CR   H %d CR",p->wear[z],p->trauma[z],clinic_cost(FIX_OP),clinic_cost(REHAB_OP));
    int penalty=trauma_penalty(a,z);
    if(penalty)label(539,279,1,222,"%s -%d%%",z==MODGRP_LEGS?"PASSO":"DANNO",penalty);
    if(clinic_confirm==RESEARCH_OP)label(241,294,1,254,"INVIO  SVILUPPA PER %d COMPONENTI",research_price());
    else if(clinic_confirm==PHYSIO_OP){
        int left=wounds[staff_id(a)],gain=care_quote(PHYSIO_OP).stride;
        ink(236,217,383,55,33);
        label(241,220,1,15,"FISIOTERAPIA  /  CONVALESCENZA GENERALE");
        label(241,233,1,142,"PENALITA AL PASSO   %d%% > %d%%",-stride_penalty(a),gain-stride_penalty(a));
        label(241,246,1,45,"TRAUMI LOCALI E INNESTI INVARIATI");
        label(241,259,1,142,"RESIDUO %ld CR   FRECCE ANNULLANO",ingame.Credits-clinic_cost(PHYSIO_OP));
        label(241,294,1,254,"INVIO  FISIO  %d > %d VITT.   PASSO +%d%%   %d CR",
            left,left-1,gain,clinic_cost(PHYSIO_OP));
    }
    else if(clinic_confirm==LOCAL_OP)
        label(241,294,1,254,"INVIO  TRAUMA %d > %d   %d CR   RECUPERO INVARIATO",
            p->trauma[z],p->trauma[z]-1,clinic_cost(LOCAL_OP));
    else if(clinic_confirm){
        const char *actions[]={"","INTERVENTO","","MODULO","RIPARAZIONE","TERAPIA"};
        int cost=clinic_confirm==1?10*mod_defs[cybmod_type(z,clinic_level)].Cost:clinic_cost(clinic_confirm);
        label(241,294,1,254,"INVIO  %s  %d CR    FRECCE ANNULLANO",actions[clinic_confirm],cost);
    }else label(241,294,1,142,"%.60s",*arc_msg?arc_msg:"L  CAMBIA PANNELLO   /   SPAZIO  COMMUTA CIRCUITO");
}
