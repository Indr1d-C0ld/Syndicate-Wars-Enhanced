// SPDX-License-Identifier: GPL-2.0-or-later
#include "people.h"
#include "pepgroup.h"
#include "campaign.h"
typedef struct {
    char alias[13];
    Uint8 face,tint,role,module;
    Uint32 xp,wins,kills,voices;
} Career;
typedef struct {Uint32 kills,voices,recruits;} Sortie;
enum { BENCH_COUNT=6 };
typedef struct {Uint8 fitting,load;Uint16 wear;} Tuning;
typedef struct {int heat,used,delay,period,reason,jam,feed_after_vent;Uint32 stamp;} GunCycle;
static Tuning bench[256][BENCH_COUNT];
static GunCycle cycle_gun[4][BENCH_COUNT];
static int weapon_monitor;
static void reset_guns(void){
    weapon_monitor=0;
    memset(cycle_gun,0,sizeof cycle_gun);
}
static Career staff[256];
static Uint8 wounds[256];
typedef struct {Uint8 enabled,recovery[5];} Augment;
typedef struct {unsigned clock,online,injured;int priority,secondary,reserve_mode,solo,standby,one_pulse,plain_view,monitor;int stress[5],fault[5];} Bus;
static Augment aug[256];
static Bus bus[4];
static Sortie duty[4];
enum { STAFF_READ_FAILED=1, STAFF_WRITE_FAILED=2 };
static int staff_fault,staff_fault_slot,staff_edit;
static char staff_text[13];
static const char *grades[]={"RECLUTA","OPERATIVO","SPECIALISTA","VETERANO","ELITE","LEGGENDA"};
static const Uint32 levels[]={0,100,300,650,1100,1800};
static int grade_for_xp(Uint32 xp){
    int i=0;
    while(i<5 && xp>=levels[i+1])i++;
    return i;
}
static int grade(const Career *p){return grade_for_xp(p->xp);}
// The original game moves RandomName with the agent, including bench swaps.
// Standalone missions and old saves can lack a generated name table.
static int staff_id(int a){
    int id=(Uint8)cryo_agents.RandomName[a];
    if(a>=cryo_agents.NumAgents || id>=100)return 128+a;
    for(int j=0;j<cryo_agents.NumAgents && j<32;j++)
        if(j!=a && cryo_agents.RandomName[a]==cryo_agents.RandomName[j])return 128+a;
    return id;
}
static Career *member(int a){return &staff[staff_id(a)];}
static const int drive_cost[]={4,5,7,3,6};
static int clinic_zone=2,clinic_level=1,clinic_confirm;
static int implant_level(int a,int z){return cybmod_level(arc_mods(a),z);}
#include "bionics.inc"
static const char *callsign(int a){
    static const char *names[]={"VEGA","ONYX","ECHO","NOVA"};
    Career *p=member(a);
    if(*p->alias)return p->alias;
    if(staff_id(a)<100 && (background_type!=1 || staff_id(a)<50)){
        const char *name=get_cryo_agent_name(a);
        if(name && *name)return name;
    }
    return names[a%4];
}
extern const char *__real_get_cryo_agent_name(short);
const char *__wrap_get_cryo_agent_name(short a){
    if(a>=0 && a<32 && a<cryo_agents.NumAgents && arc_active() && *member(a)->alias)return member(a)->alias;
    return __real_get_cryo_agent_name(a);
}
static void career_badges(void){
    int trained=0;
    for(int a=0;a<4;a++)if(arc_roster(a)){
        Career *p=member(a);
        award(80,*p->alias);award(81,p->wins);
        for(int i=2;i<=5;i++)award(80+i,grade(p)>=i);
        award(86,p->voices>=10);trained+=grade(p)>=2;
    }
    award(87,trained==4);
}
static void career_clear(void){
    memset(anatomy,0,sizeof anatomy);laboratory=(Laboratory){0};
    clinic_lab=clinic_view=clinic_layer=clinic_zoom=clinic_confirm=branch=0;
    surgery_id=-1;
    memset(wounds,0,sizeof wounds);
    memset(bench,0,sizeof bench);reset_guns();
    memset(aug,0,sizeof aug);memset(bus,0,sizeof bus);
    memset(staff,0,sizeof staff);memset(duty,0,sizeof duty);
    staff_fault=staff_edit=0;
}
extern void __real_cryo_agents_assign_random_names_and_sex(void);
void __wrap_cryo_agents_assign_random_names_and_sex(void){
    __real_cryo_agents_assign_random_names_and_sex();career_clear();
}
typedef struct {
    char tag[8],names[32];
    Uint8 faction,count;
    Career team[32];
    Augment drives[32];
    Tuning guns[32][BENCH_COUNT];
    Uint8 recovery[32];
    Laboratory lab;
    Anatomy bodies[32];
} StaffFile;
// Keep track of failed reads independently of the currently loaded team.
// Saving another slot must not discard protection for a rejected sidecar.
static Uint8 staff_rejected[256];
static int preserve_sidecar(const char *path){
    char copy[1120];
    for(unsigned i=1;i<=999;i++){
        snprintf(copy,sizeof copy,"%s.rejected-%u",path,i);
        // The atomic replacement below leaves this link to the old bytes intact.
        if(!link(path,copy) || errno==ENOENT)return 1;
        if(errno!=EEXIST)break;
    }
    return 0;
}
static void career_file(int slot,int write_mode){
    if(!write_mode)career_clear();
    if(!arc_file[0])return;
    staff_fault_slot=slot;
    staff_fault=write_mode?STAFF_WRITE_FAILED:STAFF_READ_FAILED;
    if(cryo_agents.NumAgents>32 || (unsigned)slot>=SDL_arraysize(staff_rejected))return;
    StaffFile f={.tag="SWID005",.faction=background_type,.count=cryo_agents.NumAgents};
    memcpy(f.names,cryo_agents.RandomName,32);
    char path[1080],tmp[1120];
    snprintf(path,sizeof path,"%s.agents-%d",arc_file,slot);
    if(write_mode){
        f.lab=laboratory;
        for(int i=0;i<f.count;i++){f.bodies[i]=*body_of(i);f.recovery[i]=wounds[staff_id(i)];f.team[i]=*member(i);f.drives[i]=aug[staff_id(i)];memcpy(f.guns[i],bench[staff_id(i)],sizeof f.guns[i]);}
        snprintf(tmp,sizeof tmp,"%s.%ld.tmp",path,(long)getpid());
        FILE *out=fopen(tmp,"wb");
        if(!out)return;
        int ok=fwrite(&f,sizeof f,1,out)==1 && !fflush(out) && !fsync(fileno(out));
        if(fclose(out) || !ok || (staff_rejected[slot] && !preserve_sidecar(path)) ||
           rename(tmp,path)){remove(tmp);return;}
    }else{
        FILE *in=fopen(path,"rb");
        if(!in){
            if(errno==ENOENT)staff_fault=0;
            staff_rejected[slot]=staff_fault!=0;
            return;
        }
        staff_rejected[slot]=1;
        StaffFile data={0};
        size_t bytes=fread(&data,1,sizeof data,in);
        int ok=fgetc(in)==EOF && !ferror(in);
        if((bytes==offsetof(StaffFile,drives) && !memcmp(data.tag,"SWID001",8)) ||
           (bytes==offsetof(StaffFile,guns) && !memcmp(data.tag,"SWID002",8)) ||
           (bytes==offsetof(StaffFile,recovery) && !memcmp(data.tag,"SWID003",8)) ||
           (bytes==offsetof(StaffFile,lab) && !memcmp(data.tag,"SWID004",8)))
            memcpy(data.tag,f.tag,8);
        else if(bytes!=sizeof data)ok=0;
        fclose(in);
        if(!ok || memcmp(&f,&data,offsetof(StaffFile,count)+1))return;
        if(!valid_laboratory(data.lab))return;
        for(int i=0;i<f.count;i++){
            for(int j=0;j<BENCH_COUNT;j++){
                Tuning g=data.guns[i][j];
                if(g.fitting>3 || g.load>2 || g.wear>1000)return;
            }
            Career *p=data.team+i;
            if(!valid_anatomy(data.bodies+i,data.lab))return;
            if(data.recovery[i]>2 || data.drives[i].enabled>31 || p->alias[12] || p->role>=6 || p->face>=8 || p->tint>=6 || p->module>=4 || p->xp>10000000)return;
        }
        laboratory=data.lab;
        for(int i=0;i<f.count;i++){*body_of(i)=data.bodies[i];wounds[staff_id(i)]=data.recovery[i];*member(i)=data.team[i];aug[staff_id(i)]=data.drives[i];memcpy(bench[staff_id(i)],data.guns[i],sizeof data.guns[i]);}
    }
    staff_rejected[slot]=staff_fault=0;
}
extern int __real_save_game_write(ubyte,char *);
extern ubyte __real_load_game(int,char *);
int __wrap_save_game_write(ubyte slot,char *desc){
    int result=__real_save_game_write(slot,desc);
    if(!result && !in_network_game){arc_load();career_file((ingame.Flags&GamF_MortalGame)?0:slot,1);}
    return result;
}
ubyte __wrap_load_game(int slot,char *desc){
    ubyte result=__real_load_game(slot,desc);
    if(!result){arc_load();career_file(slot,0);}
    return result;
}
static int career_slot(const struct Thing *t){
    if(!t || ingame.DisplayMode!=DpM_ENGINEPLY || !arc_active())return -1;
    for(int i=0;i<4;i++)if(arc_person(i)==t)return i;
    return -1;
}
static int expertise(int a,int role){
    return a>=0 && member(a)->role==role && grade(member(a))>=3;
}
static int stride_penalty(int a){
    return a<0?0:wounds[staff_id(a)]*(expertise(a,2)?3:6);
}
#include "workshop.inc"
#include "cyber.inc"
void career_action(struct Thing *src,struct Thing *dst,int voice){
    int a=career_slot(src);
    if(a<0 || !dst || dst==src)return;
    if(voice){
        duty[a].voices++;
        // Native persuasion has already changed EffectiveGroup at this hook.
        if((dst->U.UPerson.Group & PEOPLE_GROUPS_INDEX_MASK)!=ingame.MyGroup &&
            person_type_is_any_major_faction(dst->SubType))duty[a].recruits++;
    }else if(dst->U.UPerson.EffectiveGroup!=ingame.MyGroup && person_type_is_any_major_faction(dst->SubType))
        duty[a].kills++;
}
ushort career_persuasion(struct Thing *src,ushort energy){
    int a=career_slot(src);
    int pct=100-6*drive_level(a,MODGRP_BRAIN)-10*!!powered(a,MIND,1);
    if(a>=0 && member(a)->role==2 && grade(member(a))>0)pct-=15;
    return (energy*pct+50)/100;
}
static unsigned duty_parts(int a){
    return SDL_min(4u,duty[a].kills+duty[a].recruits);
}
static int duty_xp(int a){
    return 100+SDL_min(duty[a].kills,5u)*8+SDL_min(duty[a].voices,5u)*10;
}
static Uint32 victory_xp(int a){
    return SDL_min(10000000u,member(a)->xp+duty_xp(a));
}
// Resolve recovery before native roster compaction. New wounds never heal
// in the sortie that caused them. Reserve agents also get rest.
static int squad_care(const PlayerInfo *pl){
    int care=1;
    for(int a=0;a<playable_agents && a<4;a++){
        struct Thing *t=pl->MyAgent[a];
        if(t && t->Type==TT_PERSON && !(t->Flag&TngF_Destroyed) && t->Health>0 && expertise(a,3))care=2;
    }
    return care;
}
static int projected_wounds(const PlayerInfo *pl,int a,int care){
    int remaining=SDL_max(0,(int)wounds[staff_id(a)]-care);
    if(a>=4 || a>=playable_agents)return remaining;
    const struct Thing *t=pl->MyAgent[a];
    if(!t || t->Type!=TT_PERSON || (t->Flag&TngF_Destroyed) || t->Health<=0)return remaining;
    int maximum=t->U.UPerson.MaxHealth;
    if(maximum>0 && t->Health*2<=maximum)
        remaining=SDL_max(remaining,t->Health*4<=maximum?2:1);
    return remaining;
}
static void recovery_step(PlayerInfo *pl){
    int care=squad_care(pl);
    for(int a=0;a<cryo_agents.NumAgents && a<32;a++){
        Uint8 *remaining=wounds+staff_id(a);
        for(int z=0;z<5;z++){
            if(a<4 && (bus[a].injured&(1<<z)))continue;
            Uint8 *injury=body_of(a)->trauma+z;
            *injury=SDL_max(0,(int)*injury-care);
        }
        *remaining=projected_wounds(pl,a,care);
    }
}
static void career_finish(PlayerInfo *pl,int won){
    if(won){
        recovery_step(pl);
        unsigned salvage=1;
        for(int a=0;a<playable_agents && a<4;a++)salvage+=duty_parts(a);
        laboratory.parts=SDL_min(9999u,laboratory.parts+salvage);
    }
    for(int a=0;a<playable_agents && a<4;a++){
        struct Thing *t=pl->MyAgent[a];
        Career *p=member(a);
        if(!t || t->Type!=TT_PERSON)continue;
        if(t->Flag&TngF_Destroyed){*body_of(a)=(Anatomy){0};wounds[staff_id(a)]=0;*p=(Career){0};aug[staff_id(a)]=(Augment){0};memset(bench[staff_id(a)],0,sizeof bench[0]);continue;}
        if(!won)continue;
        p->wins++;p->kills+=duty[a].kills;p->voices+=duty[a].voices;
        p->xp=victory_xp(a);
    }
    memset(duty,0,sizeof duty);
}
extern void __real_cryo_update_agents_from_player(PlayerInfo *);
void __wrap_cryo_update_agents_from_player(PlayerInfo *pl){
    if(arc_active() && local_player_no<PLAYERS_LIMIT && pl==players+local_player_no){
        int state=get_mission_state_using_state_slot(ingame.CurrentMission);
        if(state==MResol_UNDECIDED)state=ingame.MissionStatus;
        career_finish(pl,state==MResol_COMPLETED);
    }
    __real_cryo_update_agents_from_player(pl);
    reset_guns();memset(bus,0,sizeof bus);
}
// Percentage adjustments after the original implant resistances, before shields.
static int career_power(int a,int type,int incoming){
    Career *p=member(a);
    int rank=grade(p),role=p->role;
    int automatic=type==DMG_UZI || type==DMG_MINIGUN;
    int beam=type==DMG_LASER || type==DMG_ELLASER || type==DMG_BEAM;
    int precision=type==DMG_LONGRANGE;
    int bonus=0;
    if(!rank)return 0;
    if(incoming){
        if(role==1)bonus+=4;
        if(role==2)bonus-=6;
        if(role==3)bonus-=10;
        if(role==4 && automatic)bonus+=5;
        if(role==5 && type==DMG_RAP)bonus-=12;
        return bonus;
    }
    if(role==1 && automatic)bonus+=8+rank;
    if(role==2)bonus-=4;
    if(role==3)bonus-=6;
    if(role==4 && precision)bonus+=12+rank;
    if(role==5)bonus+=type==DMG_RAP?15:-3;
    if(rank>=2){
        if(p->module==1)bonus+=automatic?8:-4;
        if(p->module==2)bonus+=precision?10:-4;
        if(p->module==3)bonus+=beam?9:-4;
    }
    return bonus;
}
short career_hit(struct Thing *src,struct Thing *dst,short hp,ushort type){
    if(hp<=0 || !src || !dst || src==dst || type==DMG_NULL || type>=DMG_TYPES_COUNT)return hp;
    int a=career_slot(src),b=career_slot(dst),pct=100;
    if(a>=0 && b>=0)return hp;
    if(a>=0)pct+=career_power(a,type,0)+3*drive_level(a,MODGRP_ARMS);
    if(a>=0){
        if(powered(a,ARMS,2) && (type==DMG_UZI || type==DMG_MINIGUN))pct+=8;
        pct-=trauma_penalty(a,MODGRP_ARMS);
    }
    if(b>=0){
        if(type==DMG_RAP && powered(b,SHELL,1))pct-=18;
        if((type==DMG_LASER || type==DMG_ELLASER || type==DMG_BEAM) && powered(b,SHELL,2))pct-=10;
        pct-=3*drive_level(b,MODGRP_CHEST);
        if(type==DMG_LASER || type==DMG_BEAM || type==DMG_ELLASER || type==DMG_ELSTRAND)
            pct-=4*drive_level(b,MODGRP_EPIDERM);
    }
    if(b>=0 && grade(member(b)))pct+=career_power(b,type,1);
    return SDL_clamp((hp*pct+50)/100,1,32767);
}
static const int trims[]={128,160,192,224,112,144};
static int visage(int a){return (staff_id(a)+member(a)->face)%8;}
static int trim(int a){return trims[(staff_id(a)+member(a)->tint)%6];}
// init_player calls this even after a restart which skips mission_over.
extern void __real_player_agents_init_prev_weapon(PlayerIdx);
void __wrap_player_agents_init_prev_weapon(PlayerIdx player){
    __real_player_agents_init_prev_weapon(player);
    if(player==local_player_no){reset_guns();memset(duty,0,sizeof duty);memset(bus,0,sizeof bus);}
}
