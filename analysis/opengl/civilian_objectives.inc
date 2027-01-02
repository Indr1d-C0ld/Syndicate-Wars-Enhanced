// SPDX-License-Identifier: GPL-2.0-or-later
#include "command.h"
#include "lvfiles.h"
#include "lvobjctv.h"
#include "pepgroup.h"

// Keep mission targets out of ambient crowd reactions. A later occupant
// of the same slot must not inherit the previous person's protection.
static struct {
    unsigned person[THINGS_LIMIT]; // UniqueID + 1, including a valid ID of zero.
    Uint8 group[PEOPLE_GROUPS_LIMIT];
} civil_mission;

static void civil_protect_person(int id){
    if(id>0 && id<THINGS_LIMIT && things[id].Type==TT_PERSON)
        civil_mission.person[id]=1u+things[id].U.UPerson.UniqueID;
}

// See fix_single_objective and test_objective. Counts, vehicle IDs and
// coordinates share fields with person and group references.
static void civil_protect_goal(const struct Objective *o){
    int group=-1;
    switch(o->Type){
    case GAME_OBJ_P_DEAD: case GAME_OBJ_P_ARRIVES:
    case GAME_OBJ_PERSUADE_P: case GAME_OBJ_PKILL_P: case GAME_OBJ_P_NEAR:
        civil_protect_person(o->Thing);
        if(o->Type==GAME_OBJ_P_NEAR)civil_protect_person(o->Y);
        break;
    case GAME_OBJ_ALL_G_DEAD: case GAME_OBJ_MEM_G_DEAD:
    case GAME_OBJ_MEM_G_ARRIVES: case GAME_OBJ_ALL_G_ARRIVES:
    case GAME_OBJ_PERSUADE_MEM_G: case GAME_OBJ_PERSUADE_ALL_G:
    case GAME_OBJ_PKILL_MEM_G: case GAME_OBJ_PKILL_ALL_G:
    case GAME_OBJ_PROTECT_G: case GAME_OBJ_P_PERS_G:
        group=o->Thing;
        if(o->Type==GAME_OBJ_P_PERS_G)civil_protect_person(o->Arg2);
        break;
    case GAME_OBJ_MEM_G_NEAR: case GAME_OBJ_ALL_G_USE_V: case GAME_OBJ_MEM_G_USE_V:
        if(o->Type==GAME_OBJ_MEM_G_NEAR)civil_protect_person(o->Thing);
        // Zero is a valid primary group, but an invalid secondary one.
        if(o->Arg2)group=o->Arg2;
        break;
    }
    if(group>=0 && group<PEOPLE_GROUPS_LIMIT)civil_mission.group[group]=1;
}

static void civil_protect_mission(void){
    memset(&civil_mission,0,sizeof civil_mission);
    if(!things || env_mission<0 || env_mission>=MISSIONS_MAX_COUNT)return;
    // WAIT/WAND/UNTIL_OBJV use a separate table of level goals. Resolve
    // only those explicitly referenced, ignoring unused editor entries.
    if(game_commands && game_used_lvl_objectives){
        for(int i=1;i<next_command;i++){
            const struct Command *cmd=game_commands+i;
            if(cmd->Type!=PCmd_WAIT_OBJV && cmd->Type!=PCmd_WAND_OBJV && cmd->Type!=PCmd_UNTIL_OBJV)continue;
            int id=cmd->OtherThing;
            if(id>0 && id<next_used_lvl_objective)civil_protect_goal(game_used_lvl_objectives+id);
        }
    }
    if(!game_used_objectives)return;
    const struct Mission *m=mission_list+env_mission;
    const int heads[]={m->SuccessHead,m->FailHead};
    for(int chain=0;chain<2;chain++){
        int id=heads[chain];
        // Same limit as fix_mission_used_objectives. Include hidden goals.
        for(int n=0;n<100 && id>0 && id<next_used_objective;n++){
            const struct Objective *o=game_used_objectives+id;
            id=o->Next;
            // Campaign goals can retain the base level on a variant reload.
            if(o->Map && o->Map!=env_map)continue;
            if(o->Level && o->Level!=LEVEL_NUM_STRAIN(current_level) &&
               o->Level!=LEVEL_NUM_STRAIN(m->LevelNo))continue;
            civil_protect_goal(o);
        }
    }
}

static int civil_protected(const struct Thing *t){
    const struct TngUPerson *p=&t->U.UPerson;
    int id=t->ThingOffset;
    // Commands can change during play. The group index follows the
    // native LinkSameGroup lists, independently of temporary allegiance.
    // The engine also uses a timed wander for ordinary pedestrians.
    // Never interrupt a conditional wander or a destination command.
    int wandering=t->State==PerSt_WANDER && t->SubState==PCmd_WAND_TIME;
    return ((p->ComHead || p->ComCur) && !wandering) || p->Within ||
        civil_mission.group[p->Group&PEOPLE_GROUPS_INDEX_MASK] ||
        (id>0 && id<THINGS_LIMIT && civil_mission.person[id]==1u+p->UniqueID);
}
