// SPDX-License-Identifier: GPL-2.0-or-later
static const char *gun_titles[]={"UZI","MINIGUN","PRECISIONE","LASER","ELETTROLASER","FASCIO"};
static const char *fittings[]={"STANDARD","DISSIPATORE","SERBATOIO","AMPLIFICATORE"};
static const char *loads[]={"STANDARD","PERFORANTE","FRANGIBILE","STANDARD","CONCENTRATA","DIFFUSA"};
static const char *reasons_gun[]={"PRONTA","RICARICA","RAFFREDDAMENTO","INCEPPAMENTO"};
static const char *benefits[]={"NESSUNA VARIAZIONE","RAFFREDDAMENTO +110%","CAPIENZA +50%   RICARICA +7 T","POTENZA +10%   USURA +3 PER COLPO"};
static void gun_art(int j,Tuning g,int tick){
    int h=g.load==1?128:g.load==2?224:(int[]){144,240,112,192,160,128}[j];
    int cycle=tick%40,slide=cycle<7?7-cycle:0;
    int mag=cycle<17?0:SDL_min(18,SDL_min((cycle-17)*2,(40-cycle)*2));
    int x=280-slide,y=111;
#define G(U,V,W,H,C) ink(x+(U),y+(V),W,H,C)
    // An indexed blueprint, with recoil, feeding and hot barrel detail.
    ink(184,75,438,107,17);
    for(int u=190;u<621;u+=10)ink(u,76,1,105,18);
    for(int v=81;v<181;v+=10)ink(185,v,436,1,18);
    int tip=(int[]){173,252,282,210,226,257}[j];
    if(j!=0){
        G(-69,1,70,8,36);G(-66,2,70,2,44);G(-69,2,9,29,39);G(-69,1,2,30,45);
        for(int i=0;i<42;i++){G(-60+i,25-i/2,1,5,36);G(-60+i,25-i/2,1,1,43);}
        for(int i=0;i<6;i++)G(-68,5+i*4,7,1,34);
    }else{G(-24,1,28,12,39);G(-23,2,22,2,45);}
    for(int i=0;i<26;i++){
        G(14-i/3,14+i,19,1,35);G(14-i/3,14+i,2,1,43);
        if(i%4==0)G(17-i/3,14+i,12,1,39);
    }
    G(28,27,24,2,41);G(51,19,2,9,41);G(40,18,3,7,44);
    int width=g.fitting==2?37:23;
    G(66,15+mag,width,25,34);G(67,16+mag,width-2,2,h+12);
    for(int i=0;i<width-6;i+=5){G(69+i,19+mag,3,16,38);G(69+i,19+mag,1,16,42);}
    G(65,36+mag,width+2,4,36);G(66,37+mag,width,1,45);
    G(100,1,tip-100,10,37);G(100,2,tip-100,2,46);G(100,8,tip-100,2,34);
    if(j==1){
        for(int i=0;i<5;i++){
            int v=(i*5+tick/2)%25-6;
            G(121,v,126,4,35);G(121,v,125,1,i%2?42:46);
        }
        for(int i=0;i<3;i++){G(139+i*47,-9,10,30,38);G(140+i*47,-8,2,29,44);}
    }else if(j>=3){
        for(int i=0;i<j+2;i++){
            int n=120+i*15,v=(i+tick/3)%6;
            G(n,-6,12,24,35);G(n+1,-5,9,22,h+4);G(n+2,-4,2,19,h+8);
            G(n+1,v*3-3,9,3,h+14);G(n+3,v*3-3,5,1,15);
        }
    }else{
        G(108,-3,32,18,36);
        for(int i=0;i<6;i++)G(111+5*i,-1,2,12,44);
    }
    G(tip-16,-2,18,16,36);G(tip-14,-1,14,2,44);
    for(int i=0;i<3;i++)G(tip-13+4*i,3,2,7,17);
    if(j==2 || j==4){
        G(24,-14,57,9,37);G(23,-22,61,11,40);G(20,-24,14,15,35);G(70,-24,19,15,36);
        G(22,-23,63,2,44);G(86,-23,3,13,h+13);G(48,-26,9,6,43);
    }
    G(-2,-6,113,26,34);G(0,-5,109,19,39);G(0,-5,109,2,45);
    G(2,15,106,2,42);G(4,-2,58,12,17);G(6,-1,40-slide,9,36);G(7,0,38-slide,2,44);
    G(43-slide,0,5,7,46);G(61,-2,43,12,35);
    for(int i=0;i<8;i++){G(65+i*5,-1,3,9,41);G(65+i*5,0,1,7,i<=tick%9?h+12:37);}
    for(int i=0;i<7;i++){G(3+i*16,11,3,3,17);G(4+i*16,11,1,1,46);}
#include "workshop_detail.inc"
    if(g.fitting==1)for(int i=0;i<13;i++){G(104+i*4,-9,3,30,36);G(104+i*4,-9,1,30,141);}
    if(g.fitting==3){G(15,-13,82,8,34);for(int i=0;i<9;i++)G(18+i*9,-12,7,5,192+5+(i+tick)%10);}
    if(slide)for(int i=0;i<slide*5;i++){
        int r=(slide*5-i)/5;G(tip+2+i,6-r,1,1+2*r,h+12);G(tip+2+i,6,1,1,15);
    }
    edge(184,75,438,107,39);
#undef G
}
// Keep the same thermal assumption as the selected weapon's detailed forecast.
static int burst_caption(BurstEstimate b,char *text,size_t size){
    if(!b.shots){
        SDL_snprintf(text,size,"%d T",b.steps);
        return 222;
    }
    SDL_snprintf(text,size,"%d %s",b.shots,b.shots==1?"COLPO":"COLPI");
    return b.shots==1?254:142;
}
// Rendering and hit testing use the same eligibility checks and rectangles.
static const struct {int x,w;SDL_Keycode key;const char *name;} service_buttons[]={
    {18,198,SDLK_f,"F  RICARICA ANTICIPATA"},
    {220,148,SDLK_v,"V  RAFFREDDA"},
    {372,250,SDLK_c,"C  RAFFREDDA E RICARICA"}
};
static int service_time(int a,int j,int i){
    int ticks=0;
    if(i!=0){
        if(service_error(a,j,1))return 0;
        ticks+=VENT_EARLY_TIME;
    }
    if(i!=1){
        if(service_error(a,j,0))return 0;
        ticks+=feed_time(j,*tuning(a,j));
    }
    return ticks;
}
static const SDL_Rect budget_button={463,79,153,18};
static void bench_click(int button,int x,int y){
    SDL_Point mouse={x,y};
    if(button==SDL_BUTTON_LEFT && arc_shop() && SDL_PointInRect(&mouse,&budget_button)){
        bench_key(SDLK_b);return;
    }
    if(button==SDL_BUTTON_LEFT && x>=412 && x<616 && y>=158 && y<177){
        bench_key(SDLK_q);return;
    }
    if(button==SDL_BUTTON_LEFT && y>=294 && y<317 && arc_person(arc_agent)){
        for(int i=0;i<3;i++){
            int dx=x-service_buttons[i].x;
            if(dx>=0 && dx<service_buttons[i].w && service_time(arc_agent,bench_cursor,i)){
                bench_key(service_buttons[i].key);
                return;
            }
        }
        return;
    }
    if(button==SDL_BUTTON_LEFT && x>=460 && x<622 && y>=49 && y<70){
        bench_key(SDLK_u);return;
    }
    if(x<18 || x>=172 || y<75 || y>=75+36*BENCH_COUNT || (y-75)%36>=33)return;
    int row=(y-75)/36;
    if(button==SDL_BUTTON_LEFT){
        bench_cursor=row;bench_confirm=0;arc_msg="";
    }else if(button==SDL_BUTTON_RIGHT && arc_shop()){
        bench_key(SDLK_1+row);
    }
}
static void draw_workshop(void){
    int a=arc_agent,j=bench_cursor;
    int budget=bench_confirm&REPAIR_BUDGET;
    Tuning g=*tuning(a,j);GunCycle *s=cycle_gun[a]+j;
    struct Thing *field=arc_person(a);
    draw_agent_picker();
    label(230,52,1,142,"AGENTE %02d   /   %.18s",a+1,arc_roster(a)?callsign(a):"POSTO VACANTE");
    if(field){
        int hand=bench_in_hand(a);
        ink(460,49,162,21,hand==j?166:20);
        edge(460,49,162,21,hand<0?32:hand==j?174:43);
        label(467,56,1,hand<0?45:hand==j?15:142,"U  IN MANO  %s",hand<0?"---":gun_titles[hand]);
    }else label(467,58,1,254,"CREDITI %ld",ingame.Credits);
    BurstEstimate burst={0};
    for(int i=0;i<BENCH_COUNT;i++){
        int y=75+i*36,owned=arm_amount(a,bench_types[i]);
        ink(18,y,154,33,i==j?166:20);ink(18,y,3,33,owned?139:38);
        if(arc_shop())label(28,y+7,1,i==j?15:45,"%d  %s",i+1,gun_titles[i]);
        else label(28,y+7,1,i==j?15:45,"%s",gun_titles[i]);
        if(field && field->U.UPerson.CurrentWeapon==bench_types[i])label(143,y+7,1,254,"USO");
        if(owned){
            int wear=tuning(a,i)->wear;
            label(28,y+20,1,wear>jam_threshold(a,i)?222:142,"USURA %d.%d%%",wear/10,wear%10);
            if(field){
                BurstEstimate row=burst_estimate(a,i);
                if(i==j)burst=row;
                char caption[16];
                int colour=burst_caption(row,caption,sizeof caption);
                label(112,y+20,1,colour,"%9s",caption);
            }else if(arc_shop() && wear){
                int marked=bench_confirm&(1<<i);
                int price=repair_cost(*tuning(a,i));
                if(budget || (marked && (bench_confirm&REPAIR_TO_LIMIT)))
                    price=repair_quote(a,(1<<i)|REPAIR_TO_LIMIT).cost;
                if(price)label(100,y+20,1,marked?254:45,"%4d CR %s",price,marked?(budget?"LIM":"REV"):"");
            }
        }else label(28,y+20,1,43,"NON EQUIPAGGIATA");
    }
    gun_art(j,g,arc_tick);
    label(193,83,1,43,"SIM  /  %s",gun_titles[j]);
    if(arc_shop()){
        SDL_Rect r=budget_button;
        ink(r.x,r.y,r.w,r.h,budget?166:20);edge(r.x,r.y,r.w,r.h,budget?174:43);
        label(r.x+8,r.y+5,1,budget?15:142,"B  RIDUCI ENTRO BUDGET");
    }
    if(field && can_queue_reload(a,j)){
        ink(412,158,204,19,s->feed_after_vent?166:20);
        edge(412,158,204,19,s->feed_after_vent?174:43);
        label(418,164,1,15,"Q  %s RICARICA  %s%d T",s->feed_after_vent?"ANNULLA":"ACCODA",
            s->feed_after_vent?"-":"+",feed_time(j,g));
    }
    ink(184,188,438,104,33);
    label(194,197,1,15,"A   %-14s",fittings[g.fitting]);
    label(323,197,1,142,"%s",benefits[g.fitting]);
    label(194,213,1,15,"M   %-14s",loads[g.load+3*(j>=3)]);
    label(323,213,1,142,"PERSONE %+d%%    VEICOLI E STRUTTURE %+d%%",bench_bonus(g,0),bench_bonus(g,1));
    label(194,231,1,46,"%s %d/%d    CALORE +%d.%d%% A COLPO",j<3?"COLPI":"CELLE",mag_size(j,g)-s->used,mag_size(j,g),heat_gain(j,g)/10,heat_gain(j,g)%10);
    for(int i=0;i<2;i++){
        int y=250+i*17,v=i?g.wear:s->heat;
        label(194,y,1,44,"%s",i?"USURA":"CALORE");ink(244,y,143,6,19);
        ink(244,y,143*v/1000,6,v>700?220:i?251:139);
        label(396,y,1,15,"%d.%d%%",v/10,v%10);
    }
    int charge=field && field->U.UPerson.CurrentWeapon==bench_types[j]?shot_charge(field):-1;
    if(charge>=0 && !s->delay){
        label(452,250,1,254,"CARICA %d / 15",charge);
        for(int i=0;i<15;i++)ink(452+10*i,261,8,4,i<charge?254:38);
        label(452,272,1,142,"ENERGIA %d / %d",field->U.UPerson.Energy,field->U.UPerson.MaxEnergy);
    }else{
        label(452,250,1,s->delay?222:142,"%s",reasons_gun[s->reason]);
        if(s->delay)label(452,267,1,254,"%d T",s->delay);
        else if(field)label(452,267,1,45,"RICARICA %d T",feed_time(j,g));
        else if(budget)label(452,267,1,45,"SOGLIA %d%%",jam_threshold(a,j)/10);
        else label(452,267,1,45,"REVISIONE %d CR",repair_cost(g));
    }
    if(field){
        const char *err=service_error(a,j,0);
        if(s->feed_after_vent)
            label(302,306,1,142,"POI RICARICA AUTOMATICA   %d T",feed_time(j,g));
        if(err)label(18,306,1,254,"%s",err);
        for(int i=0;i<3;i++){
            int ticks=service_time(a,j,i);
            if(!ticks)continue;
            int x=service_buttons[i].x,w=service_buttons[i].w;
            ServiceForecast result=preview_service(a,j,service_buttons[i].key);
            ink(x,294,w,23,20);edge(x,294,w,23,43);
            label(x+6,297,1,i?142:254,"%s  %d T",service_buttons[i].name,ticks);
            label(x+6,307,1,result.burst.shots==1?222:15,"RAFFICA %d   %d.%d%% CAL.",
                result.burst.shots,result.heat/10,result.heat%10);
        }
        if(service_restriction(field))
            label(18,339,1,143,"< > AGENTE   SU GIU ARMA   U IN MANO   TAB PAGINA   ESC");
        else label(18,339,1,143,"< > AGENTE   SU GIU ARMA   F RICARICA   V RAFFREDDA DAL 60%%   TAB PAGINA   ESC");
        if(arm_amount(a,bench_types[j])){
            if(burst.shots)
                label(18,351,1,burst.shots==1?222:45,"SENZA DISSIPAZIONE   COLPI %d   POI %s   BLOCCO TOTALE %d T",
                    burst.shots,reasons_gun[burst.reason],burst.steps);
            else {
                ServiceForecast next=after_service(a,j);
                label(18,351,1,254,"TRA %d T   %s %d   CALORE %d.%d%%   RAFFICA STIMATA %d   POI %s",
                    burst.steps,j<3?"COLPI":"CELLE",next.remaining,next.heat/10,next.heat%10,
                    next.burst.shots,reasons_gun[next.burst.reason]);
            }
        }else label(18,351,1,45,"T = PASSI DI SIMULAZIONE   /   ACCESSORI E REVISIONI IN EQUIPAGGIAMENTO");
        return;
    }
    if(bench_confirm){
        RepairQuote q=repair_quote(a,bench_confirm);
        if(budget){
            int count=repair_quote(a,REPAIR_ROWS|REPAIR_TO_LIMIT).count;
            long long balance=(long long)ingame.Credits-q.cost;
            label(18,301,1,balance<0?222:254,"ALLE SOGLIE   ARMI %d/%d   TOTALE %d CR   %s %lld CR",
                q.count,count,q.cost,balance<0?"MANCANO":"RESIDUO",balance<0?-balance:balance);
            label(18,313,1,15,"%s   B RICALCOLA   FRECCE ANNULLANO",
                !q.count?"SCEGLI LE ARMI CON 1-6 O TASTO DESTRO":balance<0?"TOGLI ARMI PER RIENTRARE NEL BUDGET":"INVIO CONFERMA LE RIGHE LIM");
        }else if(bench_confirm&REPAIR_TO_LIMIT)
            label(18,306,1,254,"PARZIALE   USURA %d.%d%% > %d%%    %d CR    INVIO CONFERMA    FRECCE ANNULLANO",
                g.wear/10,g.wear%10,jam_threshold(a,j)/10,q.cost);
        else {
            long long balance=(long long)ingame.Credits-q.cost;
            label(18,306,1,balance<0?222:254,"REVISIONE  ARMI %d   TOTALE %d CR   %s %lld CR   INVIO CONFERMA   FRECCE ANNULLANO",
                q.count,q.cost,balance<0?"MANCANO":"RESIDUO",balance<0?-balance:balance);
        }
    }else label(18,306,1,254,"%s",*arc_msg?arc_msg:arc_shop()?"MODIFICHE INCLUSE   /   SALVA LA CAMPAGNA":"MODIFICHE E REVISIONE DALLA SCHERMATA EQUIPAGGIAMENTO");
    label(18,339,1,143,"< > AGENTE   SU GIU ARMA   A ACCESSORIO   M CARICA   R REVISIONE   T TUTTE   TAB PAGINA   ESC");
    if(budget)label(18,351,1,45,"1-6 O TASTO DESTRO  AGGIUNGI / TOGLI   LIM  RIDUCI ALLA SOGLIA DI INCEPPAMENTO");
    else label(18,351,1,45,"G  ARMI OLTRE SOGLIA    S  RIDUCI AL %d%%    1-6 O TASTO DESTRO  AGGIUNGI / TOGLI REVISIONE",jam_threshold(a,j)/10);
}
// Display only real interruptions on the active weapon. No HUD when ready.
static int bench_rows(int toast){
    if(ingame.DisplayMode!=DpM_ENGINEPLY || !execute_commands)return 0;
    int rows=0;
    for(int a=0;a<4;a++){
        struct Thing *t=arc_person(a);
        if(!t)continue;
        int j=bench_index(t->U.UPerson.CurrentWeapon);
        if(j<0)continue;
        GunCycle *s=cycle_gun[a]+j;
        if(!s->delay)continue;
        if(!rows && !toast){arc_prepare();memset(arc_buf,0,sizeof arc_buf);}
        int y=(toast?82:32)+rows++*18,c=s->reason==FEED_GUN?141:s->reason==VENT_GUN?253:221;
        // The bar follows the current phase. The number includes any queued feed.
        int remaining=burst_estimate(a,j).steps;
        ink(399,y,234,16,17);ink(399,y,2,16,c);
        label(405,y+3,1,15,"%02d %s",a+1,gun_titles[j]);
        int queued=s->reason==VENT_GUN && needs_followup(s,mag_size(j,*tuning(a,j)));
        label(501,y+3,1,c,"%s",queued?"RAFFR. + RIC.":reasons_gun[s->reason]);
        label(592,y+3,1,15,"%3d T",remaining);
        ink(402,y+13,229*(s->period-s->delay)/s->period,1,c);
    }
    return rows;
}
