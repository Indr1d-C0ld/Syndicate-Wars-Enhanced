// SPDX-License-Identifier: GPL-2.0-or-later
// One secondary impulse from the first slab strike, independent of visibility.
// Store only the nearest exposed facades, never a pointer to a live Thing.
enum { IMPACT_SPEED=136, IMPACT_TARGETS=8 };
typedef struct {int id,key,loss;unsigned due;float range;PanelPoint point;int hot;} WallStrike;
// Keep simultaneous arrivals even when their facades are off screen.
typedef struct {WallStrike strike;Uint32 stamp;} WallArrival;
static WallArrival arrivals[64];
static int arrival_count;
static void remember_arrival(WallStrike hit){
    if(arrival_count<64)arrivals[arrival_count++]=(WallArrival){hit,render_anim_turn};
}
typedef struct {WallStrike wall[IMPACT_TARGETS];int count;} ImpactQueue;
static ImpactQueue wall_impulses[32];
static struct {int scheduled,stopped,hits,damage;unsigned signature;} shock;
static void plan_impacts(int slot,int owner,PanelPoint point,float radius){
    ImpactQueue *queue=wall_impulses+slot;
    queue->count=0;
    for(int id=1;id<THINGS_LIMIT;id++){
        Envelope b=city_blocks[id];
        struct Thing *t=things+id;
        if(id==owner || !b.levels || sites[id].type!=TT_BUILDING ||
           t->Type!=TT_BUILDING || t->SubType!=SubTT_BLD_STANDARD ||
           t->Health<=1 || (t->Flag&(TngF_Destroyed|TngF_Unkn00040000)))continue;
        float dx=SDL_clamp(point.x,b.x-b.rx,b.x+b.rx)-point.x;
        float dz=SDL_clamp(point.z,b.z-b.rz,b.z+b.rz)-point.z;
        float gap=hypotf(dx,dz);
        float dy=ground_height(point.x+dx,point.z+dz)-point.y;
        float range=hypotf(gap,dy);
        if(range>=radius || fabsf(dy)>230)continue;
        // End just outside the target facade so its own wall is not cover.
        if(gap>12 && sweep_piece(point,dx*(1-12/gap),dz*(1-12/gap),0,0,owner)<1){
            shock.stopped++;continue;
        }
        float strength=1-range/radius;
        int loss=lrintf(SDL_min(900.f,sites[id].peak*.14f)*strength*strength);
        if(loss<1)continue;
        int k=queue->count;
        while(k && queue->wall[k-1].range>range){
            if(k<IMPACT_TARGETS)queue->wall[k]=queue->wall[k-1];
            k--;
        }
        if(k>=IMPACT_TARGETS)continue;
        queue->wall[k]=(WallStrike){id,sites[id].key,loss,env_tick+SDL_max(1,(int)ceilf(range/IMPACT_SPEED)),range,
            {point.x+dx,point.y+dy+150,point.z+dz},wrecks[slot].hot && strength>.22f};
        if(queue->count<IMPACT_TARGETS)queue->count++;
    }
    shock.scheduled+=queue->count;
}
// A second collapse within 48 turns flexes the already damaged frontage.
// No recursive impulse and no damage to the last health point.
typedef struct {unsigned turn;int key;} WallStress;
static WallStress wall_stress[THINGS_LIMIT];
static void apply_impacts(void){
    for(int i=0;i<32;i++){
        ImpactQueue *q=wall_impulses+i;
        for(int k=q->count-1;k>=0;k--){
            WallStrike hit=q->wall[k];
            if(env_tick<hit.due)continue;
            q->wall[k]=q->wall[--q->count];
            struct Thing *t=things+hit.id;
            if(t->Type!=TT_BUILDING || t->SubType!=SubTT_BLD_STANDARD ||
               t->U.UObject.Object!=hit.key || t->Health<=1 ||
               (t->Flag&(TngF_Destroyed|TngF_Unkn00040000)))continue;
            WallStress *stress=wall_stress+hit.id;
            if(stress->turn && stress->key==hit.key && env_tick-stress->turn<=48 &&
               t->Health*4<=sites[hit.id].peak*3)
                hit.loss+=hit.loss/2;
            *stress=(WallStress){env_tick,hit.key};
            int loss=SDL_min(hit.loss,t->Health-1);
            t->Health-=loss;
            hit.loss=loss;remember_arrival(hit);
            shock.damage+=loss;shock.hits++;
            shock.signature^=mix_citizen(71u*hit.id+loss*19u+env_tick);
        }
    }
}
static const WallStrike *incoming_wall(int owner,int object){
    for(int i=arrival_count-1;i>=0;i--){
        const WallStrike *hit=&arrivals[i].strike;
        if(hit->id==owner && hit->key==object)return hit;
    }
    return NULL;
}
