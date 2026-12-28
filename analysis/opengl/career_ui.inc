// SPDX-License-Identifier: GPL-2.0-or-later
static const char *role_info[]={
    "NESSUN MODIFICATORE",
    "UZI E MINIGUN +8 + GRADO / DANNI SUBITI +4",
    "COSTO PERSUASIONE -15 / SUBITI -6 / OFFESA -4",
    "DANNI SUBITI -10 / OFFESA -6",
    "FUCILE +12 + GRADO / SUBITI DA AUTOMATICHE +5",
    "RAP +15 / ALTRE -3 / SUBITI DA RAP -12"};
static const char *parts[]={"STANDARD","ALIMENTATORE","OTTICA","CONDENSATORE"};
static const char *part_info[]={"NESSUNA VARIAZIONE","UZI E MINIGUN +8 / ALTRE -4","FUCILE +10 / ALTRE -4","LASER E FASCIO +9 / ALTRE -4"};
static int staff_free(void){return ingame.DisplayMode==DpM_PURPLEMNU;}
static void portrait_large(int a){
    int f=visage(a),h=trim(a),phase=(arc_tick+staff_id(a)*11)%80;
    int breath=phase<28?1:phase<52?0:phase<72?1:2;
    int skin=(int[]){77,74,78,72,76,73,78,75}[f],hair=(int[]){34,66,85,51,37,69,55,82}[f];
    int brain=cybmod_level(arc_mods(a),MODGRP_BRAIN),chest=cybmod_level(arc_mods(a),MODGRP_CHEST);
    int derm=cybmod_level(arc_mods(a),MODGRP_EPIDERM);
#define B(X,Y,W,H,C) ink(26+3*(X),73+3*(Y),3*(W),3*(H),C)
    B(0,0,60,74,17);
    for(int y=0;y<74;y++){
        int d=y<33?y:66-y;
        if(d>0)B(26-d*3/4,y,8+d*3/2,1,h+1+d/10);
        if(y%4==0)B(0,y,60,1,18);
    }
    for(int i=0;i<11;i++){B(1,7+i*5,i%2?2:4,1,h+6);B(55,7+i*5,3,1,h+5);}
    int t=breath+4,wide=(f%3)-1;
    // Neck, ears, cheek planes and jaw.
    B(21,t+29,17,20,skin-6);B(33,t+33,5,11,skin-3);
    B(13,t+17,30,9,skin-5);B(14,t+19,2,5,skin-2);
    for(int y=3;y<=36;y++){
        int cut=y<9?(9-y)/2:y>26?(y-26)*8/10:0;
        int x=16+cut-wide,r=43-cut+wide;
        B(x,t+y,r-x,1,skin-4);
        B(x+5-cut/2,t+y,r-x-6+cut/2,1,skin-1);
        if(y<29)B(r-3,t+y,2,1,skin);
        if(y>30)B(x,t+y,2,1,skin-6);
    }
    B(24,t+22,6,2,skin);B(36,t+22,4,1,skin+1);
    B(31,t+18,2,9,skin-3);B(33,t+21,1,5,skin+1);
    B(30,t+26,6,1,skin-4);B(27,t+30,10,1,skin-6);
    B(29,t+31,6,1,skin);B(30,t+34,5,1,skin-2);
    // Reflected strip lighting on the jaw and bridge.
    for(int i=0;i<6;i++){
        B(41+wide-i,t+27+i,1,1,h+6);
        if(i%2==0)B(23+i,t+24+i,1,1,skin-2);
        B(30+i,t+12,1,1,skin);
    }
    B(28,t+27,2,1,skin-3);B(35,t+27,1,1,skin-3);
    B(26,t+29,1,1,skin-3);B(37,t+30,1,1,skin-3);
    // Eight cuts with individual fringe, temples and side lighting.
    for(int i=0;i<28;i++){
        int x=15+i,top=abs(i-13)/4+((i*5+f)%3)/2;
        int len=(int[]){10-i/6,6,6+i/5,4,8+abs(i-16)/2,8,7+(i*3%5),10-i/4}[f];
        if(f==3)top+=2;
        len=SDL_max(top+1,len);
        B(x,t+top,1,len-top,hair);B(x,t+top,1,1,hair+3);
        if(i%4==0 && len-top>2)B(x,t+top+1,1,2,hair+1);
    }
    B(15,t+6,4,11,hair);B(16,t+8,1,7,hair+2);
    if(f==2 || f==5){B(12,t+8,4,24,hair);B(13,t+10,1,20,hair+2);}
    if(f==1 || f==4)for(int j=0;j<7;j++)B(21+j,t+23+j,1,2,skin-5);
    // Split lenses with a moving reflection, a status LED and implant bus.
    B(15,t+15,29,3,16);B(19,t+16,12,6,16);B(34,t+16,10,6,16);
    for(int i=0;i<2;i++){
        int x=20+15*i;
        B(x,t+16,10-2*i,1,h+10);B(x,t+17,10-2*i,3,h+4);
        B(x,t+20,9-2*i,1,h+7);
        int shine=(arc_tick/2+12*i)%40;
        if(shine<7-2*i)for(int j=0;j<3;j++)B(x+shine+2-j,t+17+j,1,1,h+14);
    }
    if(brain){B(14,t+16,5,9,38);B(15,t+17,3,6,19);}
    for(int i=0;i<brain;i++)B(15,t+17+2*i,2,1,phase/5%3==i?15:h+10);
    for(int i=0;i<derm;i++)B(20+i*2,t+25+i,2,1,42);
    Anatomy *bio=body_of(a);
    if(bio->fitted[EYES]){
        int lens=(int[]){0,224,112,144}[bio->fitted[EYES]];
        B(33,t+15,12,8,35);B(34,t+16,10,6,lens+5);
        B(36,t+17,6,4,lens+11);B(38,t+18,2,2,15);
        B(44,t+18,2,7,43);
    }
    if(bio->scars&24)for(int j=0;j<7;j++)B(19+j/2,t+22+j,1,1,j%2?skin-4:skin+1);
    if(bio->fitted[SPINE])for(int j=0;j<4;j++)B(24,t+36+j*2,11,1,j==phase/5%4?142:40);
    // Raised raincoat collar and lapels move with breathing.
    int y0=44+breath;
    for(int y=0;y<74-y0;y++){
        int x=SDL_max(0,14-y*2);
        B(x,y0+y,60-2*x,1,19);B(x,y0+y,2,1,h+8);
        B(58-x,y0+y,2,1,39);
        B(24+y/4,y0+y,12-y/3,1,34);
    }
    for(int i=0;i<22;i++){
        B(8+i,y0-9+i,8,1,38);B(9+i,y0-9+i,5,1,22);
        B(10+i,y0-9+i,1,1,h+10);
        B(43-i/2,y0-8+i,7,1,35);B(48-i/2,y0-8+i,1,1,44);
    }
    // Reinforced seams, shoulder tabs, vents and reflected neon on wet folds.
    for(int j=0;j<16;j++){
        B(5+j/4,y0+9+j,1,1,23);
        B(8+j/3,y0+9+j,1,1,21);
        B(50-j/4,y0+8+j,2,1,21);
        B(53+j/4,y0+9+j,1,1,25);
        if(j%2==0)B(25+j/4,y0+10+j,1,1,38);
    }
    for(int i=0;i<11;i++){
        B(5+i,y0+6-i/3,1,2,35);B(5+i,y0+6-i/3,1,1,43);
        B(46+i,y0+3+i/3,1,1,40);
    }
    B(13,y0+4,2,1,46);B(47,y0+4,2,1,44);
    B(10,y0+12,17,8,17);B(11,y0+13,15,6,34);
    B(40,y0+14,10,1,36);B(40,y0+16,8,1,35);
    B(32,y0+10,1,17,41);B(40,y0+11,10,2,h+9);
    for(int j=0;j<chest;j++)B(27+j*3,y0+4,2,3,h+13);
    for(int j=0;j<grade(member(a));j++)B(11+j*3,y0+14,2,4,253);
    for(int i=0;i<3;i++)B(33,y0+14+i*5,2,1,45);
    for(int b=0;b<BRANCHES;b++)if(bio->fitted[b])B(12+b*4,68,3,2,body_of(a)->wear[socket_for[b]]>=75?222:142);
    edge(24,71,184,226,h+8);
#undef B
}
static const char *perks[]={"","AUTOMATICHE  RAFFREDDAMENTO +0.4% A PASSO",
    "FERITE  PENALITA AL PASSO DIMEZZATA","CURE DI SQUADRA  RECUPERO DOPPIO",
    "PRECISIONE  RISCHIO INCEPPAMENTO OLTRE 70%","CARICHE SPECIALI  NESSUNA USURA EXTRA"};
// Keep both fills on the current rank's scale, even across a promotion.
static int career_bar(int rank,Uint32 xp){
    if(rank==5 || xp>=levels[rank+1])return 392;
    return 392*(xp-levels[rank])/(levels[rank+1]-levels[rank]);
}
static int staff_damage;
// One representative per group with identical role and module modifiers.
static const struct {const char *name;int type;} damage_columns[]={
    {"AUTOM.",DMG_UZI},{"FUCILE",DMG_LONGRANGE},{"LASER",DMG_LASER},
    {"RAP",DMG_RAP},{"ALTRO",DMG_ELSTRAND}
};
static void draw_career_damage(int a){
    ink(230,134,392,45,33);
    label(237,139,1,44,"RUOLO+MODULO");
    label(237,152,1,15,"INFLITTI");
    label(237,165,1,15,"SUBITI");
    for(unsigned i=0;i<SDL_arraysize(damage_columns);i++){
        int x=322+61*i;
        ink(x-6,137,1,38,38);
        label(x,139,1,44,"%s",damage_columns[i].name);
        for(int incoming=0;incoming<2;incoming++){
            int pct=career_power(a,damage_columns[i].type,incoming);
            int gain=incoming?-pct:pct;
            int y=152+13*incoming;
            if(pct)label(x,y,1,gain>0?142:222,"%+d%%",pct);
            else label(x,y,1,43,"0%%");
        }
    }
}
static void draw_career(void){
    int a=arc_agent,h=trim(a);
    Career *p=member(a);
    int r=grade(p);
    label(19,52,1,142,"< >   AGENTE %02d    /    04",a+1);
    label(18,338,1,143,"TAB  INNESTI   < >  AGENTE   N  NOME   V  VOLTO   T  COLORE   D  %-11s   ESC  CHIUDI",
        staff_damage?"STATISTICHE":"DANNI");
    if(!arc_roster(a)){label(223,160,2,28,"POSTO VACANTE");return;}
    portrait_large(a);
    label(230,52,1,h+14,"IDENTITA'  /  %03d",staff_id(a)+1);
    if(wounds[staff_id(a)])label(368,52,1,222,"RECUPERO %d VITT.  /  PASSO -%d%%",wounds[staff_id(a)],stride_penalty(a));
    else label(478,52,1,142,"IN SERVIZIO");
    label(230,71,2,15,"%.19s",staff_edit?staff_text:callsign(a));
    if(staff_edit && arc_tick%16<8)ink(230+strlen(staff_text)*12,84,10,2,h+14);
    label(478,76,1,254,"GRADO %d   %s",r,grades[r]);
    ink(230,98,392,6,36);
    int len=career_bar(r,p->xp);
    ink(230,98,len,6,h+9);
    if(len)ink(230+(arc_tick*3)%len,98,1,6,15);
    label(230,113,1,46,"%u XP",p->xp);
    if(r<5)label(345,113,1,142,"PROSSIMO  %s  /  %u XP",grades[r+1],levels[r+1]);
    struct Thing *field=arc_person(a);
    int deployed=field && field->Health>0 && a<playable_agents;
    if(deployed){
        Uint32 total=victory_xp(a);
        int next=grade_for_xp(total),end=career_bar(r,total);
        for(int x=len;x<end;x+=4)ink(230+x,98,SDL_min(2,end-x),6,254);
        if(next>r)label(230,124,1,254,"SE VINCI ORA  %u XP   /   PROMOZIONE A %s",total,grades[next]);
        else if(r<5)label(230,124,1,254,"SE VINCI ORA  %u XP   /   MANCANO %u XP PER %s",total,levels[r+1]-total,grades[r+1]);
        else label(230,124,1,254,"SE VINCI ORA  %u XP   /   GRADO MASSIMO",total);
    }
    if(staff_damage)draw_career_damage(a);
    else for(int i=0;i<3;i++){
        int x=230+i*132;
        ink(x,134,127,45,33);
        label(x+7,141,1,44,"%s",i==0?"VITTORIE":i==1?"NEMICI ELIMINATI":"PERSUASIONI");
        label(x+7,156,2,15,"%u",i==0?p->wins:i==1?p->kills:p->voices);
    }
    ink(230,188,392,87,19);ink(230,188,3,87,h+9);
    label(241,197,1,15,"RUOLO    %-16s %s",roles[p->role],r?"ATTIVO":"DAL GRADO 1");
    label(241,213,1,142,"%s%s",role_info[p->role],p->role?" %":"");
    label(241,237,1,15,"MODULO   %-16s %s",parts[p->module],r>=2?"ATTIVO":"DAL GRADO 2");
    label(241,253,1,142,"%s%s",part_info[p->module],p->module?" %":"");
    if(p->role)label(241,266,1,r>=3?254:43,"%s  %s",r>=3?"VETERANO":"DAL GRADO 3",perks[p->role]);
    if(staff_free())label(230,287,1,29,"SALVA LA CAMPAGNA PER CONSERVARE LE MODIFICHE");
    else if(deployed)label(230,287,1,254,"SE SOPRAVVIVI E VINCI  +%u XP   /   %u NEMICI   %u PERSUASI",victory_xp(a)-p->xp,duty[a].kills,duty[a].voices);
    if(staff_edit)label(24,307,1,254,"A-Z  0-9  SPAZIO  TRATTINO     INVIO  CONFERMA    ESC  ANNULLA    VUOTO  NOME ORIGINALE");
    else if(!staff_free() && !*arc_msg)
        label(230,306,1,142,"COMPONENTI SE VINCI  +%u / 4   RECLUTE DI FAZIONE %u",duty_parts(a),duty[a].recruits);
    else label(24,307,1,46,"%.80s",arc_msg);
    if(deployed && field->U.UPerson.MaxHealth>0){
        const PlayerInfo *pl=players+local_player_no;
        int care=squad_care(pl),after=projected_wounds(pl,a,care);
        label(18,350,1,after?222:142,"SALUTE %d/%d   SE VINCI ORA   RECUPERO %d > %d VITT.   %s",
            field->Health,field->U.UPerson.MaxHealth,wounds[staff_id(a)],after,
            care==2?"SUPPORTO VETERANO":"CURE STANDARD");
    }else label(18,350,1,45,staff_free()?"R  SPECIALIZZAZIONE    M  MODULO     VALORI IN PERCENTUALE":"SPECIALIZZAZIONE E MODULO MODIFICABILI ALLA BASE");
}
static void career_key(SDL_Keycode k){
    Career *p=member(arc_agent);
    if(staff_edit){
        int n=strlen(staff_text);
        if(k==SDLK_ESCAPE)staff_edit=0;
        else if(k==SDLK_RETURN || k==SDLK_KP_ENTER){
            while(n && staff_text[n-1]==' ')staff_text[--n]=0;
            strcpy(p->alias,staff_text);staff_edit=0;career_badges();if(arc_dirty)arc_save();
        }else if(k==SDLK_BACKSPACE){if(n)staff_text[n-1]=0;}
        else if(n<12 && ((k>='a' && k<='z') || (k>='0' && k<='9') || k=='-' || (k==' ' && n))){
            staff_text[n]=SDL_toupper(k);staff_text[n+1]=0;
        }
        return;
    }
    if(k==SDLK_LEFT || k==SDLK_RIGHT){arc_agent=(arc_agent+(k==SDLK_RIGHT?1:3))%4;arc_select();return;}
    if(!arc_roster(arc_agent))return;
    if(k==SDLK_d)staff_damage=!staff_damage;
    if(k==SDLK_n){staff_edit=1;strcpy(staff_text,p->alias);}
    if(k==SDLK_v)p->face=(p->face+1)%8;
    if(k==SDLK_t)p->tint=(p->tint+1)%6;
    if(staff_free() && k==SDLK_r)p->role=(p->role+1)%6;
    if(staff_free() && k==SDLK_m)p->module=(p->module+1)%4;
}
