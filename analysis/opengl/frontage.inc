// SPDX-License-Identifier: GPL-2.0-or-later
// Resolve the received impulse against original map geometry, not visible
// triangles. The model's first corner defines the same U axis as break_panel.
typedef struct {
    int face,kind,regular;
    PanelPoint p;
    float u,v,cost,ux,uz,span,height;
} Receiver;

static void receive_quad(Receiver *best,int obj,int face,PanelPoint hit,int probe){
    struct SingleObject *o=game_objects+obj;
    struct SingleObjectFace4 *f=game_object_faces4+face;
    if(f->Flags!=5 || !f->Texture || f->Texture>=game_textures_limit ||
       (f->GFlags&(FGFlg_Unkn04|FGFlg_Unkn02)))return;
    PanelPoint q[4];
    float low=1e6f,high=-1e6f,span=0,ux=0,uz=0;
    for(int k=0;k<4;k++){
        int n=f->PointNo[k];
        if(n<0 || n>=next_object_point)return;
        struct SinglePoint v=game_object_points[n];
        q[k]=(PanelPoint){o->MapX+v.X,o->OffsetY+v.Y,o->MapZ+v.Z};
        low=SDL_min(low,q[k].y);high=SDL_max(high,q[k].y);
        float dx=q[k].x-q[0].x,dz=q[k].z-q[0].z,d=hypotf(dx,dz);
        if(d>span){span=d;ux=dx/d;uz=dz/d;}
    }
    float height=high-low;
    if(height<48 || span<48)return;
    int regular=height>=84 && span>=100 && span>=.72f*height && span<=4096 && height<=4096;
    for(int k=0;k<4;k++){
        float x=q[k].x-q[0].x,z=q[k].z-q[0].z;
        float u=(x*ux+z*uz)/span,v=(q[k].y-low)/height;
        if(fabsf(x*uz-z*ux)>.06f*span)return;
        if(fabsf(u-roundf(u))>.08f || fabsf(v-roundf(v))>.08f)regular=0;
    }
    float u=probe?.28f:SDL_clamp(((hit.x-q[0].x)*ux+(hit.z-q[0].z)*uz)/span,.19f,.81f);
    float v=probe?.34f:SDL_clamp((hit.y-low)/height,.20f,.80f);
    PanelPoint p={q[0].x+ux*span*u,low+height*v,q[0].z+uz*span*u};
    float cost=hypotf(hypotf(p.x-hit.x,p.z-hit.z),p.y-hit.y)+(regular?0:115);
    if(cost>=best->cost)return;
    struct SingleFloorTexture *tex=game_textures+f->Texture;
    const unsigned char *uv=(const unsigned char *)tex;
    struct PolyPoint poly[3]={0},*points[]={poly,poly+1,poly+2};
    for(int k=0;k<3;k++){poly[k].U=uv[2*k]<<16;poly[k].V=uv[2*k+1]<<16;}
    int layer=find_material(tex->Page,points);
    int kind=layer<0?W_STONE:materials[layer].kind;
    *best=(Receiver){face,probe?surface_test:kind?kind:W_STONE,regular,p,u,v,cost,ux,uz,span,height};
}
static Receiver find_receiver(WallArrival a,int probe){
    int id=a.strike.id;
    struct Thing *t=things+id;
    if(t->Type!=TT_BUILDING || t->Flag&TngF_Destroyed || t->U.UObject.Object!=a.strike.key)return (Receiver){.face=-1};
    int first=a.strike.key,end=first+t->U.UObject.NumbObjects;
    if(first<0 || end>next_object)return (Receiver){.face=-1};
    Receiver best={.face=-1,.cost=1e9f};
    for(int obj=first;obj<end;obj++){
        struct SingleObject *o=game_objects+obj;
        int last=o->StartFace4+o->NumbFaces4;
        if(last>next_object_face4 || last>65536)continue;
        for(int face=o->StartFace4;face<last;face++)
            if(!probe || face==3125)receive_quad(&best,obj,face,a.strike.point,probe);
    }
    return best;
}
static void plan_receiver(Partial *s,Receiver best,WallArrival a){
    int kind=best.kind,hot=a.strike.hot;
    plan_partial(s,best.u,best.v,a.strike.loss>=144?5:4,a.stamp,a.stamp+8*256,kind);
    if(a.strike.loss>=260 && kind!=W_METAL && !s->duct){s->duct=1;s->duct_at=a.stamp;}
    if(hot && !s->fuel && !s->burnt){
        int cell=SDL_clamp((int)((best.u-.17f)/.22f),0,2)+3*(best.v>=.5f);
        s->fuel=cell+1;s->depth=2;s->ignition=s->due[cell]+6*256;
    }
}
#include "street_plan.inc"
static void bind_frontage(WallArrival a,int probe){
    int id=a.strike.id;
    Receiver best=find_receiver(a,probe);
    if(best.face<0)return;
    int face=best.face,kind=best.kind,hot=a.strike.hot;
    WallState *w=walls+id;
    w->marks[w->hits++%4]=(HitPoint){best.p.x,best.p.y,best.p.z};
    float force=SDL_clamp(sqrtf(a.strike.loss/320.f),.24f,1.f);
    unsigned slot=front_cursor_wall++%FACADE_MARKS;
    Scar *m=scars+BULLET_MARKS+slot;
    *m=(Scar){best.p,65536u+face,generation[id],mix_citizen(43u*face+id),
              id,kind,force>.67f?5:4,a.stamp,a.stamp,a.stamp+8*256};
    wall_energy[slot]=hot?force:-force;
    int chip=spall_cursor++%32;
    float dx=best.p.x-w->x,dz=best.p.z-w->z,d=SDL_max(1.f,hypotf(dx,dz));
    spall[chip]=(Spall){*m,dx/d,dz/d,hot};
    memset(loose+SCAR_CHIPS+chip*13,0,13*sizeof *loose);
    if(best.regular && kind>=W_GLASS && kind<=W_METAL && (kind==W_GLASS || force>.4f)){
        Partial *s=partials+face;
        if(s->owner!=id || s->version!=generation[id])*s=(Partial){.owner=id,.version=generation[id]};
        plan_receiver(s,best,a);
    }
    if(verify)fprintf(stderr,"GL receiver frame=%d owner=%d face=%d kind=%d regular=%d hot=%d loss=%d x=%d y=%d z=%d\n",
        frames,id,face,kind,best.regular,hot,a.strike.loss,(int)best.p.x,(int)best.p.y,(int)best.p.z);
}
static void bind_arrivals(void){
    if(frontage_test && frontage_test!=7 && frames>=74 && !front_cursor_wall){
        WallStrike hit={.id=75,.key=things[75].U.UObject.Object,.loss=frontage_test>=3?300:210,.hot=!(frontage_test&1)};
        bind_frontage((WallArrival){hit,render_anim_turn},1);
    }
    for(int i=0;i<arrival_count;i++)bind_frontage(arrivals[i],0);
    arrival_count=0;
    // Keep combustion independent of the first frame a panel is submitted.
    for(unsigned i=0;i<SDL_min(front_cursor_wall,(unsigned)FACADE_MARKS);i++){
        const Scar *m=scars+BULLET_MARKS+i;
        Partial *s=partials+(m->face-65536);
        if(m->version!=generation[m->owner] || s->owner!=m->owner ||
           s->version!=m->version || !walls[m->owner].peak)continue;
        ignite_planned(s,render_anim_turn);
        if(s->burnt)spread_heat(s,render_anim_turn,m->kind);
        for(int k=0;k<6;k++)if((s->planned>>k)&1){
            if((Sint32)(render_anim_turn-s->due[k])>=0)s->open|=1u<<k;
        }
    }
}
static void frontage_report(void){
    if(!front_cursor_wall)return;
    Scar *m=scars+BULLET_MARKS+(front_cursor_wall-1)%FACADE_MARKS;
    Partial *s=partials+(m->face-65536);
    float floors[3];floor_ages(s,m->kind,render_anim_turn,floors);
    fprintf(stderr,"GL conduit frame=%d damaged=%d spread=%d\n",frames,s->duct,s->transmitted);
    fprintf(stderr,"GL storey frame=%d left=%d middle=%d right=%d\n",frames,(int)floors[0],(int)floors[1],(int)floors[2]);
    fprintf(stderr,"GL frontage frame=%d total=%u age=%u face=%u planned=%u open=%u burnt=%u vents=%d chips=%d visible=%d yaw=%d\n",
        frames,front_cursor_wall,(render_anim_turn-m->stamp)/256,m->face-65536,s->planned,s->open,s->burnt,vent_count,scar_chips,scar_drawn,slab_yaw);
}
