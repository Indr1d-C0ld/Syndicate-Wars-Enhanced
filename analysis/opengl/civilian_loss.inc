// SPDX-License-Identifier: GPL-2.0-or-later
// ASM_set_person_dead marks a casualty as destroyed before the dying
// animation finishes. Burning alone can still be reversed by the game.
static int civil_loss_confirmed(const struct Thing *lost,int expected_uid){
    if(lost->Type!=TT_PERSON || lost->U.UPerson.UniqueID!=expected_uid ||
       (lost->Flag&(TngF_PlayerAgent|TngF_SelectedAgent|TngF_Persuaded|TngF_InVehicle)) ||
       (lost->Flag2&(TgF2_ExistsOffMap|TgF2_KnockedOut)))return 0;
    return lost->State==PerSt_DEAD ||
        (lost->State==PerSt_DIEING && (lost->Flag&TngF_Destroyed));
}
// The group removes the bond after this observation, even if the death
// was out of sight. A later sighting of the body cannot trigger it again.
static int civil_witness_loss(int id,int lost_id,int expected_uid){
    if(id<=0 || id>=THINGS_LIMIT || lost_id<=0 || lost_id>=THINGS_LIMIT || id==lost_id)return 0;
    struct Thing *t=things+id,*lost=things+lost_id;
    if(!civil_loss_confirmed(lost,expected_uid) || !civil_eligible(t) ||
       lost->U.UPerson.OnFace || !person_is_basic_civilian(lost,1))return 0;
    NavPoint here=nav_pos(t),p=nav_pos(lost),danger;
    if(nav_dist(here,p)>640 || abs((t->Y>>5)-(lost->Y>>5))>150 ||
       !civil_visible(here,p) || abs((lost->Y>>5)-ground_height(p.x,p.z))>150)return 0;
    // Native scare_civs may already have started a flight. Do not steal
    // it, reset its timer, or relay a second alarm through the crowd.
    CivilMemory *m=civil_memories+id;
    if(civil_available(id) && !(t->Flag&TngF_TriggerUse) &&
       !(m->uid==t->U.UPerson.UniqueID && m->place[0].seen==env_tick) &&
       !(env_live && civil_fire_threat(t,&danger)) &&
       !(civil_pending && civil_shot_threat(t,&danger)))
        civil_begin(id,p.x,p.z,CIV_WITNESS,NULL); // Records even a blocked exit.
    else
        civil_remember(id,p.x,p.z);
    return 1;
}
