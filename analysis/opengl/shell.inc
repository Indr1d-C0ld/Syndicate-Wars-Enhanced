// SPDX-License-Identifier: GPL-2.0-or-later
// Copy absolute faces at birth, before the stock animator moves the vertices.
// It still owns sound, impacts, subdivisions and its entire allocation pool.
#include "enginfexpl.h"
enum { SHELL_MAX=32, SHELL_DRAW=4096 };
typedef struct {
    int owner,slot,count;
    Uint32 stamp;
    struct ExplodeFace face[EXPLODE_FACES_COUNT];
} FacadeShell;
static FacadeShell facade_shells[SHELL_MAX];
static int skin_cursor,source_skin[EXPLODE_FACES_COUNT];
static Uint8 occupied[EXPLODE_FACES_COUNT];
static void shell_clear(void){
    memset(source_skin,0,sizeof source_skin);
    for(int i=0;i<SHELL_MAX;i++)facade_shells[i].count=0;
    skin_cursor=0;
}
void shell_capture(int owner){
    if(!fx_active)return;
    if(!owner){
        for(int i=1;i<EXPLODE_FACES_COUNT;i++)occupied[i]=ex_faces[i].Timer!=0;
        return;
    }
    if(owner<1 || owner>=THINGS_LIMIT)return;
    int index=skin_cursor%SHELL_MAX;
    FacadeShell *s=facade_shells+index;
    int n=0;
    for(int i=1;i<EXPLODE_FACES_COUNT;i++){
        struct ExplodeFace f=ex_faces[i];
        if(occupied[i] || !f.Timer || (f.Type!=EXPL_FACE_TRI_ABS && f.Type!=EXPL_FACE_QUAD_ABS))continue;
        if(!n){
            for(int j=1;j<EXPLODE_FACES_COUNT;j++)if(source_skin[j]==index+1)source_skin[j]=0;
            skin_cursor++;s->owner=owner;s->slot=-1;s->stamp=render_anim_turn;
        }
        source_skin[i]=index+1;
        s->face[n++]=f;
    }
    if(n)s->count=n;
}
void shell_child(int child,int parent){source_skin[child]=source_skin[parent];}
extern void __real_explode_face_delete(ushort);
void __wrap_explode_face_delete(ushort i){
    source_skin[i]=0;
    __real_explode_face_delete(i);
}
static void shell_bind(int slot,int id){
    for(int i=0;i<SHELL_MAX;i++){
        FacadeShell *s=facade_shells+i;
        if(!s->count)continue;
        if(s->slot==slot)s->count=0;
        else if(s->slot<0 && s->owner==id && render_anim_turn-s->stamp<4096 && ruins[slot].box.levels)
            s->slot=slot;
    }
}
extern void __real_enlist_draw_explode_type3(ushort,ushort);
void __wrap_enlist_draw_explode_type3(ushort i,ushort n){
    int tag=source_skin[i];
    if(tag && facade_shells[tag-1].count && facade_shells[tag-1].slot>=0)return;
    __real_enlist_draw_explode_type3(i,n);
}

// Custom entries share the native painter order and indexed texture pages.
// No borrowed screen points or writes to the original fragment pool.
typedef struct {struct PolyPoint p[4];int page,flags,col,n;} SkinDraw;
static SkinDraw skin_draw[SHELL_DRAW];
static Uint8 room_page[65536];
static struct {int blocks,count,held,falling,glass,metal,done,sprays,shards,splinters;} skin_stats;
typedef struct {PanelPoint c;float nx,nz,age;unsigned seed;int kind;} Spray;
static Spray sprays[64];
extern void drawexec_face_tri(struct PolyPoint *,struct PolyPoint *,struct PolyPoint *,ushort);
extern void __real_draw_ex_face(ushort);
void __wrap_draw_ex_face(ushort id){
    if(id<EXPLODE_FACES_COUNT){__real_draw_ex_face(id);return;}
    int k=id-EXPLODE_FACES_COUNT;
    if(k>=skin_stats.count)return;
    SkinDraw *d=skin_draw+k;
    vec_map=d->page<0?room_page:vec_tmap[d->page];vec_mode=d->flags;vec_colour=d->col;
    struct PolyPoint *v=d->p;
    drawexec_face_tri(v,v+1,v+2,FGFlg_TwoSided);
    if(d->n==4)drawexec_face_tri(v+1,v+2,v+3,FGFlg_TwoSided);
}
typedef struct {float x,y,z,u,v;} SkinPoint;
static SkinPoint skin_mix(SkinPoint a,SkinPoint b,float f){
    return (SkinPoint){a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f,
                       a.u+(b.u-a.u)*f,a.v+(b.v-a.v)*f};
}
static SkinPoint skin_sample(SkinPoint *p,float u,float v){
    return skin_mix(skin_mix(p[0],p[1],u),skin_mix(p[2],p[3],u),v);
}
static float skin_edge(SkinPoint a,SkinPoint b){
    return hypotf(hypotf(a.x-b.x,a.z-b.z),a.y-b.y);
}
static void skin_project(SkinPoint *v,int n,int page,const struct ExplodeFace *f,
                         PanelPoint c,float nx,float nz,float top,float tilt,float out,
                         float drop,float drift,float light,float base){
    float cs=cosf(tilt),sn=sinf(tilt);
    int depth=-32768,clip=15;
    if(skin_stats.count>=SHELL_DRAW)return;
    SkinDraw *d=skin_draw+skin_stats.count;
    d->n=n;d->page=page;d->flags=f->Flags;d->col=f->Col;
    for(int i=0;i<n;i++){
        float radial=(v[i].x-c.x)*nx+(v[i].z-c.z)*nz;
        float dy=v[i].y-top;
        float shift=out+radial*(cs-1)-dy*sn;
        PanelPoint pos={v[i].x+nx*shift-nz*drift,top+dy*cs+radial*sn-drop,v[i].z+nz*shift+nx*drift};
        pos.y=SDL_max(base,pos.y);
        struct ShEnginePoint pt=project_piece(pos);
        depth=SDL_max(depth,pt.Depth);clip&=pt.Flags;
        d->p[i]=(struct PolyPoint){.X=pt.X,.Y=pt.Y,.U=lrintf(v[i].u*65536),.V=lrintf(v[i].v*65536),
            .S=lrintf(light*65536)};
    }
    if(!clip && draw_item_add(DrIT_Unkn5,EXPLODE_FACES_COUNT+skin_stats.count,BUCKET_MID+depth))
        skin_stats.count++;
}
static void skin_panel(const Ruin *r,float age,float base,SkinPoint *v,int n,int page,
                       const struct ExplodeFace *f,int kind,unsigned seed){
    Envelope b=r->box;
    PanelPoint c={0};
    float top=v[0].y,bottom=top;
    for(int i=0;i<n;i++){
        c.x+=v[i].x/n;c.y+=v[i].y/n;c.z+=v[i].z/n;
        top=SDL_max(top,v[i].y);bottom=SDL_min(bottom,v[i].y);
    }
    int l=SDL_clamp((int)((c.y-base)*b.levels/b.height),0,b.levels-1);
    int j=(c.x>b.x)+2*(c.z>b.z);
    if(r->missing==j+1)return;
    if(r->solo && r->solo!=j+1){
        // Unsupported edges sag while the neighbouring bays remain anchored.
        SkinPoint bent[4];
        float bow=ease_break(age/32);
        for(int i=0;i<n;i++){
            bent[i]=v[i];
            float dx=(v[i].x-b.x)/b.rx,dz=(v[i].z-b.z)/b.rz;
            float sag=bow*expf(-4*(dx*dx+dz*dz));
            bent[i].y-=sag*SDL_clamp((v[i].y-base)*.055f,0.f,65.f);
        }
        skin_project(bent,n,page,f,c,0,0,top,0,0,0,0,16,base);
        return;
    }
    float dx=(c.x-b.x)/b.rx,dz=(c.z-b.z)/b.rz;
    float nx=fabsf(dx)>fabsf(dz)?copysignf(1,dx):0,nz=nx?0:copysignf(1,dz);
    // Choose the normal of the original vertical plane near corners.
    float ax=v[1].x-v[0].x,ay=v[1].y-v[0].y,az=v[1].z-v[0].z;
    float bx=v[2].x-v[0].x,by=v[2].y-v[0].y,bz=v[2].z-v[0].z;
    float px=ay*bz-az*by,pz=ax*by-ay*bx,len=hypotf(px,pz);
    if(len>1){
        float sign=px*dx+pz*dz<0?-1:1;
        nx=sign*px/len;nz=sign*pz/len;
    }
    int glass=kind==W_GLASS || kind==W_NEON,steel=kind==W_METAL;
    float start=r->release[l][j]+(seed%7)+(glass?3:steel?25:16);
    float hang=glass?2:steel?17:8;
    // Masonry panels in one bay share a hinge, release and trajectory.
    // Glass and metal retain their own fracture clocks.
    int block=r->angle>0 && !glass && !steel;
    unsigned group=mix_citizen(r->seed+31*l+j);
    if(block)start=r->release[l][j]+19+group%5;
    float elapsed=age-start,freefall=elapsed-hang;
    float duration=7+sqrtf(SDL_max(0.f,c.y-base)*.14f);
    float height=(l+1)*b.height/b.levels;
    if(block)duration=7+sqrtf(height*.14f);
    float t=SDL_clamp(freefall/duration,0.f,1.f);
    SkinPoint rotated[4];
    if(r->angle>0){
        float lean=lean_at(r,SDL_min(age,start+hang));
        PanelPoint centre=tipped((PanelPoint){c.x-b.x,c.y-base,c.z-b.z},r->lean,lean);
        top+=base+centre.y-c.y;
        bottom+=base+centre.y-c.y;
        c=(PanelPoint){b.x+centre.x,base+centre.y,b.z+centre.z};
        for(int i=0;i<n;i++){
            PanelPoint q=tipped((PanelPoint){v[i].x-b.x,v[i].y-base,v[i].z-b.z},r->lean,lean);
            rotated[i]=(SkinPoint){b.x+q.x,base+q.y,b.z+q.z,v[i].u,v[i].v};
        }
        v=rotated;
    }
    skin_stats.glass+=glass;skin_stats.metal+=steel;
    if(elapsed>=0 && elapsed<10 && skin_stats.sprays<64)
        sprays[skin_stats.sprays++]=(Spray){c,nx,nz,elapsed,seed,kind};
    if(t>=1){skin_stats.done++;return;}
    skin_stats.held+=elapsed>=0 && freefall<0;
    skin_stats.falling+=freefall>=0;
    float bend=ease_break(elapsed/hang);
    float tilt=(steel?.72f:glass?.15f:.42f)*bend+t*(glass?3.6f:1.04f);
    float out=t*(42+(seed>>8)%145);
    float drop=t*t*(top-base+50);
    if(block){
        if(elapsed>=0)skin_stats.blocks++;
        PanelPoint pivot=tipped((PanelPoint){(j&1?.5f:-.5f)*b.rx,height,(j&2?.5f:-.5f)*b.rz},
                                r->lean,lean_at(r,SDL_min(age,start+hang)));
        PanelPoint dir=throw_axis(r,l,j);
        float spin=.24f*bend+t*(.56f+.03f*(group%9));
        float slide=r->reach[l][j]*t*.60f;
        for(int i=0;i<n;i++){
            PanelPoint d={v[i].x-b.x-pivot.x,v[i].y-base-pivot.y,v[i].z-b.z-pivot.z};
            PanelPoint q=tipped(d,dir,-spin);
            v[i].x=b.x+pivot.x+q.x+dir.x*slide;
            v[i].y=base+pivot.y+q.y-t*t*(pivot.y+85);
            v[i].z=b.z+pivot.z+q.z+dir.z*slide;
        }
        skin_project(v,n,page,f,c,0,0,0,0,0,0,0,16-5*t+4*bend*(1-t),base);
        return;
    }
    if(top-bottom<16)top=c.y;
    if(glass && n==4 && t>0){
        // Keep UVs continuous at the crack, then let each triangle spin
        // around its own centre rather than swinging the whole window.
        SkinPoint crack=skin_sample(v,.34f+.02f*(seed&15),.34f+.02f*((seed>>4)&15));
        const int edge[5]={0,1,3,2,0};
        for(int k=0;k<4;k++){
            SkinPoint tri[]={v[edge[k]],v[edge[k+1]],crack};
            unsigned h=mix_citizen(seed+37*k);
            float spin=t*(2.5f+.012f*(h&255))*(k&1?1:-1);
            float drift=t*((int)((h>>9)&255)-128);
            float pivot=(tri[0].y+tri[1].y+crack.y)/3;
            float radius=(top-pivot)*sinf(.15f);
            float lift=(top-pivot)*(1-cosf(.15f))+t*(1-t)*(h%211);
            skin_project(tri,3,page,f,c,nx,nz,pivot,.15f+spin,
                         radius+t*(64+(h>>16)%196),drop-lift,drift,22-9*t,base);
            skin_stats.splinters++;
        }
    }else skin_project(v,n,page,f,c,nx,nz,top,tilt,out,drop,0,16-5*t+4*bend*(1-t),base);
}
static void skin_face(const Ruin *r,float age,float base,const struct ExplodeFace *f,unsigned seed){
    int n=f->Type==EXPL_FACE_QUAD_ABS?4:3;
    int tex=f->Texture;
    if(tex>=(n==4?game_textures_limit:face_textures_limit))return;
    const unsigned char *uv=n==4?(const unsigned char*)(game_textures+tex):
                                  (const unsigned char*)(game_face_textures+tex);
    int page=uv[2*n];
    if(page>=VEC_TMAP_LIMIT || !vec_tmap[page])return;
    SkinPoint p[4]={{f->X0,f->Y0,f->Z0,0,0},{f->X1,f->Y1,f->Z1,0,0},
                    {f->X2,f->Y2,f->Z2,0,0},{f->X3,f->Y3,f->Z3,0,0}};
    struct PolyPoint q[4]={0},*points[]={q,q+1,q+2};
    for(int i=0;i<n;i++){
        p[i].u=uv[2*i];p[i].v=uv[2*i+1];
        q[i].U=uv[2*i]<<16;q[i].V=uv[2*i+1]<<16;
    }
    int layer=find_material(page,points);
    int kind=layer<0?W_STONE:materials[layer].kind;
    if(n==3){skin_panel(r,age,base,p,n,page,f,kind,seed);return;}
    int cols=SDL_clamp((int)ceilf(skin_edge(p[0],p[1])/310),1,6);
    int rows=SDL_clamp((int)ceilf(skin_edge(p[0],p[2])/275),1,7);
    for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
        SkinPoint part[4];
        for(int i=0;i<4;i++)part[i]=skin_sample(p,(x+(i&1))/(float)cols,(y+(i>>1))/(float)rows);
        skin_panel(r,age,base,part,n,page,f,kind,mix_citizen(seed+y*13+x));
    }
}
#include "wing.inc"
extern void __real_draw_explode(void);
void __wrap_draw_explode(void){
    memset(&skin_stats,0,sizeof skin_stats);
    __real_draw_explode();
    wing_draw();
    for(int i=0;i<SHELL_MAX;i++){
        const FacadeShell *s=facade_shells+i;
        if(!s->count || s->slot<0)continue;
        const Ruin *r=ruins+s->slot;
        float age=(render_anim_turn-heaps[s->slot].birth)/256.f;
        if(age>190 || fabsf(r->box.x-engn_xc)>9500 || fabsf(r->box.z-engn_zc)>9500)continue;
        float base=ground_height(r->box.x,r->box.z);
        for(int k=0;k<s->count;k++)skin_face(r,age,base,s->face+k,mix_citizen(r->seed+k));
    }
}
static void shell_spray(void){
    for(int i=0;i<skin_stats.sprays && fx_count<828;i++){
        Spray a=sprays[i];
        int glass=a.kind==W_GLASS || a.kind==W_NEON,metal=a.kind==W_METAL;
        for(int k=0;k<(glass?7:2);k++){
            unsigned s=mix_citizen(a.seed+k);
            float t=(a.age-.18f*k)/8;
            if(t<=0 || t>=1)continue;
            float drift=((int)(s%121)-60)*t,out=(40+(s>>10)%190)*t;
            PanelPoint q={a.c.x+a.nx*out-a.nz*drift,a.c.y+180*t-380*t*t,a.c.z+a.nz*out+a.nx*drift};
            if(glass){
                float dx=(q.x-a.c.x)/t*1.65f,dz=(q.z-a.c.z)/t*1.65f;
                float reach=sweep_piece(a.c,dx,dz,0,0,-1);
                q.x=a.c.x+dx*reach*t;q.z=a.c.z+dz*reach*t;
                q.y=a.c.y+(130+(s>>10)%145)*t-520*t*t;
            }
            if(q.y<ground_height(q.x,q.z))continue;
            struct ShEnginePoint p=project_piece(q);
            fx_depth=SDL_clamp(128+p.Depth/48-1,2,254);
            int before=fx_count;
            float size=overall_scale*(glass?.005f:.008f);
            if(glass){
                float turn=t*14+(s%47),glint=powf(fabsf(cosf(turn)),12);
                mote(p.X,p.Y,size*2.7f,size*(.28f+fabsf(sinf(turn))),24,turn,0,
                     s&1?0xc0eaff:0x70b3d1,.94f*(1-t*t));
                if(glint>.65f)mote(p.X,p.Y,size*5,size*4,1,0,0,0xdafaff,glint*(1-t));
                plume_stats.glass+=fx_count>before;
            }else mote(p.X,p.Y,size,size*(metal?.21f:.48f),3,s%7+t*11,0,
                 metal?0xffbe66:0xb5a798,1-t*t);
            skin_stats.shards+=fx_count>before;
        }
    }
    fx_depth=0;
}
static void shell_report(void){
    fprintf(stderr,"GL shell frame=%d drawn=%d held=%d falling=%d glass=%d metal=%d gone=%d shards=%d splinters=%d\n",
            frames,skin_stats.count,skin_stats.held,skin_stats.falling,skin_stats.glass,
            skin_stats.metal,skin_stats.done,skin_stats.shards,skin_stats.splinters);
}
static void topple_report(void){
    if(!heap_cursor)return;
    int slot=(heap_cursor-1)%32;
    const Ruin *r=ruins+slot;
    float age=(render_anim_turn-heaps[slot].birth)/256.f;
    int lost=0,columns=0;
    unsigned anchor=0;
    for(int j=0;j<4;j++)if(wing_part(r,j)){
        columns++;
        lost+=age>=34+r->release[0][j];
        for(int l=0;l<r->box.levels;l++){
            PanelPoint q=ruin_piece(r,l,j,1);
            anchor^=mix_citizen(43*l+j+lrintf(q.x)*11u+lrintf(q.z)*17u);
        }
    }
    fprintf(stderr,"GL topple frame=%d supports=%d lost=%d dx=%d dz=%d lean=%d panels=%d anchor=%08x\n",
            frames,columns,lost,(int)(1000*r->lean.x),(int)(1000*r->lean.z),
            (int)(1000*lean_at(r,age)),skin_stats.blocks,anchor);
}
