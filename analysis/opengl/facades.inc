// SPDX-License-Identifier: GPL-2.0-or-later
// Indexed by the building's Thing slot. Health is sampled before culling.
typedef struct {int x,y,z;} HitPoint;
typedef struct {int object,x,z,peak,hp;unsigned hits;HitPoint marks[4];} WallState;
static unsigned generation[THINGS_LIMIT];
static Uint32 last_loss[THINGS_LIMIT];
static WallState walls[THINGS_LIMIT];
static Uint16 owner_of[65536];
static float wall_depth,wall_damage,wall_seed;

// Associate only native sparks or bursts from the current or previous turn.
// Keep the nearest four recent contact positions in map coordinates.
static HitPoint impact_site(WallState *s,int y,int radius){
    HitPoint site={s->x,y,s->z};
    float limit=SDL_clamp(radius+192,384,2048);
    float best=limit*limit;
    int found=0;
    for(int k=0;k<64;k++){
        Pulse e=pulses[k];
        if(!e.life || e.id>=0 || render_anim_turn-e.birth>512 ||
           (e.kind!=STRIKE_FX && e.kind!=BURST_FX))continue;
        float dx=e.x-s->x,dz=e.z-s->z,d2=dx*dx+dz*dz;
        if(d2>=best)continue;
        best=d2;site=(HitPoint){e.x,e.y,e.z};found=1;
    }
    if(found)s->marks[s->hits++%4]=site;
    return site;
}

static float panel_exposure(WallState *s,int obj,int face,int corners){
    if(!s->hits && !(wall_test && frames>=160))return 1.f;
    struct SingleObject *o=game_objects+obj;
    int lo[3]={100000,100000,100000},hi[3]={-100000,-100000,-100000};
    for(int k=0;k<corners;k++){
        int i=corners==3?game_object_faces3[face].PointNo[k]:game_object_faces4[face].PointNo[k];
        if(i<0 || i>=next_object_point)return 1.f;
        struct SinglePoint *v=game_object_points+i;
        int pos[]={v->X+o->MapX,v->Y+o->OffsetY,v->Z+o->MapZ};
        for(int j=0;j<3;j++){lo[j]=SDL_min(lo[j],pos[j]);hi[j]=SDL_max(hi[j],pos[j]);}
    }
    // Hidden check uses the first visible face as a stationary contact.
    static HitPoint probe;
    if(wall_test && frames>=160){
        if(wall_count==1)probe=(HitPoint){(hi[0]+lo[0])/2,(hi[1]+lo[1])/2,(hi[2]+lo[2])/2};
        s->marks[0]=probe;s->hits=1;
    }
    float best=1.e10f;
    for(unsigned k=0;k<SDL_min(4u,s->hits);k++){
        HitPoint h=s->marks[k];
        int pos[]={h.x,h.y,h.z};
        float d2=0;
        for(int j=0;j<3;j++){
            float delta=pos[j]-SDL_clamp(pos[j],lo[j],hi[j]);
            d2+=delta*delta;
        }
        best=SDL_min(best,d2);
    }
    if(best<256*256)wall_near++;else wall_far++;
    return .14f+.86f*expf(-best/(320.f*320.f));
}

static void wing_damage(int,struct Thing *,int,int,HitPoint);
static void bind_arrivals(void);
static void scan_facades(void){
    scan_fronts();
    header_count=0;
    strut_count=0;
    hanging_count=0;
    vent_count=0;
    memset(&interiors,0,sizeof interiors);
    wall_count=wall_hits=wall_glass=wall_near=wall_far=0;
    if(!fx_active || !things)return;
    if(render_anim_turn<fx_time || optic_map!=current_map || optic_mission!=ingame.CurrentMission){memset(glazed,0,sizeof glazed);reset_panels();}
    memset(owner_of,0,next_object*sizeof(*owner_of));
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        WallState *s=walls+id;
        if(t->Type!=TT_BUILDING || (t->Flag&TngF_Destroyed)){
            if(t->Type!=TT_UNKN55 && !(t->Flag&TngF_Destroyed))wings[id]=(Wing){0};
            s->peak=0;glazed[id]=0;continue;
        }
        int first=t->U.UObject.Object,last=first+t->U.UObject.NumbObjects;
        if(first<0 || first>=next_object || last>next_object)continue;
        for(int j=first;j<last;j++)owner_of[j]=id;
        int x=t->X>>8,z=t->Z>>8,h=t->Health;
        // Only the hidden test feeds synthetic readings into the renderer.
        if(breach_test==3 && id==75)h=frames<194?1000:500;
        if(panel_test && id==75)h=frames<70?1000:chain_test?90:frames<112?580:frames<170?330:90;
        if(!s->peak || s->object!=first || s->x!=x || s->z!=z || render_anim_turn<fx_time)
        {
            if(!city_allowed())wings[id]=(Wing){0};
            outlines[id]=measure_block(t);
            generation[id]++;last_loss[id]=0;clear_impacts(id);
            *s=(WallState){.object=first,.x=x,.z=z,.peak=SDL_max(1,h),.hp=h};
            glazed[id]=0;
        }
        if(h>=s->peak){if(s->hp<s->peak){generation[id]++;clear_impacts(id);}s->hits=0;}
        if(h<s->hp && s->hp>0){
            last_loss[id]=render_anim_turn;
            const WallStrike *incoming=incoming_wall(id,first);
            HitPoint hit=incoming?(HitPoint){incoming->point.x,incoming->point.y,incoming->point.z}:
                impact_site(s,(t->Y>>8)+128,t->Radius);
            if(!city_allowed() && !panel_test && !breach_test)wing_damage(id,t,h,s->peak,hit);
            emit_pulse(STRIKE_FX,id,hit.x,hit.y,hit.z,10,1);
            if(glazed[id])emit_pulse(GLASS_FX,id,hit.x,hit.y,hit.z,21,5);
        }
        s->hp=h;s->peak=SDL_max(s->peak,h);
    }
    bind_arrivals();
}
static void select_wall(int obj,int bucket,int face,int corners){
    wall_owner=0;wall_depth=wall_damage=wall_seed=0;
    if(!fx_active || obj<0 || obj>=next_object)return;
    wall_depth=SDL_clamp(128+(bucket-BUCKET_MID)/48,2,255);
    int id=owner_of[obj];
    if(!id)return;
    WallState s=walls[id];
    wall_owner=id;wall_count++;
    wall_seed=(mix_citizen(31u*face+id)&255)/255.f;
    if(s.peak>0 && s.hp>=0)wall_damage=SDL_clamp((s.peak-s.hp)/(float)s.peak,0.f,1.f);
    if(wall_test)wall_damage=wall_test/255.f;
    // Keep the five controlled comparisons on the same broad London panel.
    if(surface_test && (id!=75 || face!=3125 || corners!=4))wall_damage=0;
    if(wall_damage>0){
        wall_damage*=panel_exposure(&s,obj,face,corners);
        wall_hits++;
    }
}

