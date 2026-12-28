// SPDX-License-Identifier: GPL-2.0-or-later
// Keep the extent before the native engine swaps out the object. Model
// points describe an envelope, not an architectural list of storeys.

static Envelope outlines[THINGS_LIMIT];
typedef struct {
    unsigned born,lit[36];
    unsigned failed[36];
    Uint8 stress[36],load[36];
    Uint8 depth[36],spent[36],ejected[36];
} RoomFire;
typedef struct {
    Envelope box;
    PanelPoint lean;
    float angle;
    float reach[6][4],release[6][4];
    Uint32 seed;
    int missing,solo;
    Uint32 prior;
    unsigned prior_seed;
    float damage[36];
    RoomFire fire;
} Ruin;
static Ruin ruins[32];
typedef struct {
    Ruin body;
    int object,visible,ax,az,thermal;
    Uint32 start,aim;
} Wing;
#include "room_damage.inc"
static Wing wings[THINGS_LIMIT];
static void clear_flights(void);
static void wing_clear(void){clear_flights();memset(wings,0,sizeof wings);}
static void wing_slabs(int *count);
static int wing_part(const Ruin *r,int j){
    return (!r->solo || r->solo==j+1) && r->missing!=j+1;
}
static struct {int levels,started,landed,split,flying,clouds,blocked;Uint32 anchor;} ruin_stats;
static Envelope measure_block(struct Thing *t){
    int first=t->U.UObject.Object,end=first+t->U.UObject.NumbObjects;
    if(!game_objects || !game_object_points || first<0 || end>next_object)return (Envelope){0};
    float left=1e6f,right=-1e6f,nearZ=1e6f,farZ=-1e6f,low=1e6f,high=-1e6f;
    for(int i=first;i<end;i++){
        struct SingleObject *o=game_objects+i;
        for(int j=o->StartPoint;j<=o->EndPoint && j<next_object_point;j++){
            struct SinglePoint v=game_object_points[j];
            float x=o->MapX+v.X,z=o->MapZ+v.Z,y=o->OffsetY+v.Y;
            left=SDL_min(left,x);right=SDL_max(right,x);
            nearZ=SDL_min(nearZ,z);farZ=SDL_max(farZ,z);
            low=SDL_min(low,y);high=SDL_max(high,y);
        }
    }
    if(high-low<190 || right-left<128 || farZ-nearZ<128)return (Envelope){0};
    float h=SDL_min(1800.f,high-low);
    return (Envelope){(left+right)*.5f,(nearZ+farZ)*.5f,
        SDL_min(690.f,(right-left)*.5f),SDL_min(690.f,(farZ-nearZ)*.5f),
        h,SDL_clamp((int)ceilf(h/230.f),2,6)};
}
// A failed corner sheds its load into the two adjacent bays before the
// opposite corner lets go. Each vertical stack fails from the bottom up.
static void plan_floors(Ruin *r,int corner,const unsigned char *heat){
    int axis=(r->seed&1)?1:2;
    for(int j=0;j<4;j++){
        int delta=j^corner;
        float start=!delta?0:delta==axis?13:delta==3?38:23;
        for(int l=0;l<r->box.levels;l++){
            unsigned noise=mix_citizen(r->seed+31*l+j);
            float weakened=heat?SDL_min(1.f,heat[l]/36.f):0;
            r->release[l][j]=start;
            start+=10+(noise&3)-5*weakened;
        }
    }
}
static float floor_progress(const Ruin *r,float age,int l,int j){
    return SDL_clamp((age-r->release[l][j])/(13.f+l),0.f,1.f);
}
static float floor_landing(const Ruin *r,int l,int j){
    return r->release[l][j]+13+l;
}
// Wait for the native facade animation to uncover the interior.
static float collapse_age(Uint32 now,Uint32 start){
    return (now-start)/256.f-34.f;
}
static float eject_progress(float t){
    return t>=1.f?1.f:SDL_max(0.f,(t-.28f)/.72f);
}
static PanelPoint side_vector(int side){
    static const PanelPoint dir[]={{-1,0,0},{0,0,-1},{0,0,1},{1,0,0}};
    return dir[side];
}
// Every ejection starts on the outer edge of the failing quadrant.
static float edge_offset(unsigned seed){
    return .16f+(seed&255)*(.64f/255);
}
#include "topple.inc"
static PanelPoint ruin_piece(const Ruin *,int,int,float);
static void start_ruin(int i,Pulse e){
    Ruin *r=ruins+i;
    ground_fronts[i]=(Front){0};
    *r=(Ruin){.seed=e.seed};
    if(e.id<=0 || e.id>=THINGS_LIMIT)return;
    Envelope b=outlines[e.id];
    if(!b.levels)return;
    r->box=b;
    Wing *wing=wings+e.id;
    if(wing->body.solo){
        r->missing=wing->body.solo;
        r->prior=wing->start;
        r->prior_seed=wing->body.seed;
        r->fire=wing->body.fire;
        memcpy(r->damage,wing->body.damage,sizeof r->damage);
        *wing=(Wing){0};
    }
    int simulated=city_allowed();
    int x=e.x,z=e.z;
    if(simulated && fire_links[e.id].start){
        int k=fire_links[e.id].cell;
        x=(k%128)*256+128;z=(k/128)*256+128;
    }
    if(origin[e.id].valid){
        x=origin[e.id].x;z=origin[e.id].z;
        origin[e.id].valid=0;
    }
    int corner=(fabsf(x-b.x)<32?(e.seed&1):x>b.x) |
               (fabsf(z-b.z)<32?(e.seed&2):2*(z>b.z));
    plan_topple(r,corner,simulated?fire_links[e.id].heat:NULL);
    for(int l=0;l<b.levels;l++)for(int j=0;j<4;j++){
        PanelPoint d=side_vector(j);
        unsigned seed=mix_citizen(e.seed+31*l+j);
        float offset=edge_offset(seed);
        PanelPoint p={b.x+b.rx*(d.x*.78f-d.z*offset),0,b.z+b.rz*(d.z*.78f+d.x*offset)};
        d=throw_axis(r,l,j);
        float dist=throw_run(r,l,j,seed);
        r->reach[l][j]=dist*sweep_piece(p,d.x*dist,d.z*dist,-32*d.z,32*d.x,e.id);
    }
    for(int j=0;j<4;j++)if(wing_part(r,j) && r->release[0][j]==0){
        PanelPoint pos=ruin_piece(r,0,j,1);
        pos.y=ground_height(pos.x,pos.z);
        unsigned delay=34+(unsigned)ceilf(floor_landing(r,0,j));
        ground_fronts[i]=(Front){.site=pos,.seed=e.seed,.birth=e.birth+delay*256,
            .speed=IMPACT_SPEED,.radius=impact_radius(b.levels)};
        trace_front(ground_fronts+i,e.id);
        break;
    }
}
// World-space endpoint shared by the collision and display passes.
static PanelPoint ruin_piece(const Ruin *r,int l,int j,float fraction){
    Envelope b=r->box;
    unsigned s=mix_citizen(r->seed+31*l+j);
    float offset=edge_offset(s);
    PanelPoint d=side_vector(j);
    PanelPoint travel=throw_axis(r,l,j);
    float reach=r->reach[l][j]*fraction;
    return (PanelPoint){b.x+b.rx*(d.x*.78f-d.z*offset)+travel.x*reach,0,
                        b.z+b.rz*(d.z*.78f+d.x*offset)+travel.z*reach};
}
static void city_collapse(int id){
    if(!city_blocks[id].levels)return;
    struct Thing *t=things+id;
    outlines[id]=city_blocks[id];
    int slot=heap_cursor%32;
    int before=heap_cursor;
    emit_pulse(RUBBLE_FX,id,t->X>>8,t->Y>>8,t->Z>>8,48,30);
    if(heap_cursor==before)return;
    const Ruin *r=ruins+slot;
    Wreck *w=wrecks+slot;
    if(!w->count)city_stats.groups++;
    *w=(Wreck){.born=env_tick,.owner=id,.levels=r->box.levels};
    for(int k=0;k<6*r->box.levels;k++)
        if(r->fire.lit[k] && env_tick-r->fire.lit[k]<98)w->hot=1;
    if(fire_links[id].start && street_burning(fire_links[id].cell))w->hot=1;
    for(int l=0;l<r->box.levels;l++)for(int j=0;j<4;j++){
        if(!wing_part(r,j))continue;
        PanelPoint p=ruin_piece(r,l,j,1);
        unsigned due=34+(unsigned)ceilf(floor_landing(r,l,j));
        if(!w->first || due<w->first)w->first=due;
        w->chip[w->count++]=(Landing){p.x,p.z,ground_height(p.x,p.z),due};
    }
}
static void ruin_mesh(const Ruin *r,float age,int *count){
    Envelope b=r->box;
    if(age<0)return;
    float base=ground_height(b.x,b.z);
    if(!r->solo)ruin_stats.levels+=b.levels;
    if(!r->solo)floor_patch(DUST,b.x,b.z,b.rx+165,0,0,b.rz+165,.78f*ease_break(age/22));
    if(!r->solo)floor_patch(CONTACT,b.x,b.z,b.rx,0,0,b.rz,.89f*ease_break(age/13));
    PanelPoint support[4];
    for(int j=0;j<4;j++)support[j]=(PanelPoint){b.x+(j&1?1:-1)*.80f*b.rx,base,b.z+(j&2?1:-1)*.80f*b.rz};
    for(int l=0;l<b.levels;l++){
        int started=0,landed=0;
        for(int j=0;j<4;j++){
            if(!wing_part(r,j)){landed++;continue;}
            started|=age>=r->release[l][j];
            landed+=age>=floor_landing(r,l,j);
        }
        if(!r->solo){
            ruin_stats.started+=started;
            ruin_stats.landed+=landed==4;
            ruin_stats.split+=started && landed<4 && landed>0;
        }
        float top=base+(l+1)*b.height/b.levels;
        for(int j=0;j<4 && *count+2<=192;j++){
            if(!wing_part(r,j))continue;
            unsigned s=mix_citizen(r->seed+31*l+j);
            float offset=((int)(s&255)-128)/165.f;
            float t=floor_progress(r,age,l,j),fall=t*t;
            float arc=sinf(3.14159265f*t);
            float tilt=offset*(.65f*arc+.32f*t)+(j&2?1:-1)*.19f*arc;
            float yaw=t*((int)((s>>15)&255)-128)*.0034f;
            float ca=cosf(yaw),sa=sinf(yaw);
            float w=b.rx*(.48f-t*(.155f+.105f*offset)),d=b.rz*(.48f-t*(.185f-.115f*offset)),h=13;
            PanelPoint p={b.x+(j&1?1:-1)*b.rx*(.48f+t*(.24f*offset-.03f)),0,
                          b.z+(j&2?1:-1)*b.rz*(.48f+t*(.002f*(int)((s>>8)&255)-.27f))};
            PanelPoint axes[]={{w*ca,0,w*sa},{-sa*d*cosf(tilt),d*sinf(tilt),ca*d*cosf(tilt)},
                               {sa*h*sinf(tilt),h*cosf(tilt),-ca*h*sinf(tilt)}};
            float lean=lean_at(r,SDL_min(age,floor_landing(r,l,j))+34);
            PanelPoint q0=tipped((PanelPoint){p.x-b.x,top-base,p.z-b.z},r->lean,lean);
            p.x=b.x+q0.x;p.z=b.z+q0.z;
            for(int k=0;k<3;k++)axes[k]=tipped(axes[k],r->lean,lean*(1-fall));
            float bed=support_height(p.x,p.z,axes[0].x,axes[0].z,axes[1].x,axes[1].z)+h+31*l+
                      fabsf(axes[0].y)+fabsf(axes[1].y);
            p.y=SDL_max(bed,base+q0.y+(bed-base-q0.y)*fall);
            slab_mesh(solids+(*count)++,p,axes,cast_flash_shadow(p,w,h),s,W_STONE);
            // Columns follow both slabs while their supports buckle.
            float lower=l?floor_progress(r,age,l-1,j):t;
            PanelPoint foot=support[j];
            float u0=j&1?.67f:-.67f,v0=j&2?.67f:-.67f;
            PanelPoint cap={p.x+axes[0].x*u0+axes[1].x*v0,p.y+axes[0].y*u0+axes[1].y*v0,
                            p.z+axes[0].z*u0+axes[1].z*v0};
            support[j]=cap;
            if(lower<.85f && cap.y>foot.y+32 && *count<143){
                float buckle=SDL_min(86.f,(cap.y-foot.y)*.45f)*ease_break((age-r->release[l][j]+9)/12);
                PanelPoint knee={(cap.x+foot.x)*.5f+r->lean.x*buckle,(cap.y+foot.y)*.5f,
                                 (cap.z+foot.z)*.5f+r->lean.z*buckle};
                PanelPoint ends[]={foot,cap};
                for(int m=0;m<2;m++){
                    PanelPoint e=ends[m];
                    PanelPoint strut[]={{12,0,0},{0,0,12},{(e.x-knee.x)*.5f,(e.y-knee.y)*.5f,(e.z-knee.z)*.5f}};
                    PanelPoint mid={(knee.x+e.x)*.5f,(knee.y+e.y)*.5f,(knee.z+e.z)*.5f};
                    slab_mesh(solids+(*count)++,mid,strut,.3f,s+17+m,W_METAL);
                }
            }
            if(t<.28f)continue;
            PanelPoint dir=throw_axis(r,l,j);
            float u=eject_progress(t);
            ruin_stats.blocked+=r->reach[l][j]<throw_run(r,l,j,s)-.01f;
            if(u<1)ruin_stats.flying++;
            PanelPoint pos=ruin_piece(r,l,j,u);
            float x=pos.x,z=pos.z;
            float a=u*(3.14159265f+.23f*offset),c=cosf(a),v=sinf(a);
            PanelPoint chip[]={{-dir.z*32,0,dir.x*32},{dir.x*c*48,v*48,dir.z*c*48},
                               {-dir.x*v*11,c*11,-dir.z*v*11}};
            float floor=support_height(x,z,-dir.z*32,dir.x*32,dir.x*48,dir.z*48)+11+fabsf(v)*48;
            float y=top*.9f+base*.1f;
            PanelPoint q={x,y+(floor-y)*u*u+u*(1-u)*300,z};
            slab_mesh(solids+(*count)++,q,chip,cast_flash_shadow(q,40,11),s+9,W_STONE);
            if(u>=1)ruin_stats.anchor^=mix_citizen(s+lrintf(x)*11u+lrintf(z)*17u+lrintf(q.y));
        }
    }
}
// Successive floor strikes feed a low rolling front and taller wakes.
// Sample once per frame after opaque fragments, using the same depth mask.
static void ruin_clouds(const Ruin *r,float age){
    Envelope b=r->box;
    if(!b.levels || age<9 || age>150 || fabsf(b.x-engn_xc)>9500 || fabsf(b.z-engn_zc)>9500)return;
    float wet=wet_street()?.63f:1;
    PanelPoint wind=wind_heading(env_on && env_tick?env_tick:render_anim_turn/256);
    for(int i=0;i<24 && fx_count<832 && ruin_stats.clouds<64;i++){
        int ring=i/8;
        unsigned s=mix_citizen(r->seed+i*41);
        int j=i%4,l=SDL_min(b.levels-1,i/4);
        if(!wing_part(r,j))continue;
        float t=(age-floor_landing(r,l,j))/(55+ring*8.f);
        if(t<=0 || t>=1)continue;
        float a=(j&2?.78539816f:-.78539816f)*(j&1?1:3)+.21f*(int)(ring-1),dx=cosf(a),dz=sinf(a);
        dx+=.34f*r->lean.x;dz+=.34f*r->lean.z;
        float spread=wet*(1-expf(-3*t))*(790-200*ring);
        float drift=wet*t*t*370;
        float x=b.x+dx*(.72f*b.rx+spread)+wind.x*drift;
        float z=b.z+dz*(.72f*b.rz+spread)+wind.z*drift;
        float y=ground_height(x,z)+36+sqrtf(t)*(88+132*ring);
        struct ShEnginePoint pt=project_piece((PanelPoint){x,y,z});
        float size=overall_scale*(.11f+.43f*sqrtf(t))*(.86f+.09f*(s>>30));
        fx_depth=SDL_clamp(128+pt.Depth/48-2,2,254);
        int before=fx_count;
        mote(pt.X,pt.Y,size,size*(.49f+.14f*ring),25,.13f*dx,s%79+2.4f*t,
             ring==2?0xc1b8aa:0x9d8c7b,(.36f+.13f*ease_break((age-56)/20))*ease_break((150-age)/25)*wet*ease_break(t*7)*(1-ease_break((t-.38f)/.62f)));
        ruin_stats.clouds+=fx_count>before;
    }
}
// A second layer of fine dust is released by actual floor landings.
// Keep each plume attached to the original, collision-limited footprint.
static float silt_time(const Ruin *r,float age,int level,int side){
    return (age-floor_landing(r,level,side))/164.f;
}
static void ruin_silt(const Ruin *r,float age){
    Envelope b=r->box;
    if(age<13 || age>286 || fabsf(b.x-engn_xc)>9500 || fabsf(b.z-engn_zc)>9500)return;
    float wet=wet_street()?.53f:1;
    for(int l=0;l<b.levels;l++)for(int j=0;j<4;j++){
        if(fx_count>=816 || fracture_stats.haze>=48)return;
        if(!wing_part(r,j))continue;
        float t=silt_time(r,age,l,j);
        if(t<=0 || t>=1)continue;
        unsigned seed=mix_citizen(r->seed+31*l+j);
        PanelPoint d=side_vector(j);
        float offset=edge_offset(seed);
        PanelPoint axis=throw_axis(r,l,j);
        float run=r->reach[l][j]*(1-expf(-6*t))*wet;
        unsigned elapsed=(unsigned)(t*164);
        unsigned tick=env_on && env_tick?env_tick:render_anim_turn/256;
        PanelPoint wind=wind_heading(tick>elapsed?tick-elapsed:0);
        float drift=wet*320*t*t;
        float x=b.x+b.rx*(.78f*d.x-offset*d.z)+axis.x*run+wind.x*drift;
        float z=b.z+b.rz*(.78f*d.z+offset*d.x)+axis.z*run+wind.z*drift;
        float y=ground_height(x,z)+29+22*l+96*sinf(3.14159f*t);
        struct ShEnginePoint p=project_piece((PanelPoint){x,y,z});
        float radius=overall_scale*(.062f+.167f*sqrtf(t));
        float fade=wet*ease_break(t*12)*(1-ease_break((t-.45f)/.55f));
        fx_depth=SDL_clamp(128+p.Depth/48-1,2,254);
        int before=fx_count;
        mote(p.X,p.Y,radius,radius*(.39f+.045f*l),25,.14f*d.x,seed%57+3*t,
             l%2?0xa2978b:0xc2b39e,.36f*fade);
        fracture_stats.haze+=fx_count>before;
    }
}
