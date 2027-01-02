// SPDX-License-Identifier: GPL-2.0-or-later
// Private pedestrian ties. Native mission groups and allegiance never change.
enum { CIV_PARTY_SIZE=3, CIV_PARTIES=THINGS_LIMIT/2, CIV_SAMPLE=4 };
typedef struct {
    int uid,party,candidate,candidate_uid,streak;
    unsigned sample,seen,apart,rest,slow;
    NavPoint prior,last;
    int scattered;
} CivilLink;
typedef struct { int count,id[CIV_PARTY_SIZE]; } CivilParty;
static CivilLink civil_links[THINGS_LIMIT];
static CivilParty civil_parties[CIV_PARTIES+1];
static struct { int active,pairs,trios,alerts,turns,waits,splits,reunions,returns,losses,expired; } social;

static void reset_civil_groups(void){
    memset(civil_links,0,sizeof civil_links);
    memset(civil_parties,0,sizeof civil_parties);
    social=(typeof(social)){0};
}
static int civil_member(int id){
    if(id<=0 || id>=THINGS_LIMIT || things[id].Type!=TT_PERSON)return 0;
    CivilLink *l=civil_links+id;
    return l->uid==things[id].U.UPerson.UniqueID?l->party:0;
}
static int civil_together(int a,int b){
    int party=civil_member(a);
    return party && a!=b && party==civil_member(b);
}
static int civil_walker(int id){
    struct Thing *t=things+id;
    CivilMemory *m=civil_memories+id;
    return t->Type==TT_PERSON && t->State==PerSt_WANDER && !(t->Flag&(TngF_DangerFlee|TngF_TriggerUse)) &&
        !t->U.UPerson.RecoilTimer && !civil_flights[id].running && civil_eligible(t) &&
        !(m->uid==t->U.UPerson.UniqueID && m->place[0].seen && env_tick-m->place[0].seen<12);
}
static void civil_attach(int party,int id){
    CivilParty *g=civil_parties+party;
    g->id[g->count++]=id;
    civil_links[id]=(CivilLink){.party=party,.uid=things[id].U.UPerson.UniqueID,
        .seen=env_tick,.last=nav_pos(things+g->id[0])};
}
static void civil_leave(CivilParty *g,int slot){
    int id=g->id[slot];
    civil_links[id]=(CivilLink){.uid=civil_links[id].uid,.rest=env_tick};
    for(int i=slot+1;i<g->count;i++)g->id[i-1]=g->id[i];
    g->count--;
    if(g->count==1){
        int last=g->id[0];
        civil_links[last]=(CivilLink){.uid=civil_links[last].uid,.rest=env_tick};
        g->count=0;social.active--;
    }else if(!slot){
        // The new pair cannot use sightings of the former leader.
        for(int i=0;i<g->count;i++){
            CivilLink *l=civil_links+g->id[i];
            l->seen=l->slow=l->apart=0;
            l->scattered=0;
        }
    }
}
// Confirm a loss before removing a former member. Only surviving members
// of this exact party can respond, at most once per observed casualty.
static void civil_check_party(CivilParty *g){
    for(int i=g->count-1;i>=0 && g->count;i--){
        int id=g->id[i],uid=civil_links[id].uid;
        struct Thing *t=things+id;
        if(civil_loss_confirmed(t,uid)){
            for(int j=0;j<g->count;j++){
                int peer=g->id[j];
                if(j!=i && civil_member(peer))
                    social.losses+=civil_witness_loss(peer,id,uid);
            }
        }else if(civil_member(id) && civil_eligible(t))continue;
        civil_leave(g,i);
    }
}
static int civil_joinable(int id,int other){
    int party=civil_member(other);
    if(!party)return other<id;
    const CivilParty *g=civil_parties+party;
    if(g->count>=CIV_PARTY_SIZE || other!=g->id[0])return 0;
    int peer=g->id[1];
    NavPoint a=nav_pos(things+id),b=nav_pos(things+peer);
    return civil_walker(peer) && nav_dist(a,b)<=320 && civil_visible(a,b);
}
// Sample actual movement as well as heading. A stationary queue, a
// single crossing or an isolated pair on opposite sides of a wall do
// not form a party. Each free walker follows one prospect at a time.
static void civil_find_company(void){
    int bins[64*64]={0},next[THINGS_LIMIT],moving[THINGS_LIMIT],count=0;
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        CivilLink *l=civil_links+id;
        if(l->party && civil_parties[l->party].id[0]!=id)continue;
        if(!civil_walker(id)){
            l->sample=0;l->streak=0;continue;
        }
        if(l->uid!=t->U.UPerson.UniqueID)*l=(CivilLink){.uid=t->U.UPerson.UniqueID};
        if(l->rest && env_tick-l->rest<48)continue;
        NavPoint p=nav_pos(t);
        float step=nav_dist(p,l->prior);
        int walking=l->sample && env_tick-l->sample==CIV_SAMPLE && step>=24 && step<=256;
        l->prior=p;l->sample=env_tick;
        if(!walking){l->streak=0;continue;}
        int cell=((int)p.z>>9)*64+((int)p.x>>9);
        next[id]=bins[cell];bins[cell]=id;
        moving[count++]=id;
    }
    for(int i=0;i<count;i++){
        int id=moving[i];
        CivilLink *l=civil_links+id;
        if(l->party)continue;
        struct Thing *t=things+id;
        NavPoint p=nav_pos(t);
        int cx=(int)p.x>>9,cz=(int)p.z>>9,best=0;
        float range=321;
        for(int z=SDL_max(0,cz-1);z<=SDL_min(63,cz+1);z++)
        for(int x=SDL_max(0,cx-1);x<=SDL_min(63,cx+1);x++)
        for(int j=bins[z*64+x];j;j=next[j]){
            if(j==id)continue;
            if(t->U.UPerson.Angle>=8 || things[j].U.UPerson.Angle>=8)continue;
            int turn=abs(t->U.UPerson.Angle-things[j].U.UPerson.Angle);
            if(SDL_min(turn,8-turn)>1)continue;
            NavPoint q=nav_pos(things+j);
            float d=nav_dist(p,q);
            if(d>=range || d>320 || !civil_joinable(id,j) || !civil_visible(p,q))continue;
            best=j;range=d;
        }
        if(!best){l->streak=0;continue;}
        int uid=things[best].U.UPerson.UniqueID;
        if(l->candidate!=best || l->candidate_uid!=uid)l->streak=0;
        l->candidate=best;l->candidate_uid=uid;
        if(++l->streak<3)continue;
        int party=civil_member(best);
        if(!party){
            for(party=1;party<=CIV_PARTIES && civil_parties[party].count;party++){}
            if(party>CIV_PARTIES)return;
            civil_attach(party,best);social.active++;social.pairs++;
        }else social.trios++;
        civil_attach(party,id);
    }
}
// Look for a missing companion along the last stretch we could see.
// When both are walking again, only the follower changes direction.
static void civil_keep_contact(CivilParty *g,const Uint8 *forecast){
    int lead=g->id[0];
    struct Thing *first=things+lead;
    NavPoint a=nav_pos(first);
    for(int i=g->count-1;i>0;i--){
        int id=g->id[i];
        struct Thing *t=things+id;
        CivilLink *l=civil_links+id;
        NavPoint p=nav_pos(t);
        float gap=nav_dist(p,a);
        int visible=gap<=1280 && civil_visible(p,a);
        if(visible){l->seen=env_tick;l->last=a;}
        if((!visible || gap>384) && !l->apart){l->apart=env_tick;social.splits++;}
        if((l->seen && env_tick-l->seen>=96) ||
           (l->apart && env_tick-l->apart>=144 && (!visible || gap>240))){
            civil_leave(g,i);social.expired++;continue;
        }
        if((t->Flag&TngF_DangerFlee) || (visible && (first->Flag&TngF_DangerFlee))){
            l->scattered=1;continue;
        }
        if(visible && gap<=240){
            if(l->apart){
                social.reunions++;
                if(l->scattered)social.returns++;
            }
            l->apart=0;l->scattered=0;
            continue;
        }
        if(!l->apart || !l->seen || env_tick-l->seen>24 || !civil_walker(id))continue;
        if(visible && !civil_walker(lead))continue;
        int dir=civil_meet_angle(t,l->last,forecast);
        if(dir<0)continue;
        if(dir!=t->U.UPerson.Angle){
            change_person_angle(t,dir);
            social.turns++;
        }
        // Give the follower a few steps to close the gap. A leader never
        // slows for a hidden person or in the vicinity of live fire.
        NavPoint danger;
        if(visible && env_tick-l->apart<24 && first->U.UPerson.Angle<8 &&
           nav_dist(civil_ahead(a,first->U.UPerson.Angle),p)>gap &&
           !(env_live && civil_fire_at(a,&danger)))
            civil_links[lead].slow=env_tick;
    }
}
static void civil_group_turn(void){
    if(social.active){
        const Uint8 *forecast=env_live && watch_forecast()?watch_plan.cells:NULL;
        for(int i=1;i<=CIV_PARTIES;i++){
            CivilParty *g=civil_parties+i;
            if(!g->count)continue;
            civil_check_party(g);
            if(g->count && !(env_tick%CIV_SAMPLE))civil_keep_contact(g,forecast);
        }
    }
    if(!(env_tick%CIV_SAMPLE))civil_find_company();
}
static void civil_group_stride(struct Thing *t,int *dx,int *dz){
    int id=t->ThingOffset;
    if(!civil_member(id) || !civil_links[id].slow || env_tick-civil_links[id].slow>=CIV_SAMPLE ||
       (t->Flag2&(TgF2_ExistsOffMap|TgF2_KnockedOut|TgF2_IgnoreEnemies)) ||
       t->State!=PerSt_WANDER || t->Health<=0 || t->U.UPerson.RecoilTimer ||
       (t->Flag&(TngF_PlayerAgent|TngF_Persuaded|TngF_WepRecoil|TngF_TriggerUse|TngF_Destroyed)) ||
       civil_protected(t))return;
    NavPoint fire;
    if((env_live && civil_fire_threat(t,&fire)) || civil_memories[id].place[0].seen==env_tick)return;
    *dx-=*dx/4;*dz-=*dz/4;
    social.waits++;
}
