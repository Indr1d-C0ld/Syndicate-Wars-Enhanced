// SPDX-License-Identifier: GPL-2.0-or-later
#include "player.h"
#include <errno.h>
#include "misstat.h"
#include "febrief.h"
#include "research.h"
#include "feequip.h"
#include <unistd.h>
#include <time.h>
extern TbBool weapon_available_for_purchase(WeaponType);
enum { BADGES=88, KIT_LIMIT=30 };
typedef struct {Uint8 role,amount[KIT_LIMIT+1];} Kit;
typedef struct {char tag[8];Uint32 date[BADGES];Kit kits[4][3];} Archive;
static Archive archive;
static int arc_loaded,arc_fault,arc_dirty,arc_queue[BADGES],arc_read,arc_write;
static Uint32 arc_start,arc_retry;
static char arc_file[1024];
static int arc_tab,arc_group,arc_choice,arc_agent,arc_slot,arc_gun=1,arc_confirm;
static Kit kit_clip;
static int kit_source; // One-based squad position, zero while the clipboard is empty.
static const char *arc_msg="";
static const char *roles[]={"LIBERO","ASSALTO","INFILTRAZIONE","SUPPORTO","TIRATORE","SABOTAGGIO"};
static const char *groups[]={"ARSENALE","COMBINAZIONI","INNESTI","RICERCA","SQUADRA","PERSUASIONE","SCONTRO","METROPOLI","OPERAZIONI","LOGISTICA","CARRIERA"};
static int arc_active(void){
    return !in_network_game && pktrec_mode==PktR_NONE && login_control[0].State!=LognCt_NetStarted &&
        (ingame.DisplayMode==DpM_ENGINEPLY || ingame.DisplayMode==DpM_PURPLEMNU);
}
static int arc_shop(void){
    return arc_active() && ingame.DisplayMode==DpM_PURPLEMNU && screentype==SCRT_EQUIP &&
        arc_agent<cryo_agents.NumAgents && local_player_no<PLAYERS_LIMIT;
}
static void arc_read_file(void){
    FILE *f=fopen(arc_file,"rb");
    if(!f){if(errno!=ENOENT)arc_fault=1;return;}
    Archive a={0};
    size_t n=fread(&a,1,sizeof a,f);
    if(ferror(f) || fgetc(f)!=EOF)arc_fault=1;
    else if(n==sizeof a-8*sizeof(Uint32) && !memcmp(a.tag,"SWAR001",8)){
        memmove(a.kits,a.date+80,sizeof a.kits);
        memset(a.date+80,0,8*sizeof(Uint32));
        memcpy(a.tag,"SWAR002",8);
    }else if(n!=sizeof a || memcmp(a.tag,archive.tag,8))arc_fault=1;
    for(int j=0;!arc_fault && j<12;j++){
        Kit *k=&a.kits[j/3][j%3];
        if(k->role>=6 || k->amount[0]>1)arc_fault=1;
        for(int w=1;w<=KIT_LIMIT;w++)if(k->amount[w]>4)arc_fault=1;
    }
    fclose(f);
    if(!arc_fault)archive=a;
}
static void arc_load(void){
    if(arc_loaded)return;
    arc_loaded=1;
    memcpy(archive.tag,"SWAR002",8);
    if(verify || getenv("SWFX_GL_HIDDEN"))return;
    char *dir=SDL_GetPrefPath("Melchior","SyndWars");
    if(!dir){arc_fault=1;return;}
    int n=snprintf(arc_file,sizeof arc_file,"%sdossier.dat",dir);
    SDL_free(dir);
    if(n<1 || n>=(int)sizeof arc_file){arc_fault=1;return;}
    arc_read_file();
}
static int arc_save(void){
    if(arc_fault)return 0;
    if(!arc_file[0]){arc_dirty=0;return 1;}
    char tmp[1060];
    snprintf(tmp,sizeof tmp,"%s.%ld.tmp",arc_file,(long)getpid());
    FILE *f=fopen(tmp,"wb");
    int ok=f && fwrite(&archive,sizeof archive,1,f)==1 && !fflush(f) && !fsync(fileno(f));
    if(f && fclose(f))ok=0;
    if(ok && !rename(tmp,arc_file)){arc_dirty=0;return 1;}
    remove(tmp);arc_dirty=1;arc_retry=SDL_GetTicks()+5000;return 0;
}
static void award(int id,int earned){
    if(!earned || archive.date[id])return;
    archive.date[id]=(Uint32)time(NULL);
    arc_queue[arc_write++]=id;arc_dirty=1;
}
static int arc_count(int start,int n){
    int total=0;
    for(int i=start;i<start+n;i++)total+=archive.date[i]!=0;
    return total;
}
#define GUN(w) (1u<<((w)-1))
static struct Thing *arc_person(int a){
    if(ingame.DisplayMode!=DpM_ENGINEPLY || local_player_no>=PLAYERS_LIMIT || !things)return NULL;
    struct Thing *t=players[local_player_no].MyAgent[a];
    if((uintptr_t)t<=(uintptr_t)things || (uintptr_t)t>(uintptr_t)(things+THINGS_LIMIT))return NULL;
    return t->Type==TT_PERSON && !(t->Flag&TngF_Destroyed)?t:NULL;
}
static int arc_roster(int a){
    return ingame.DisplayMode==DpM_ENGINEPLY?arc_person(a)!=NULL:a<cryo_agents.NumAgents;
}
static unsigned arc_guns(int a){
    struct Thing *t=arc_person(a);
    return t?(t->U.UPerson.WeaponsCarried & ~GUN(WEP_ENERGYSHLD)):cryo_agents.Weapons[a];
}
static union Mod *arc_mods(int a){
    struct Thing *t=arc_person(a);
    return t?&t->U.UPerson.UMod:&cryo_agents.Mods[a];
}
static int arm_amount(int a,int w){
    if(!arc_roster(a) || !(arc_guns(a)&GUN(w)))return 0;
    int fp=weapon_fourpack_index(w);
    if(fp>=WFRPK_COUNT)return 1;
    return arc_person(a)?SDL_max(1,players[local_player_no].FourPacks[fp][a]):cryo_agents.FourPacks[a].Amount[fp];
}
// Entries before the cursor undo edits. Entries after it replay them.
// Only the draft is exchanged, never the saved profile or a purchase.
enum { KIT_HISTORY=16 };
// These twelve independent drafts live only until the Dossier closes.
typedef struct {
    Kit plan,base,history[KIT_HISTORY];
    int cursor,end;
} KitEditor;
static KitEditor kit_edits[4][3];
static KitEditor *kit_edit(void){
    return &kit_edits[arc_agent][arc_slot];
}
static int kit_changed(const KitEditor *ed){
    return memcmp(&ed->plan,&ed->base,sizeof ed->plan)!=0;
}
static int kit_changes(void){
    int n=0;
    for(int a=0;a<4;a++)for(int j=0;j<3;j++)n+=kit_changed(&kit_edits[a][j]);
    return n;
}
static void kit_record(Kit before){
    KitEditor *ed=kit_edit();
    if(!memcmp(&before,&ed->plan,sizeof before))return;
    if(ed->cursor==KIT_HISTORY){
        memmove(ed->history,ed->history+1,(KIT_HISTORY-1)*sizeof(Kit));
        ed->cursor--;
    }
    ed->history[ed->cursor++]=before;
    ed->end=ed->cursor;
}
static void kit_recall(int redo){
    KitEditor *ed=kit_edit();
    if(redo?ed->cursor==ed->end:!ed->cursor){
        arc_msg=redo?"NESSUNA MODIFICA DA RIPETERE":"NESSUNA MODIFICA DA ANNULLARE";
        return;
    }
    int i=redo?ed->cursor++:--ed->cursor;
    Kit current=ed->plan;
    ed->plan=ed->history[i];ed->plan.amount[0]=current.amount[0];
    ed->history[i]=current;
    arc_msg=redo?"MODIFICA BOZZA RIPETUTA":"MODIFICA BOZZA ANNULLATA";
}
static void arc_select(void){
    KitEditor *ed=kit_edit();
    // Refresh untouched free slots from inventory, preserving even a fully undone edit.
    if(!ed->end){
        ed->plan=archive.kits[arc_agent][arc_slot];
        if(!ed->plan.amount[0] && arc_roster(arc_agent))
            for(int w=1;w<=KIT_LIMIT;w++)ed->plan.amount[w]=arm_amount(arc_agent,w);
        ed->base=ed->plan;
    }
    arc_confirm=0;arc_msg="";
}
static void kit_begin(void){
    memset(kit_edits,0,sizeof kit_edits);
    kit_source=0;
    arc_select();
}
static int kit_cost,kit_units,kit_weight,kit_energy,kit_slots;
static long long kit_balance;
// Trim only the draft. Reserve funds and slots for the highlighted type first.
static void kit_fit(void){
    Kit *plan=&kit_edit()->plan;
    if(!arc_shop()){arc_msg="ADATTA SOLO DA EQUIPAGGIAMENTO";return;}
    u32 mask=cryo_agents.Weapons[arc_agent];
    struct WeaponsFourPack packs=cryo_agents.FourPacks[arc_agent];
    long balance=ingame.Credits;
    int changed=0;
    for(int i=0;i<=KIT_LIMIT;i++){
        if(i==arc_gun)continue;
        int w=i?i:arc_gun;
        if(!plan->amount[w])continue;
        int count=arm_amount(arc_agent,w),cost=100*weapon_defs[w].Cost;
        while(count<plan->amount[w] && cost<=balance && weapon_available_for_purchase(w)
            && weapons_add_one(&mask,&packs,w)){
            balance-=cost;
            count++;
        }
        if(count<plan->amount[w]){plan->amount[w]=count;changed=1;}
    }
    arc_msg=changed?"BOZZA ADATTATA - Z ANNULLA":"BOZZA GIA COMPATIBILE";
}
static const char *kit_plan(int apply){
    const Kit *plan=&kit_edit()->plan;
    kit_cost=kit_units=kit_weight=kit_energy=0;
    int a=arc_agent,slots=0;
    u32 combined=arc_roster(a)?arc_guns(a):0;
    for(int w=1;w<=KIT_LIMIT;w++)if(plan->amount[w]){
        combined|=GUN(w);
        slots++;kit_weight+=weapon_defs[w].Weight;
        kit_energy+=weapon_defs[w].EnergyUsed;
        int n=(int)plan->amount[w]-arm_amount(a,w);
        if(n>0){kit_cost+=n*100*weapon_defs[w].Cost;kit_units+=n;}
    }
    kit_slots=weapons_count_used_slots(combined);
    kit_balance=(long long)ingame.Credits-kit_cost;
    if(!slots)return "SELEZIONA UN'ARMA";
    if(!arc_shop())return "ACQUISTI SOLO DA EQUIPAGGIAMENTO";
    if(!kit_units)return "DOTAZIONE GIA' COMPLETA";
    if(kit_balance<0)return "CREDITI INSUFFICIENTI";
    // Simulate native slot and pack rules first. Never sell surplus gear.
    u32 mask=cryo_agents.Weapons[a];
    struct WeaponsFourPack packs=cryo_agents.FourPacks[a];
    for(int w=1;w<=KIT_LIMIT;w++)for(int n=arm_amount(a,w);n<plan->amount[w];n++){
        if(!weapon_available_for_purchase(w))return "RICERCA O ACQUISTO NON DISPONIBILE";
        if(!weapons_add_one(&mask,&packs,w))return "SPAZIO ESAURITO O LIMITE SCORTE";
    }
    if(apply){
        struct AgentInfo old=cryo_agents;
        PlayerInfo player=players[local_player_no];
        for(int w=1;w<=KIT_LIMIT;w++)while(arm_amount(a,w)<plan->amount[w]){
            if(!free_slot(a,w) || !player_cryo_add_weapon_one(a,w)){
                cryo_agents=old;players[local_player_no]=player;
                return "ACQUISTO ANNULLATO";
            }
        }
        ingame.Credits-=kit_cost;ingame.Expenditure+=kit_cost;
        refresh_equip_list=1;
        award(79,1);arc_save();
    }
    return NULL;
}
#include "career.inc"
#include "distinctions.inc"
