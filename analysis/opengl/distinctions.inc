// SPDX-License-Identifier: GPL-2.0-or-later
// IDs are persistent. Append future groups, do not reorder the ledger.
static const char *titles[BADGES]={
"PIOMBO ROTANTE","LUCE COERENTE","CORRENTE ALTA","VOCE INTERIORE","FIAMMA PILOTA","OLTRE IL MIRINO","DAL CIELO","ONDA SONORA",
"DOPPIO TAGLIO","VIVO O VIVO","TERRA BRUCIATA","LUNGA PORTATA","STATO DI ASSEDIO","CORTO CIRCUITO","PRONTO SOCCORSO","VIA DI FUGA",
"PASSO D'ACCIAIO","PRESA SALDA","SECONDA GABBIA","NEURONI OTTICI","DERMA SINTETICO","OLTRE IL LIMITE","CORPO COMPLETO","POSTUMANO",
"BANCO OTTICO","PROTOTIPI","CATALOGO NERO","CHIRURGIA","BANCA GENETICA","SINTESI","DUE LABORATORI","EQUIPE",
"QUARTETTO","RISERVA","RICAMBIO","FUOCO INCROCIATO","VETERANI","MEDICI DI CAMPO","DISTRIBUZIONE","QUATTRO VOLONTA'",
"PRIMO CONTATTO","PASSAPAROLA","LA FOLLA","CAMBIO DI TURNO","INFILTRATO","TRIPLICE INTESA","DEFETTORE","NUOVE RECLUTE",
"BERSAGLIO","TRIANGOLO","DOMINIO","FUOCO SOSTENUTO","VARCO APERTO","DUE FRONTI","GIOCO DOPPIO","CONTROLLO LOCALE",
"VETRO SULLA VIA","CADUTA LIBERA","FUGA DAL FUOCO","SCUDO ATTIVO","INNESCHI","REAZIONE A CATENA","PASSAGGIO STRETTO","ONDA D'URTO",
"IN SERVIZIO","PIOGGIA ACIDA","SOTTO LA NEVE","PRIMA VITTORIA","ESPANSIONE","RETE GLOBALE","DIECI SETTORI","IMPERO",
"CASSA FORTE","CAPITALE","SEI ALLOGGI","ARMERIA","PIANO PERSONALE","TRE ALTERNATIVE","QUATTRO PROFILI","RIFORNIMENTO",
"NOME IN CODICE","BATTESIMO","SPECIALISTA","VETERANO","ELITE","LEGENDA","NEGOZIATORE","SQUADRA ESPERTA"};
static const char *reasons[BADGES]={
"Equipaggia una minigun","Equipaggia un laser","Equipaggia un laser elettrico","Equipaggia un persuasore","Equipaggia un lanciafiamme","Equipaggia un fucile di precisione","Disponi di un attacco aereo","Equipaggia il cannone sonico",
"Uzi e minigun sullo stesso agente","Persuasore e gas KO insieme","Lanciafiamme e mina al napalm","Fucile e attacco aereo insieme","Mina elettrica e mina esplosiva","Laser ed elettrolaser insieme","Entrambi i kit medici insieme","Persuasore e Uzi insieme",
"Installa gambe artificiali","Installa braccia artificiali","Rinforza il torace","Potenzia il cervello","Installa un innesto cutaneo","Porta un innesto al livello 3","Modifica tutte e cinque le zone","Tre zone al livello 3 o superiore",
"Conosci 5 tecnologie per armi","Conosci 10 tecnologie per armi","Conosci 15 tecnologie per armi","Conosci 3 tipi di innesto","Conosci 6 tipi di innesto","Conosci 10 tipi di innesto","Finanzia due linee di ricerca","Riunisci almeno 10 scienziati",
"Disponi di quattro agenti","Disponi di cinque agenti","Disponi di otto agenti","Arma tutti e quattro gli agenti","Quattro agenti con innesti","Due agenti con kit medici","Quattro agenti con due armi","Due agenti con persuasore",
"Persuadi un civile","Persuadi cinque civili","Persuadi dieci civili","Persuadi un addetto alla sicurezza","Persuadi un nemico","Persuadi tre nemici","Recluta un agente in missione","Recluta due agenti in missione",
"Elimina un nemico","Elimina tre nemici","Elimina sei nemici","Elimina dieci nemici","Neutralizza una guardia","Elimina guardie e nemici","Persuadi ed elimina nemici","Tre nemici persuasi o eliminati",
"Una scarica di vetri in strada","Un arredo pesante al suolo","Fai fuggire un civile dal pericolo","Assorbi detriti con lo scudo","Accendi la strada con un arredo","Provoca un incendio del serbatoio","Aggira un arredo caduto","Danneggia un edificio vicino",
"Entra in missione","Entra in missione con la pioggia","Entra in missione con la neve","Completa una missione","Completa tre missioni","Completa cinque missioni","Completa dieci missioni","Completa venti missioni",
"Disponi di 100000 crediti","Disponi di 500000 crediti","Occupa i sei slot di un agente","Otto armi diverse in squadra","Salva un profilo personale","Tre profili per lo stesso agente","Un profilo per ciascun agente","Acquista da un profilo",
"Assegna un nome in codice","Vinci con un agente superstite","Raggiungi il grado di specialista","Raggiungi il grado di veterano","Raggiungi il grado di elite","Raggiungi il grado di leggenda","Un agente persuade dieci persone in missioni vinte","Quattro specialisti o superiori in squadra"};
static void arc_scan(void){
    if(!arc_active())return;
    int live=ingame.DisplayMode==DpM_ENGINEPLY && execute_commands && (ingame.Flags&TngF_ProgressAction);
    if(!live && !(ingame.DisplayMode==DpM_PURPLEMNU && (screentype==SCRT_EQUIP ||
       screentype==SCRT_CRYO || screentype==SCRT_RESEARCH || screentype==SCRT_DEBRIEF ||
       screentype==SCRT_WORLDMAP || screentype==SCRT_MISSION)))return;
    arc_load();
    int count=0,armed=0,modded=0,med=0,pairs=0,voice=0;
    unsigned all=0;
    for(int a=0;a<4;a++)if(arc_roster(a)){
        count++;
        unsigned guns=arc_guns(a);all|=guns;
        int n=__builtin_popcount(guns);
        armed+=n>0;pairs+=n>=2;med+=!!(guns&(GUN(27)|GUN(28)));voice+=!!(guns&(GUN(7)|GUN(21)));
        award(74,n>=6);
        static const int combo[][2]={{1,2},{7,11},{8,14},{15,16},{12,13},{3,4},{27,28},{7,1}};
        for(int i=0;i<8;i++)award(8+i,(guns&GUN(combo[i][0])) && (guns&GUN(combo[i][1])));
        int zones=0,top=0;
        for(int i=0;i<5;i++){
            int lv=cybmod_level(arc_mods(a),i);
            zones+=lv>0;top+=lv>=3;award(16+i,lv);
        }
        modded+=zones>0;award(21,top);award(22,zones==5);award(23,top>=3);
    }
    static const int weapons[]={2,3,4,7,8,15,16,19};
    for(int i=0;i<8;i++)award(i,!!(all&GUN(weapons[i])));
    int nw=__builtin_popcount(research.WeaponsCompleted),nm=__builtin_popcount(research.ModsCompleted);
    award(24,nw>=5);award(25,nw>=10);award(26,nw>=15);
    award(27,nm>=3);award(28,nm>=6);award(29,nm>=10);
    award(30,research.WeaponFunding>0 && research.ModFunding>0 && research.CurrentWeapon>=0 && research.CurrentMod>=0);
    award(31,research.Scientists>=10);
    award(32,count==4);award(33,cryo_agents.NumAgents>=5);award(34,cryo_agents.NumAgents>=8);
    award(35,armed==4);award(36,modded==4);award(37,med>=2);award(38,pairs==4);award(39,voice>=2);
    if(live && open_brief>0 && open_brief<MISSION_STATUS_LIMIT){
        struct MissionStatus *m=mission_status+open_brief;
        int civ=m->SP.CivsPersuaded,enemy=m->SP.EnemiesPersuaded,dead=m->SP.EnemiesKilled,guards=m->SP.SecurityKilled;
        award(40,civ);award(41,civ>=5);award(42,civ>=10);award(43,m->SP.SecurityPersuaded);
        award(44,enemy);award(45,enemy>=3);award(46,m->AgentsGained);award(47,m->AgentsGained>=2);
        award(48,dead);award(49,dead>=3);award(50,dead>=6);award(51,dead>=10);
        award(52,guards);award(53,guards&&dead);award(54,enemy&&dead);award(55,enemy+dead>=3);
    }
    if(live && city_allowed()){
        award(56,fallout.glass);award(57,fallout.heavy);award(58,hazard.fled);award(59,fallout.shield);
        award(60,fallout.lit);award(61,hazard.exploded);award(62,fallout.blocked);award(63,shock.hits);
    }
    if(live && ingame.CurrentMission>0 && ingame.CurrentMission<MISSIONS_MAX_COUNT){
        int weather=mission_list[ingame.CurrentMission].Atmosphere>>4;
        award(64,1);award(65,weather==MWeathr_Rainy);award(66,weather==MWeathr_Snowy);
    }
    int won=0;
    for(int i=1;i<MISSIONS_MAX_COUNT;i++)won+=mission_list[i].Complete==MResol_COMPLETED;
    award(67,won);award(68,won>=3);award(69,won>=5);award(70,won>=10);award(71,won>=20);
    award(72,ingame.Credits>=100000);award(73,ingame.Credits>=500000);award(75,__builtin_popcount(all)>=8);
    career_badges();
    if(arc_dirty && (Sint32)(SDL_GetTicks()-arc_retry)>=0)arc_save();
}
