// SPDX-License-Identifier: GPL-2.0-or-later
// Branches share the five native sockets. Choice 0 leaves a branch empty.
enum { MOTOR, ARMS, CORE, MIND, SHELL, EYES, SPINE, BLOOD, BRANCHES };
enum { RESEARCH_OP=2, FIT_OP, FIX_OP, REHAB_OP, LOCAL_OP, PHYSIO_OP, PLAN_OP };
typedef struct {Uint8 fitted[BRANCHES],wear[5],trauma[5],scars;} Anatomy;
typedef struct {Uint32 plans,parts;} Laboratory;
static Anatomy anatomy[256];
static Laboratory laboratory;
static const int socket_for[]={0,1,2,3,4,3,2,2};
static const char *branches[]={"GAMBE","BRACCIA","TORACE","NEURALE","PELLE","OCCHI","COLONNA","SANGUE"};
typedef struct {const char *name,*effect;int draw;} Device;
static const Device devices[BRANCHES][3]={
    {{"AMMORTIZZATORI","TRAUMA ALLE GAMBE -50%",2},{"SCATTO","PASSO +12% CON ENERGIA SOPRA IL 50%",5},{"PASSO FELPATO","NESSUNA TRACCIA DURANTE IL MOVIMENTO",2}},
    {{"STABILIZZATORI","RECUPERO DAL RINCULO PIU RAPIDO",2},{"SERVOMOTORI","DANNO DELLE AUTOMATICHE +8%",4}},
    {{"CUORE","GUARISCE 1 PV OGNI 32 T FINO AL 60%",4},{"BATTERIA","COSTO ALTRI CIRCUITI -20%",1},{"REATTORE","CALORE ARMI -0.5% PER PASSO",6}},
    {{"COPROCESSORE","COSTO PERSUASIONE -10%",2},{"RIFLESSI","GUASTI TEMPORANEI -25%",4}},
    {{"PIASTRE REATTIVE","DANNO RAP -18%",3},{"ISOLANTE","DANNO DA FASCI -10%",3},{"MIMETISMO","RIFLESSI DELLA TUTA ATTENUATI",3}},
    {{"TERMOGRAFIA","EVIDENZIA LE SAGOME VISIBILI",3},{"NOTTURNA","AMPLIFICA LE OMBRE NELLA SCENA",3},{"INGRANDITORE","LENTE 2X AL CENTRO DELLA VISUALE",4}},
    {{"INTERFACCIA","STRESS NEURALE DIMEZZATO",2},{"COORDINAZIONE","PASSO +5% CON GAMBE ALIMENTATE",3}},
    {{"NANORIPARAZIONE","RIPARA 1% DI USURA OGNI 64 T",5},{"FILTRO IONICO","DIMEZZA LE INTERFERENZE ELETTRICHE",2}}
};
static int clinic_lab,branch,choice=1,clinic_view,clinic_layer,clinic_zoom;
static Uint32 surgery_at;
static int surgery_id=-1,surgery_zone;
static int branch_count(int b){return devices[b][2].name?3:2;}
static Anatomy *body_of(int a){return anatomy+staff_id(a);}
static int trauma_penalty(int a,int z){
    return (z==MODGRP_LEGS || z==MODGRP_ARMS)?2*body_of(a)->trauma[z]:0;
}
static unsigned design_bit(int b,int n){return 1u<<(3*b+n-1);}
static int powered(int a,int b,int n){
    return a>=0 && body_of(a)->fitted[b]==n && (bus[a].online&(1<<socket_for[b]));
}
static int circuit_preview(int a,int z,int level,int replacing,int proposed){
    if(!level)return 0;
    int cost=drive_cost[z]+level;
    for(int b=0;b<BRANCHES;b++){
        int n=b==replacing?proposed:body_of(a)->fitted[b];
        if(n && socket_for[b]==z)cost+=devices[b][n-1].draw;
    }
    return cost;
}
static int circuit_cost(int a,int z,int level){
    return circuit_preview(a,z,level,-1,0);
}
// Each branch occupies three bits, with projects researched in order.
static int valid_laboratory(Laboratory lab){
    if(lab.parts>9999 || (lab.plans>>(3*BRANCHES)))return 0;
    for(int b=0;b<BRANCHES;b++){
        unsigned plans=(lab.plans>>(3*b))&7u;
        // Only contiguous low bits (0, 1, 3, 7) within the catalogue are valid.
        if((plans & (plans+1)) || (plans>>branch_count(b)))return 0;
    }
    return 1;
}
static int valid_anatomy(const Anatomy *p,Laboratory lab){
    if(p->scars>31)return 0;
    for(int z=0;z<5;z++)if(p->wear[z]>100 || p->trauma[z]>3)return 0;
    for(int b=0;b<BRANCHES;b++){
        int n=p->fitted[b];
        if(n>branch_count(b) || (n && !(lab.plans&design_bit(b,n))))return 0;
    }
    return 1;
}
static void surgery(int a,int z){
    surgery_id=staff_id(a);surgery_zone=z;surgery_at=SDL_GetTicks();
}
// A draft lives only while the clinic holds a PLAN_OP quote. Snapshot the
// patient and indication so a changed roster or diagnosis cannot be charged.
typedef struct {int agent,id,zone,grade,left,local,physio,ceiling,forecast;} CarePlan;
static CarePlan care_plan;
static CarePlan care_start(int a,int z){
    return (CarePlan){.agent=a,.id=staff_id(a),.zone=z,
                      .grade=body_of(a)->trauma[z],.left=wounds[staff_id(a)]};
}
static int care_matches(int a,int z){
    CarePlan p=care_plan;
    return p.agent==a && p.id==staff_id(a) && p.zone==z &&
           p.grade==body_of(a)->trauma[z] && p.left==wounds[p.id] &&
           p.local>=0 && p.local<=p.grade && p.physio>=0 && p.physio<=p.left;
}
static int care_price(int local,int physio){return 600*local+900*physio;}
// Shared by the actual end of a mission and the clinic's no-new-injury
// scenario. New trauma and low health are handled only by recovery_step.
static int after_rest(int amount,int care){return SDL_max(0,amount-care);}
typedef struct {int grade,left,cost;} CareRemainder;
static CareRemainder care_after_win(CarePlan plan,int apply,int care){
    int grade=after_rest(plan.grade-(apply?plan.local:0),care);
    int left=after_rest(plan.left-(apply?plan.physio:0),care);
    return (CareRemainder){grade,left,care_price(grade,left)};
}
// Zero means the player has not imposed a limit on this draft.
static long care_budget(void){
    return care_plan.ceiling?SDL_min(ingame.Credits,care_plan.ceiling):ingame.Credits;
}
// Only offer amounts a combination of the available treatments can cost.
static int care_limit_step(int up){
    int current=care_plan.ceiling,best=0;
    if(!current && up)return 0;
    for(int l=0;l<=care_plan.grade;l++)for(int f=0;f<=care_plan.left;f++){
        int cost=care_price(l,f);
        if(cost>ingame.Credits)continue;
        if(up){
            if(cost>current && (!best || cost<best))best=cost;
        }else if(cost<care_budget() && cost>best)best=cost;
    }
    return best?best:current;
}
static int clinic_cost(int action){
    int a=arc_agent,z=clinic_zone;
    if(action==FIX_OP)return body_of(a)->wear[z]*12;
    if(action==LOCAL_OP)return care_price(!!body_of(a)->trauma[z],0);
    if(action==PHYSIO_OP)return care_price(0,!!wounds[staff_id(a)]);
    if(action==REHAB_OP)return care_price(body_of(a)->trauma[z],wounds[staff_id(a)]);
    if(action==PLAN_OP)return care_price(care_plan.local,care_plan.physio);
    if(action==FIT_OP)return choice?400+choice*300+branch*60:0;
    return 0;
}
static int stage_price(int n){return 2*n-1;}
static int research_price(void){return stage_price(choice);}
typedef struct {int first,total,missing;} ResearchPlan;
static ResearchPlan research_plan(int b,int goal){
    ResearchPlan plan={0};
    for(int n=1;n<=goal;n++){
        if(laboratory.plans&design_bit(b,n))continue;
        if(!plan.first)plan.first=n;
        plan.total+=stage_price(n);
    }
    plan.missing=SDL_max(0,plan.total-(int)laboratory.parts);
    return plan;
}
static int prototype_faction(int b,int n){
    return n==3 && b==CORE?0:n==3 && b==SHELL?1:-1;
}
static const char *lab_order(int action,int apply){
    int a=arc_agent,z=clinic_zone;
    if(!arc_active() || ingame.DisplayMode!=DpM_PURPLEMNU || screentype!=SCRT_CRYO)
        return "SOLO NEL CRIOLABORATORIO";
    if(!arc_roster(a) || local_player_no>=PLAYERS_LIMIT)return "POSTO VACANTE";
    Anatomy *p=body_of(a);
    if(action==PLAN_OP && (clinic_confirm!=PLAN_OP || !care_matches(a,z)))
        return "DIAGNOSI CAMBIATA - RIPETI IL PIANO";
    int cost=clinic_cost(action);
    if(action==RESEARCH_OP || action==FIT_OP){
        if(!clinic_lab || z!=socket_for[branch] || choice>branch_count(branch))return "SELEZIONE NON VALIDA";
        unsigned bit=choice?design_bit(branch,choice):0;
        if(action==RESEARCH_OP){
            if(!choice || (laboratory.plans&bit))return "NESSUN PROGETTO DA SVILUPPARE";
            if(!is_research_cymod_completed(cybmod_type(z,1)))return "RICERCA L'INNESTO BASE";
            if(choice>1 && !(laboratory.plans&design_bit(branch,choice-1)))return "SVILUPPA IL PROGETTO PRECEDENTE";
            int faction=prototype_faction(branch,choice);
            if(faction>=0 && background_type!=faction)
                return "PROTOTIPO DI ALTRA FAZIONE";
            if(laboratory.parts<(unsigned)research_price())return "COMPONENTI INSUFFICIENTI";
            if(apply){laboratory.parts-=research_price();laboratory.plans|=bit;}
            return NULL;
        }
        if(p->fitted[branch]==choice)return "CONFIGURAZIONE GIA PRESENTE";
        if(choice && !(laboratory.plans&bit))return "SVILUPPA PRIMA IL PROGETTO CON E";
        if(choice && implant_level(a,z)<SDL_min(2,choice))return "LIVELLO INNESTO INSUFFICIENTE";
        if(choice && p->wear[z]>=100)return "RIPARA PRIMA IL CIRCUITO";
    }else if(action==FIX_OP){
        if(!cost)return "CIRCUITO INTEGRO";
    }else if(action==LOCAL_OP){
        if(!cost)return "NESSUN TRAUMA NELLA ZONA";
    }else if(action==PHYSIO_OP){
        if(!cost)return "NESSUNA CONVALESCENZA IN CORSO";
    }else if(action==REHAB_OP || action==PLAN_OP){
        if(!cost)return "NESSUNA TERAPIA NECESSARIA";
        if(action==PLAN_OP && care_plan.ceiling && cost>care_plan.ceiling)return "OLTRE IL LIMITE DI SPESA";
    }else return "OPERAZIONE NON VALIDA";
    if(ingame.Credits<cost)return "CREDITI INSUFFICIENTI";
    if(!apply)return NULL;
    ingame.Credits-=cost;ingame.Expenditure+=cost;
    if(action==FIT_OP){
        p->fitted[branch]=choice;
        Augment *c=aug+staff_id(a);
        c->recovery[z]=SDL_max(c->recovery[z],32);
        if(choice)c->enabled|=1<<z;
    }else if(action==FIX_OP)p->wear[z]=0;
    else if(action==LOCAL_OP)p->trauma[z]--;
    else if(action==PHYSIO_OP){wounds[staff_id(a)]--;return NULL;}
    else if(action==PLAN_OP){
        p->trauma[z]-=care_plan.local;
        wounds[staff_id(a)]-=care_plan.physio;
        if(!care_plan.local)return NULL;
    }
    else {p->trauma[z]=0;wounds[staff_id(a)]=0;}
    surgery(a,z);
    return NULL;
}
static void lab_select(void){
    clinic_zone=socket_for[branch];
    choice=arc_roster(arc_agent)?body_of(arc_agent)->fitted[branch]:0;
    if(!choice)choice=1;
}
