// SPDX-License-Identifier: GPL-2.0-or-later
// Propagate from the nearest edges of neighbouring building footprints.
// Limit each structure to one ignition per lifetime and two generations.
static void building_fire(int id,int k,int depth){
    if(fire_links[id].start || !k)return;
    light_street(k,depth);
    if(!street[k].fire || env_tick-street[k].fire>=(unsigned)burn_time())return;
    fire_links[id].start=env_tick;
    fire_links[id].cell=k;
    fire_links[id].depth=depth;
    city_stats.links+=depth!=0;
}
static void spread_buildings(void){
    for(int id=1;id<THINGS_LIMIT;id++){
        if(!fire_links[id].start || env_tick-fire_links[id].start!=18 || fire_links[id].depth>=2)continue;
        Envelope a=city_blocks[id];
        if(!a.levels)continue;
        int sent=0,wet=env_weather==MWeathr_Rainy;
        for(int j=1;j<THINGS_LIMIT && sent<(wet?1:2);j++){
            Envelope b=city_blocks[j];
            if(!b.levels || sites[j].type!=TT_BUILDING || fire_links[j].start)continue;
            float dx=b.x-a.x,dz=b.z-a.z;
            float gapX=SDL_max(0.f,fabsf(dx)-a.rx-b.rx);
            float gapZ=SDL_max(0.f,fabsf(dz)-a.rz-b.rz);
            if(hypotf(gapX,gapZ)>(wet?170:400) || hypotf(dx,dz)<64)continue;
            float x=a.x+SDL_clamp(dx,-a.rx,a.rx),z=a.z+SDL_clamp(dz,-a.rz,a.rz);
            float ex=b.x-SDL_clamp(dx,-b.rx,b.rx),ez=b.z-SDL_clamp(dz,-b.rz,b.rz);
            int k=nearby_street(city_index(ex,ez));
            if(!k || abs(ground_height(x,z)-ground_height(ex,ez))>96)continue;
            if(sweep_piece((PanelPoint){x,0,z},ex-x,ez-z,0,0,id)<1)continue;
            building_fire(j,k,fire_links[id].depth+1);
            sent+=fire_links[j].start!=0;
        }
    }
}

// Native civilian AI owns the escape animation, direction and recovery.
extern TbBool person_is_basic_civilian(struct Thing *,TbBool);
extern void make_peep_flee(int,int,struct Thing *);
static void flee_from(int x,int z,int radius,int owner){
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        if(t->Type!=TT_PERSON || t->Health<=0 ||
           (t->Flag&(TngF_PlayerAgent|TngF_Destroyed|TngF_InVehicle|TngF_Persuaded|TngF_DangerFlee)) ||
           (t->Flag2&(TgF2_IgnoreEnemies|TgF2_ExistsOffMap|TgF2_KnockedOut)) || t->U.UPerson.OnFace)continue;
        int dx=(t->X>>8)-x,dz=(t->Z>>8)-z;
        if(hypotf(dx,dz)>radius || !person_is_basic_civilian(t,1) ||
           abs((t->Y>>5)-ground_height(x,z))>150 ||
           sweep_piece((PanelPoint){x,0,z},dx,dz,0,0,owner)<1)continue;
        make_peep_flee(dx||dz?dx:1,dz,t);
        hazard.fled+=!!(t->Flag&TngF_DangerFlee);
    }
}
static void heat_structure(int id){
    FireLink *f=fire_links+id;
    struct Thing *t=things+id;
    int n=city_blocks[id].levels;
    if(!f->start || !n || t->SubType!=SubTT_BLD_STANDARD ||
       t->Health<=0 || (t->Flag&(TngF_Destroyed|TngF_Unkn00040000)))return;
    Street *s=street+f->cell;
    if(!s->fire || env_tick-s->fire>=(unsigned)burn_time())return;
    // Fire climbs one storey every eight turns. Only weakened buildings
    // can fail, and the original process_building handles the actual collapse.
    for(int l=0;l<n;l++)if(env_tick-f->start>=(unsigned)(8*l))f->heat[l]++;
    if(f->heat[0]>=56 && f->heat[1]>=48 && t->Health*100<=sites[id].peak*55){
        t->Flag|=TngF_Unkn00040000;
        hazard.failed++;
    }
}
static void heat_car(int id){
    struct Thing *t=things+id;
    int k=sites[id].site;
    if(!k || t->SubType!=SubTT_VEH_GROUND || t->Health<=0 ||
       (t->Flag&TngF_Destroyed) || !street[k].fire || env_tick-street[k].fire>=(unsigned)burn_time() ||
       (t->Flag2&TgF2_ExistsOffMap) || t->Health*100>sites[id].peak*(street[k].embers?55:27) || abs((t->Y>>5)-ground_height(t->X>>8,t->Z>>8))>146){
        fuel[id].start=0;return;
    }
    int uid=t->U.UVehicle.UniqueID;
    if(!fuel[id].start || fuel[id].uid!=uid){
        fuel[id].start=env_tick;fuel[id].uid=uid;
    }
    unsigned elapsed=env_tick-fuel[id].start;
    if(street[k].embers && elapsed && elapsed%5==0 && t->Health>1){
        int loss=SDL_min(t->Health-1,SDL_clamp(sites[id].peak/20,1,100));
        vehicle_hit_by_bullet(t,2*loss,0,-16,0,t,DMG_NULL);
        fallout.heated+=loss;
    }
    if(elapsed<24 || t->Health>16383 || t->Health*100>sites[id].peak*27)return;
    fuel[id].start=0;
    int x=t->X>>8,z=t->Z>>8;
    vehicle_hit_by_bullet(t,2*t->Health,0,-64,0,t,DMG_NULL);
    street[k].burst=env_tick;
    hazard.exploded++;
    flee_from(x,z,850,id);
}
