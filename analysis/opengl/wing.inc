// SPDX-License-Identifier: GPL-2.0-or-later
// One damaged quarter per building. Health changes arm the event, never visibility.
static struct {int panels,rooms,standing,removed;} wing_stats;
static void wing_damage(int id,struct Thing *t,int hp,int peak,HitPoint hit){
    Wing *w=wings+id;
    Envelope b=outlines[id];
    if(w->body.solo){damage_contents(w,hp,peak);return;}
    if(peak<=0 || hp<0 || hp*100>peak*60 || b.levels<2 ||
       b.rx<130 || b.rz<130 || t->SubType!=SubTT_BLD_STANDARD)return;
    int first=t->U.UObject.Object,end=first+t->U.UObject.NumbObjects;
    int faces=0;
    for(int i=first;i<end;i++)faces+=game_objects[i].NumbFaces+game_objects[i].NumbFaces4;
    if(!faces || faces>1100)return;
    unsigned seed=mix_citizen(739u*id+first);
    if(w->aim && render_anim_turn-w->aim<=1024){
        hit.x=w->ax;hit.z=w->az;
    }
    int j=(fabsf(hit.x-b.x)<32?seed&1:hit.x>b.x) |
          (fabsf(hit.z-b.z)<32?seed&2:2*(hit.z>b.z));

    w->object=first;w->start=render_anim_turn;
    w->body=(Ruin){.box=b,.seed=seed,.solo=j+1};
    if(city_allowed())w->body.fire.born=env_tick;
    plan_floors(&w->body,j,NULL);
    damage_contents(w,hp,peak);
}
static void room_new_site(int id){wings[id]=(Wing){0};}
static void room_site_hit(int id,int h,int peak){
    struct Thing *t=things+id;
    outlines[id]=city_blocks[id];
    const WallStrike *incoming=incoming_wall(id,t->U.UObject.Object);
    HitPoint hit={t->X>>8,0,t->Z>>8};
    // A direct heavy hit on an otherwise standing building can shed
    // material before it loses an entire wing. Health was already applied.
    Wing *w=wings+id;
    int loss=sites[id].hp-h;
    if(!incoming && w->aim && render_anim_turn-w->aim<=1024 && loss>=60 &&
       h*100>peak*60 && t->SubType==SubTT_BLD_STANDARD && !w->body.solo){
        Envelope b=city_blocks[id];
        float dx=w->ax-b.x,dz=w->az-b.z;
        float scale=SDL_max(fabsf(dx)/SDL_max(1.f,b.rx),fabsf(dz)/SDL_max(1.f,b.rz));
        if(scale>0 && b.levels){
            float x=b.x+dx/scale,z=b.z+dz/scale;
            remember_arrival((WallStrike){.id=id,.key=t->U.UObject.Object,.loss=loss,
                .point={x,ground_height(x,z)+150,z},.hot=w->thermal});
            w->aim=0;
        }
    }
    if(incoming){
        PanelPoint p=incoming->point;
        hit=(HitPoint){p.x,p.y,p.z};
        wings[id].aim=0;
    }
    wing_damage(id,t,h,peak,hit);
}
// Use the shot direction from the native damage path, including off camera.
extern int __real_building_hit_by_bullet(struct Thing *,short,int,int,int,struct Thing *,ushort);
int __wrap_building_hit_by_bullet(struct Thing *t,short hp,int vx,int vy,int vz,struct Thing *attacker,ushort type){
    int id=t->ThingOffset;
    if(fx_active && id>0 && id<THINGS_LIMIT && hp>1 && (vx || vz || attacker)){
        Wing *w=wings+id;
        w->aim=render_anim_turn;
        w->thermal=type==DMG_LASER || type==DMG_BEAM;
        w->ax=attacker?attacker->X>>8:(t->X>>8)-vx;
        w->az=attacker?attacker->Z>>8:(t->Z>>8)-vz;
    }
    return __real_building_hit_by_bullet(t,hp,vx,vy,vz,attacker,type);
}
static void wing_fixture(struct Thing *t){
    int j=atoi(getenv("SWFX_WING_TEST"))&3;
    if(frames==278){
        int hp=t->Health;
        __wrap_building_hit_by_bullet(t,1800,j&1?-1024:1024,0,j&2?-1024:1024,NULL,DMG_NULL);
        fprintf(stderr,"GL roomHit before=%d after=%d\n",hp,t->Health);
        return;
    }
    int before=t->Health;
    __wrap_building_hit_by_bullet(t,before*86/100,j&1?-1024:1024,0,j&2?-1024:1024,NULL,DMG_NULL);
    fprintf(stderr,"GL wingSource type=%d before=%d after=%d sector=%d\n",t->SubType,before,t->Health,j+1);
}
extern short __real_draw_object(int,int,int,struct SingleObject *);
short __wrap_draw_object(int x,int y,int z,struct SingleObject *o){
    if(wing_parent>0 && wing_parent<THINGS_LIMIT && game_perspective!=ProjM_IsomNoBuildng){
        Wing *w=wings+wing_parent;
        if(w->body.solo && w->object==things[wing_parent].U.UObject.Object){
            w->visible=1;
            return 0;
        }
    }
    return __real_draw_object(x,y,z,o);
}
// Convert the native textured model into the same representation used after
// total failure. Keep the original atlas corners on subdivided quads.
static void wing_object(const Wing *w,const struct SingleObject *o,float age,float base){
    for(int n=3;n<=4;n++){
        int first=n==3?o->StartFace:o->StartFace4;
        int end=first+(n==3?o->NumbFaces:o->NumbFaces4);
        if(end>(n==3?next_object_face3:next_object_face4))continue;
        for(int k=first;k<end;k++){
            struct ExplodeFace f={.Type=n==3?EXPL_FACE_TRI_ABS:EXPL_FACE_QUAD_ABS};
            const short *ids;
            if(n==3){
                struct SingleObjectFace3 *a=game_object_faces3+k;
                ids=a->PointNo;f.Texture=a->Texture;f.Flags=a->Flags;f.Col=a->ExCol;
            }else{
                struct SingleObjectFace4 *a=game_object_faces4+k;
                ids=a->PointNo;f.Texture=a->Texture;f.Flags=a->Flags;f.Col=a->ExCol;
            }
            short pos[12]={0};
            int i=0;
            for(;i<n;i++){
                if(ids[i]<0 || ids[i]>=next_object_point)break;
                struct SinglePoint v=game_object_points[ids[i]];
                pos[i*3]=v.X+o->MapX;pos[i*3+1]=v.Y+o->OffsetY;pos[i*3+2]=v.Z+o->MapZ;
            }
            if(i!=n)continue;
            memcpy(&f.X0,pos,sizeof pos);
            skin_face(&w->body,age,base,&f,mix_citizen(w->body.seed+n*65536+k));
        }
    }
}
#include "room_fittings.inc"
#include "room_city.inc"
#include "spill_boxes.inc"
// Indexed cutaway atlas. Four different rooms, with structural ribs, cable
// loops, emergency lights and broken floor edges. Generated once per palette.
static void room_texture(void){
    static SDL_Palette *last;
    static Uint32 version;
    SDL_Palette *pal=indexed->format->palette;
    if(last==pal && version==pal->version)return;
    last=pal;version=pal->version;room_ready=1;
    const unsigned rgb[]={0x080a12,0x151827,0x282e40,0x414958,0x697586,0x939895,
                          0x39211c,0x9a4422,0xf98b32,0xffdb83,0x396076,0x83dcdf};
    Uint8 ramp[12];
    for(int i=0;i<12;i++)ramp[i]=SDL_MapRGB(indexed->format,rgb[i]>>16,rgb[i]>>8,rgb[i]);
    for(int y=0;y<256;y++)for(int x=0;x<256;x++){
        int row=y/64,v=y%64,u=x%64;
        unsigned s=mix_citizen(y*256+x);
        int color=1+(v>47)+(s%19==0);
        if(u>9 && u<49 && v>16 && v<45)color=u%12<2?0:2;
        if(v>22 && v<42 && u>34 && u<48)color=(v%4==0)?3:0;
        if(v==26 && u>36 && u<43)color=row%2?7:10;
        if(v<9 || v>55)color=v==56?5:(v%5==0?3:2);
        if(u<5 || u>61)color=u==1?4:1;
        if((u==17 || u==21) && v>10 && v<53)color=u==17?4:3;
        if((v==10 || v==11) && u>26 && u<48)color=0;
        if(v==13+(int)(9*sinf(.098f*u)) && u<31)color=0;
        if(v>46 && v<55 && u>25 && u<54)color=(v==47)?4:1;
        if(v>38 && v<47 && u>27 && u<36)color=row==2?7:10;
        if(v>53 && s%12==0)color=0;
        // Lift doors, lockers, or an exposed service chase.
        if(row==1 && u>=10 && u<=48 && v>=15 && v<55){
            color=(u==29 || u==30 || v<18)?0:(u==12 || u==31)?4:2;
            if(v>22 && v<30 && (u-14)%19<11 && u>14)color=1;
        }
        if(row==2 && u>5 && u<58 && v>14 && v<54){
            color=(u%13<2 || v%19<2)?0:2;
            if(v%19==6 && u%13>4 && u%13<10)color=4;
            if(v%19==9 && u%13==9)color=7;
        }
        if(row==3 && v>9 && v<53 && u>5 && u<58){
            color=u%17<2?3:0;
            if(v==22+(int)(9*sinf(u*.066f)))color=7;
            if(v==22+(int)(17*sinf(u*.066f)))color=3;
            if(u>33 && u<47 && v>31)color=v%3?2:1;
        }
        if(x>=64)color=x>=192?(v%3?7:4):x>=128?(s%7?2:1):(s%5?4:3);
        if(x>=64 && x<192 && y>=128 && y<192)color=fitting_pixel((x-64)/32+4*((y-128)/32),x%32,y%32,s);
        room_page[y*256+x]=ramp[color];
    }
}
// Broken slab lip, a dark cross section and a pair of projecting rods.
static void wing_edge(SkinPoint *v,float nx,float nz,unsigned seed,float base,float light){
    struct ExplodeFace f={.Flags=5};
    SkinPoint top[4],edge[4];
    for(int i=0;i<4;i++){
        float length=36+((seed>>(7*(i&1)))&95);
        top[i]=v[2+(i&1)];
        top[i].u=64+60*(i&1);top[i].v=i<2?1:30;
        if(i>=2){
            top[i].x+=nx*length;top[i].z+=nz*length;
            top[i].y-=length*.18f;
        }
    }
    for(int i=0;i<4;i++){
        edge[i]=top[2+(i&1)];
        edge[i].u+=64;edge[i].y-=i<2?0:22;
    }
    skin_project(top,4,-1,&f,(PanelPoint){0},0,0,0,0,0,0,0,light,base);
    skin_project(edge,4,-1,&f,(PanelPoint){0},0,0,0,0,0,0,0,light,base);
    if(seed&2)return;
    for(int k=0;k<2;k++){
        SkinPoint iron[4];
        float reach=44+((seed>>(k*4))&31);
        for(int i=0;i<4;i++){
            iron[i]=skin_mix(edge[0],edge[1],.25f+k*.33f+.03f*(i&1));
            iron[i].u=192+(i&1)*10;
            iron[i].y-=i<2?7:17+k*22;
            if(i>=2){iron[i].x+=nx*reach;iron[i].z+=nz*reach;}
        }
        skin_project(iron,4,-1,&f,(PanelPoint){0},0,0,0,0,0,0,0,light+10,base);
    }
}
static void wing_rooms(const Wing *w,float age,float base,const Ruin *final,float elapsed){
    if(!room_ready)return;
    Envelope b=w->body.box;
    int j=w->body.solo-1;
    float h=b.height/b.levels;
    struct ExplodeFace f={.Flags=5};
    for(int l=0;l<b.levels;l++){
        float reveal=ease_break((age-w->body.release[l][j]-8)/16);
        if(!reveal)continue;
        for(int side=0;side<2;side++){
            float fall=final?floor_progress(final,elapsed,l,j^(side?1:2)):0;
            if(fall>=1)continue;
            float dx=side?0:(j&1?1:-1)*b.rx,dz=side?(j&2?1:-1)*b.rz:0;
            for(int k=0;k<3;k++){
                int index=l*6+side*3+k;
                unsigned seed=room_seed(w->body.seed,l,side,k);
                SkinPoint v[4];
                for(int i=0;i<4;i++){
                    float a=(k+(i&1))/3.f;
                    float sag=(1-a)*(1-a)*SDL_min(64.f,(l+(i<2))*h*.055f);
                    int deck=index+(i<2?6:0);
                    float drop=deck<6*b.levels?deck_drop(&w->body,deck,i&1):0;
                    v[i]=(SkinPoint){b.x+a*dx,base+((l+(i<2)-drop)*h-sag)*(1-fall*fall),b.z+a*dz,
                        ((i&1)^((seed>>4)&1))*63.f,((seed>>12)%4)*64.f+(i>>1)*63.f};
                }
                if(final && final->angle){
                    float angle=lean_at(final,elapsed+34)*(1-fall*fall);
                    for(int i=0;i<4;i++){
                        PanelPoint q=tipped((PanelPoint){v[i].x-b.x,v[i].y-base,v[i].z-b.z},final->lean,angle);
                        v[i].x=b.x+q.x;v[i].z=b.z+q.z;v[i].y=base+SDL_max(0.f,q.y);
                    }
                }
                Fault fault=room_fault(age,w->body.damage[index],seed);
                if(w->body.fire.lit[index]){
                    float time=env_tick-w->body.fire.lit[index];
                    fault.heat=ease_break(time/5)*(1-ease_break((time-64)/34));
                    if(fault.kind==3)fault.steam*=1-ease_break(time/10);
                }
                fault.empty=w->body.fire.ejected[index];
                float light=8+(7+(seed%12)+10*fault.light)*reveal+
                            12*fault.heat+19*fault.arc;
                skin_project(v,4,-1,&f,(PanelPoint){0},0,0,0,0,0,0,0,light,base);
                if(l>0)wing_edge(v,side?(j&1?1:-1):0,side?0:(j&2?1:-1),seed,base,light);
                RoomPlane plane={v,side?(j&1?1:-1):0,side?0:(j&2?1:-1),base,light};
                const RoomFire *s=&w->body.fire;
                if(s->stress[index]){
                    deck_beam(plane,s->stress[index]/(float)deck_limit(&w->body,index),fall);
                    unsigned age=env_tick-s->failed[index];
                    if(s->failed[index] && age<DECK_IMPACT+15 && deck_count<48){
                        SkinPoint p=room_point(plane,.5f,0,72);
                        deck_dust[deck_count++]=(DeckDust){{p.x,p.y,p.z},age,seed};
                    }
                }
                // Do not stretch furniture to the full height of an open shaft.
                for(int m=0;m<2;m++)
                    v[m].y=SDL_min(v[m].y,v[m+2].y+h*(1-fall*fall));
                room_fittings(plane,fault,seed,fall,index);
                wing_stats.rooms++;
            }
        }
    }
}
static void wing_draw(void){
    deck_count=0;
    draw_flights();
    spill_furniture();
    memset(&room_stats,0,sizeof room_stats);
    memset(&wing_stats,0,sizeof wing_stats);
    for(int i=1;i<THINGS_LIMIT;i++){
        Wing *w=wings+i;
        if(!w->visible)continue;
        w->visible=0;
        if(!w->body.solo || things[i].Type!=TT_BUILDING || (things[i].Flag&TngF_Destroyed))continue;
        float age=room_age(w);
        float base=ground_height(w->body.box.x,w->body.box.z);
        int before=skin_stats.count;
        int end=w->object+things[i].U.UObject.NumbObjects;
        if(end>next_object)continue;
        for(int k=w->object;k<end;k++)wing_object(w,game_objects+k,age,base);
        wing_stats.panels+=skin_stats.count-before;
        wing_rooms(w,age,base,NULL,0);
        wing_stats.standing++;
    }
    for(int i=0;i<32;i++){
        const Ruin *r=ruins+i;
        if(!heaps[i].life || !r->missing || fabsf(r->box.x-engn_xc)>9500 || fabsf(r->box.z-engn_zc)>9500)continue;
        float elapsed=collapse_age(render_anim_turn,heaps[i].birth);
        if(elapsed>130)continue;
        Wing old={.body={.box=r->box,.seed=r->prior_seed,.solo=r->missing}};
        plan_floors(&old.body,old.body.solo-1,NULL);
        old.body.fire=r->fire;
        memcpy(old.body.damage,r->damage,sizeof r->damage);
        old.start=r->prior;
        wing_rooms(&old,room_age(&old),
                   ground_height(r->box.x,r->box.z),r,elapsed);
    }
}
static void wing_slabs(int *count){
    for(int i=1;i<THINGS_LIMIT && *count<168;i++){
        Wing *w=wings+i;
        if(!w->body.solo || things[i].Type!=TT_BUILDING || (things[i].Flag&TngF_Destroyed))continue;
        Envelope b=w->body.box;
        if(fabsf(b.x-engn_xc)>9500 || fabsf(b.z-engn_zc)>9500)continue;
        float age=room_age(w)-18;
        ruin_mesh(&w->body,age,count);
        ruin_clouds(&w->body,age);
    }
    for(int i=0;i<32 && *count<168;i++){
        const Ruin *r=ruins+i;
        if(!heaps[i].life || !r->missing || fabsf(r->box.x-engn_xc)>9500 || fabsf(r->box.z-engn_zc)>9500)continue;
        Ruin old={.box=r->box,.seed=r->prior_seed,.solo=r->missing};
        plan_floors(&old,old.solo-1,NULL);
        ruin_mesh(&old,(render_anim_turn-r->prior)/256.f*1.35f-18,count);
        wing_stats.removed=old.solo;
    }
}
static void wing_report(void){
    room_city_report();
    fprintf(stderr,"GL fittings frame=%d rooms=%d broken=%d lit=%d fires=%d leaks=%d arcs=%d particles=%d state=%08x\n",
            frames,room_stats.count,room_stats.broken,room_stats.lit,room_stats.fires,room_stats.leaks,
            room_stats.arcs,room_stats.particles,room_stats.signature);
    fprintf(stderr,"GL wing frame=%d part=%d panels=%d rooms=%d standing=%d inherited=%d\n",
        frames,wings[75].body.solo,wing_stats.panels,wing_stats.rooms,wing_stats.standing,wing_stats.removed);
}
