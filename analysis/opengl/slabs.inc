// SPDX-License-Identifier: GPL-2.0-or-later
// Geometry is stored in map space. The release time belongs to the last
// failed bay, not the frame on which a player revisits the site.
#include "slide.inc"
typedef struct {
    PanelPoint site;
    float ux,uz,nx,nz,width,height,run;
    Uint32 start,seed,internal,failed;
    int rank,kind,owner;
    Slider slide[4];
    float stack[4];
} FloorBay;
static FloorBay bays[48];
static unsigned bay_cursor;
static struct {int moving,rest,faces,shadows,projected;Uint32 fingerprint;} slab_stats;
static void fracture_floor(PanelPoint site,float ux,float uz,float nx,float nz,
                           float width,float height,int rank,int kind,Uint32 start,Uint32 seed,Uint32 internal){
    float run=SDL_clamp(width*1.65f,112.f,280.f);
    float hit=sweep_piece(site,nx*run,nz*run,width*ux,width*uz,wall_owner);
    bays[bay_cursor++%48]=(FloorBay){site,ux,uz,nx,nz,width,height,run*hit,start,seed,internal,0,rank,kind,wall_owner,.stack={0}};
    if(rank!=2)return;
    for(int course=0;course<2;course++){
        Slider group[6];
        for(int i=0;i<6;i++){
            FloorBay *q=&bays[(bay_cursor-3+i/2)%48];
            int k=2*course+i%2;
            unsigned h=mix_citizen(q->seed+13*k);
            float spin=((int)(h&255)-128)/128.f,w=width*.52f;
            float along=(i%2?1:-1)*w*(1-.26f*course)+spin*.28f*w;
            float advance=q->run*(.72f+.07f*(q->seed%5))*(.88f+.12f*spin-.11f*course);
            float speed=advance*.039f;
            group[i]=(Slider){
                .path={{q->site.x+ux*along+nx*advance,q->site.z+uz*along+nz*advance}},
                .velocity={speed*(nx+spin*ux),speed*(nz+spin*uz)},
                .radius=w*(course?.78f:1.04f),.drag=kind==W_METAL?.84f:kind==W_GLASS?.76f:.54f,
                .landing=6*q->rank+2*(i%2)};
        }
        slide_course(group,wall_owner);
        for(int i=0;i<6;i++){
            FloorBay *q=&bays[(bay_cursor-3+i/2)%48];
            int k=2*course+i%2;
            q->slide[k]=group[i];
            if(!course)continue;
            Slip a=group[i].path[SLIDE_STEPS];
            for(int j=0;j<6;j++){
                Slider *lower=&bays[(bay_cursor-3+j/2)%48].slide[j%2];
                Slip b=lower->path[SLIDE_STEPS];
                if(hypotf(a.x-b.x,a.z-b.z)<lower->radius+group[i].radius)
                    q->stack[k]=2;
            }
        }
    }
}
typedef struct {PanelPoint pos;float intensity,turns;} FlashSite;
static FlashSite blast_sites[12];
static int blast_count;
static void find_flashes(void){
    blast_count=0;
    for(int i=0;i<vent_count;i++){
        Vent v=vents[i];
        if(v.blast>=0 && v.blast<1)
            blast_sites[blast_count++]=(FlashSite){v.pos,1-v.blast*v.blast,v.blast*12};
    }
    for(int i=0;i<64 && blast_count<12;i++){
        Pulse e=pulses[i];
        if(e.kind!=BURST_FX || !e.life)continue;
        float age=(render_anim_turn-e.birth)/(float)e.life;
        if(age<.75f)blast_sites[blast_count++]=(FlashSite){{e.x,e.y,e.z},1-age/.75f,age*e.life/256};
    }
}
// Ground patches use two projected half-axes, like the rigid fragment pass.
static void floor_patch(int layer,float x,float z,float ax,float az,float bx,float bz,float alpha){
    if(alpha<.005f || optical_count[layer]>=192)return;
    float ground=ground_height(x,z);
    struct ShEnginePoint p=project_piece((PanelPoint){x,ground,z});
    struct ShEnginePoint a=project_piece((PanelPoint){x+ax,ground,z+az});
    struct ShEnginePoint b=project_piece((PanelPoint){x+bx,ground,z+bz});
    float u=a.X-p.X,v=a.Y-p.Y,r=b.X-p.X,s=b.Y-p.Y;
    float size=fabsf(u)+fabsf(v)+fabsf(r)+fabsf(s);
    if(fabsf(u*s-v*r)<1 || p.X < -size || p.X>hi_w+size || p.Y < -size || p.Y>hi_h+size)return;
    optical[layer][optical_count[layer]++]=(Billboard){{p.X,p.Y,u,v},{.04,.028,.027,alpha},{layer,r,s,-1}};
}
static float cast_flash_shadow(PanelPoint p,float radius,float top){
    float ground=ground_height(p.x,p.z),strength=0;
    for(int i=0;i<blast_count;i++){
        FlashSite source=blast_sites[i];
        float x=p.x-source.pos.x,z=p.z-source.pos.z,d=hypotf(x,z);
        if(d>900 || d<2)continue;
        float h=SDL_max(1.f,p.y+top-ground);
        float light=SDL_max(85.f,source.pos.y-ground);
        float length=SDL_min(315.f,d*h/SDL_max(30.f,light-h));
        float a=source.intensity*(1-d/900.f);
        strength=SDL_max(strength,a);
        x/=d;z/=d;
        float half=.5f*length+radius*.42f;
        floor_patch(CAST_SHADOW,p.x+x*.5f*length,p.z+z*.5f*length,x*half,z*half,-z*radius,x*radius,.75f*a);
    }
    return strength;
}
typedef struct {struct ShEnginePoint c;float dx[3],dy[3],light,sign[3];unsigned seed;int kind;} SlabMesh;
static SlabMesh solids[192];
static int compare_solids(const void *a,const void *b){
    return ((const SlabMesh*)a)->c.Depth-((const SlabMesh*)b)->c.Depth;
}
static void slab_mesh(SlabMesh *m,PanelPoint p,PanelPoint axis[3],float light,unsigned seed,int kind){
    m->kind=kind;
    m->c=project_piece(p);m->seed=seed;m->light=light;
    for(int k=0;k<3;k++){
        PanelPoint a=axis[k];
        struct ShEnginePoint v=project_piece((PanelPoint){p.x+a.x,p.y+a.y,p.z+a.z});
        // Point each half-axis towards the observer. The adjacent three
        // faces then meet along the same projected edges.
        float sign=v.Depth>=m->c.Depth?1.f:-1.f;
        m->sign[k]=sign;
        m->dx[k]=(v.X-m->c.X)*sign;m->dy[k]=(v.Y-m->c.Y)*sign;
    }
}
static void draw_solid(const SlabMesh *m){
    int depth=SDL_clamp(128+m->c.Depth/48-1,2,254);
    // Orient the cut towards the same physical corner throughout rotation.
    float sx=m->sign[0]*(m->seed&1?1:-1),sz=m->sign[1]*(m->seed&2?1:-1);
    float ax=m->dx[0]*sx,ay=m->dy[0]*sx,bx=m->dx[1]*sz,by=m->dy[1]*sz;
    float hx=m->dx[2],hy=m->dy[2],x=m->c.X,y=m->c.Y;
    float cut=.33f+.07f*((m->seed>>5)&7);
    if(m->kind==W_GLASS)cut+=.42f;
    if(m->kind==W_METAL)cut*=.53f;
    float u[]={-1,1,1,1-cut,-1},v[]={-1,-1,1-cut,1,1};
    float f=m->light,light=.74f+.069f*(m->seed&7);
    int steel=m->kind==W_METAL,glass=m->kind==W_GLASS;
    float red=steel?.39f:glass?.31f:.54f,green=steel?.44f:glass?.52f:.48f;
    float blue=steel?.51f:glass?.59f:.41f;
    float det=ax*by-ay*bx;
    for(int k=0;k<5 && fx_count<895;k++){
        int j=(k+1)%5;
        float dx=.5f*((u[j]-u[k])*ax+(v[j]-v[k])*bx);
        float dy=.5f*((u[j]-u[k])*ay+(v[j]-v[k])*by);
        float side=dx*hy-dy*hx;
        if(fabsf(side)<.5f || side*det>0)continue;
        float g=light*(k==2?.79f:k%2?.42f:.58f);
        motes[fx_count++]=(Billboard){{x+ax*u[k]+bx*v[k]+dx,y+ay*u[k]+by*v[k]+dy,dx,dy},
            {red*g+f*.33f,green*g+f*.14f,blue*g+f*.05f,1},{17,hx,hy,depth}};
        slab_stats.faces++;
    }
    if(fabsf(det)<.5f)return;
    // Fractional part encodes half the missing corner, shared with the side walls.
    motes[fx_count++]=(Billboard){{x+hx,y+hy,ax,ay},
        {red*light+f*.52f,green*light+f*.23f,blue*light+f*.07f,glass?.83f:1},
        {18+m->kind+cut*.5f,bx,by,depth}};
    slab_stats.faces++;
    if(m->kind==W_STONE && fabsf(det)>28 && fx_count<830){
        // Two exposed bars spanning the broken lip of the concrete.
        for(int i=0;i<2;i++){
            float t=1-cut*(.31f+.38f*i);
            float len=.43f+.04f*((m->seed>>(8+i*2))&3);
            float thick=SDL_clamp(.81f/hypotf(bx,by),.025f,.09f);
            motes[fx_count++]=(Billboard){{x+hx+ax*(2-cut-t+.12f)+bx*t,y+hy+ay*(2-cut-t+.12f)+by*t,ax*len,ay*len},
                {.49f+f*.5f,.28f+f*.2f,.17f,1},{18,bx*thick,by*thick,depth}};
        }
    }
}
#include "girders.inc"
#include "strut_fx.inc"
#include "aftershock.inc"
#include "demolition.inc"
#include "lintel.inc"
static void prepare_slabs(void){
    memset(&ruin_stats,0,sizeof ruin_stats);
    memset(&collapse_stats,0,sizeof collapse_stats);
    memset(&slab_stats,0,sizeof slab_stats);
    int count=0;
    draw_struts();
    find_floor_fires();
    for(int i=0;i<48;i++){
        FloorBay q=bays[i];
        if(!q.width || fabsf(q.site.x-engn_xc)>9500 || fabsf(q.site.z-engn_zc)>9500)continue;
        float age=(render_anim_turn-q.start)/256.f-8-6*q.rank;
        if(things && q.owner>0 && q.owner<THINGS_LIMIT && things[q.owner].Type==TT_BUILDING &&
           !(things[q.owner].Flag&TngF_Destroyed))girder(&q,age);
        if(age<0)continue;
        float reach=q.run*(.72f+.07f*(q.seed%5));
        float cx=q.site.x+q.nx*reach,cz=q.site.z+q.nz*reach;
        float w=q.width*.52f,d=SDL_clamp(q.width*.64f,31.f,76.f),h=SDL_clamp(q.height*.043f,7.f,21.f);
        if(q.kind==W_METAL)h*=.61f;
        if(q.kind==W_GLASS)h*=.74f;
        if(age>8){
            float dust=SDL_min(1.f,(age-8)/12.f);
            floor_patch(DUST,cx,cz,q.ux*w*4.3f,q.uz*w*4.3f,q.nx*d*3.1f,q.nz*d*3.1f,.79f*dust);
            floor_patch(CONTACT,cx,cz,q.ux*w*2.85f,q.uz*w*2.85f,q.nx*d*1.74f,q.nz*d*1.74f,.85f*dust);
        }
        for(int k=0;k<4;k++){
            unsigned seed=mix_citizen(q.seed+13*k);
            int course=k/2;
            float t=age-course*19-(k&1)*2;
            if(t<0)continue;
            float u=SDL_min(1.f,t/(12+3*course)),spin=((int)(seed&255)-128)/128.f;
            float yaw=spin*.66f*u,tilt=spin*.24f*u+.85f*sinf(3.141593f*u);
            float ux=q.ux*cosf(yaw)+q.nx*sinf(yaw),uz=q.uz*cosf(yaw)+q.nz*sinf(yaw);
            float nx=q.nx*cosf(yaw)-q.ux*sinf(yaw),nz=q.nz*cosf(yaw)-q.uz*sinf(yaw);
            const Slider *body=&q.slide[k];
            float elapsed=t-(12+3*course);
            float slide=SDL_clamp(elapsed,0.f,(float)SLIDE_STEPS);
            int n=SDL_min((int)slide,SLIDE_STEPS-1);
            Slip a=body->path[n],b=body->path[n+1];
            float start=((k&1)?1:-1)*w*(1-.26f*course);
            float from=q.site.y+q.height*(course?.81f:.50f);
            PanelPoint p={q.site.x+q.ux*start,from,q.site.z+q.uz*start};
            p.x+=u*(a.x-p.x)+(slide-n)*(b.x-a.x);
            p.z+=u*(a.z-p.z)+(slide-n)*(b.z-a.z);
            float width=w*(1-.27f*course+.09f*spin),depth=d*(1-.21f*course);
            if(q.kind==W_METAL){width*=1.33f;depth*=.52f;}
            if(q.kind==W_GLASS){width*=.82f;depth*=.89f;}
            PanelPoint axes[]={{width*ux,0,width*uz},{depth*nx*cosf(tilt),depth*sinf(tilt),depth*nz*cosf(tilt)},
                               {-h*nx*sinf(tilt),h*cosf(tilt),-h*nz*sinf(tilt)}};
            float support=support_height(p.x,p.z,axes[0].x,axes[0].z,axes[1].x,axes[1].z);
            float bottom=support+fabsf(axes[1].y)+fabsf(axes[2].y);
            float bounce=SDL_clamp(elapsed*.21f,0.f,1.f);
            float lift=(q.kind==W_METAL?64:q.kind==W_STONE?23:42)*bounce*(1-bounce);
            p.y=SDL_max(bottom,from+(bottom+h*q.stack[k]-from)*u*u+lift);
            float light=SDL_min(1.f,fire_glow(p)+cast_flash_shadow(p,SDL_max(w,d),h));
            slab_mesh(solids+count++,p,axes,light,seed,q.kind);
            if(!i && !k)slab_stats.projected=lrintf(solids[count-1].dx[0]*100+solids[count-1].dy[0]);
            if(slide<SLIDE_STEPS)slab_stats.moving++;
            else {
                slab_stats.rest++;
                // Chipped aggregate along the toe of the pile.
                if(fx_count<680)for(int j=0;j<3;j++){
                    unsigned hsh=mix_citizen(seed+37*j);
                    float across=((int)(hsh&255)-128)*w/112.f;
                    float dist=d*(1.16f+.33f*j);
                    float x=p.x+across*q.ux+dist*q.nx,z=p.z+across*q.uz+dist*q.nz;
                    float r=overall_scale*(.0017f+.0013f*((hsh>>10)&7));
                    loose_chip(FLOOR_CHIPS+12*i+3*k+j,q.start,elapsed-SLIDE_STEPS,
                               (PanelPoint){x,0,z},hsh,r,j?0x56493d:0x9a8b7b);
                }
                slab_stats.fingerprint^=mix_citizen(seed+37u*lrintf(p.x)+13u*lrintf(p.z)+lrintf(p.y));
            }
            if(elapsed>0 && elapsed<37){
                Slip hit=body->path[0];
                PanelPoint impact={hit.x,ground_height(hit.x,hit.z),hit.z};
                concrete_cloud(impact,elapsed/37,seed,q.kind,light);
            }
        }
    }
    // A native collapse can remove a whole model without exposing any
    // individual bays. Rebuild the core of its rubble pile from the event.
    for(int i=0;i<32 && count+9<=192;i++){
        Pulse e=heaps[i];
        if(!e.life || abs(e.x-engn_xc)>9500 || abs(e.z-engn_zc)>9500)continue;
        float age=(render_anim_turn-e.birth)/256.f;
        if(ruins[i].box.levels){ruin_mesh(ruins+i,collapse_age(render_anim_turn,e.birth),&count);continue;}
        if(age<12)continue;
        for(int j=0;j<5;j++){
            float x=e.x+190*cosf(j*1.257f),z=e.z+190*sinf(j*1.257f);
            concrete_cloud((PanelPoint){x,ground_height(x,z),z},(age-12-j)/58,e.seed+j,W_STONE,0);
        }
        floor_patch(DUST,e.x,e.z,364,0,0,336,.76f);
        floor_patch(CONTACT,e.x,e.z,221,0,0,201,.88f);
        for(int k=0;k<9;k++){
            unsigned s=mix_citizen(e.seed+k*31);
            float a=k*2.4f,dist=151.f-16*k;
            float x=e.x+dist*cosf(a),z=e.z+dist*sinf(a);
            float size=42+(s&31),c=cosf(s%43),b=sinf(s%43);
            float h=12+((s>>8)&15);
            float t=SDL_clamp((age-12-k*.78f)*.21f,0.f,1.f);
            if(t<=0)continue;
            PanelPoint p={x,ground_height(x,z)+h+k*k*1.35f+90*(1-t*t),z};
            PanelPoint axes[]={{c*size,0,b*size},{-b*38,0,c*38},{0,h,0}};
            slab_mesh(solids+count++,p,axes,cast_flash_shadow(p,size,h),s,W_STONE);
        }
    }
    wing_slabs(&count);
    draw_headers(&count);
    slab_stats.shadows=optical_count[CAST_SHADOW];
    // Keep room for the contact geometry and the landing cloud. The last
    // cosmetic particle layers yield first during dense chain reactions.
    if(city_stats.groups && count)
        fx_count=SDL_min(fx_count,800-8*SDL_min(count,72));
    qsort(solids,count,sizeof *solids,compare_solids);
    for(int i=0;i<count && fx_count<840;i++)draw_solid(solids+i);
    for(int i=0;i<32;i++)if(heaps[i].life && ruins[i].box.levels)
        ruin_clouds(ruins+i,collapse_age(render_anim_turn,heaps[i].birth));
    for(int i=0;i<32;i++)if(heaps[i].life && ruins[i].box.levels)
        ruin_silt(ruins+i,collapse_age(render_anim_turn,heaps[i].birth));
    draw_floor_fires();
    fx_depth=0;
}
