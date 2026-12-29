// SPDX-License-Identifier: GPL-2.0-or-later
// The face number distinguishes opposite walls even at thin corners.
// World coordinates keep a mark continuous across both halves of a quad.
enum { BULLET_MARKS=96, FACADE_MARKS=32, SCAR_LIMIT=BULLET_MARKS+FACADE_MARKS };
static unsigned front_cursor_wall;
static float wall_energy[FACADE_MARKS];
typedef struct {
    PanelPoint p;
    unsigned face,version,seed;
    int owner,kind,hits;
    Uint32 stamp,fracture,spread;
} Scar;
static Scar scars[SCAR_LIMIT];
static Uint8 scar_pending[65536];
typedef struct {float dx,dz,angle,limit;unsigned seed;} ShardPath;
typedef struct {Scar origin;int hot;ShardPath path[13];} Spall;
static Spall spall[32];
static unsigned scar_cursor,fixture_step,spall_cursor;
static int scar_drawn,scar_chips,scar_hits,scar_facets,scar_glints;
static PanelPoint fixture_anchor;
static int fixture_slot;
static void reset_scars(void){
    memset(scar_pending,0,sizeof scar_pending);
    memset(scars,0,sizeof scars);
    memset(spall,0,sizeof spall);
    front_cursor_wall=0;
    scar_cursor=fixture_step=spall_cursor=0;
    fixture_slot=-1;
}
static Scar *stamp_scar(int owner,unsigned face,int kind,PanelPoint p,Uint32 now){
    Scar *best=NULL;
    float limit=52*52;
    for(int i=0;i<BULLET_MARKS;i++){
        Scar *s=scars+i;
        if(s->owner!=owner || s->face!=face || s->version!=generation[owner])continue;
        float x=p.x-s->p.x,y=p.y-s->p.y,z=p.z-s->p.z,d=x*x+y*y+z*z;
        if(d<limit){best=s;limit=d;}
    }
    if(!best){
        best=scars+scar_cursor++%BULLET_MARKS;
        *best=(Scar){p,face,generation[owner],mix_citizen(31*face+scar_cursor),owner,kind,0,now,0,0};
    }
    best->stamp=now;
    if(best->hits<5){
        best->hits++;
        if(best->hits==4)best->fracture=now;
        if(best->hits==5)best->spread=now;
        if(best->hits>=4 && face>=65536 && face<131072)scar_pending[face-65536]=1;
    }
    return best;
}
// Keep the existing 16-turn flight and five turns of ground contact.
// The first arc ends on the terrain, then the fragments lose tangential
// speed under friction. Cache the static collision sweep once per launch.
typedef struct {float range,fan,lift,grip,hop,spin;} ShardMaterial;
static ShardMaterial shard_material(int kind){
    if(kind==W_GLASS || kind==W_NEON)return (ShardMaterial){1.f,1.f,170,.56f,3.8f,10};
    if(kind==W_METAL || kind==W_BOARD)return (ShardMaterial){1.23f,.65f,205,.82f,5.f,14};
    return (ShardMaterial){.67f,.83f,94,.22f,2.4f,5};
}
typedef struct {float travel,rise,fall,turn;} ShardPose;
static ShardPose shard_pose(ShardMaterial m,int hot,float t){
    float u=SDL_clamp(t/16,0.f,1.f),slide=SDL_clamp((t-16)/5,0.f,1.f);
    float bounce=SDL_clamp(t-16,0.f,m.hop);
    // Integrate linearly decreasing speed until the fragment stops.
    float skid=m.grip*(5.f/16)*slide*(1-.5f*slide);
    float rise=m.lift*(hot?2.3f:1)*u*(1-u)+1.9f*bounce*(m.hop-bounce);
    return (ShardPose){u+skid,rise,u*u,m.spin*(u+skid)};
}
static int shard_count(const Scar *s){return 3+2*SDL_clamp(s->hits,0,5);}
// A two-sided facet catches a thin strip of sky as it turns past the
// camera. Use the same projected tilt for its width and its reflection.
// The billboard carries the light, with no extra particles or random calls.
typedef struct {float width,shade,glint;} ShardLight;
static ShardLight shard_light(int kind,float angle,int yaw,float t,int hot){
    int glass=kind==W_GLASS || kind==W_NEON;
    if(!glass && kind!=W_METAL && kind!=W_BOARD)return (ShardLight){.79f,1,0};
    float tilt=angle+(yaw&65535)*(6.28318530718f/65536);
    float facing=fabsf(cosf(tilt));
    float light=cosf(tilt-.55f);
    light*=light;light*=light;light*=light;
    if(glass)light*=light;
    // Let incandescent fragments cool before the first reflection, then
    // fade back to the loose chip's base colour during the short skid.
    float fade=SDL_clamp((21-t)/5,0.f,1.f);
    if(hot)fade*=SDL_clamp((t-9)/2,0.f,1.f);
    return (ShardLight){.28f+.47f*facing,1-fade*(.53f-.35f*facing),
                        fade*light*(glass?.94f:.71f)};
}
static void light_shard(Billboard *chip,ShardLight light){
    for(int k=0;k<3;k++)
        chip->color[k]=chip->color[k]*light.shade+light.glint;
    chip->color[3]+=light.glint*(1-chip->color[3]);
}
static void launch_spall(Scar s,float nx,float nz,int hot){
    int slot=spall_cursor++%SDL_arraysize(spall);
    Spall *burst=spall+slot;
    burst->origin=s;burst->hot=hot;
    memset(loose+SCAR_CHIPS+slot*13,0,13*sizeof *loose);
    ShardMaterial m=shard_material(s.kind);
    float bearing=atan2f(nz,nx),end=shard_pose(m,hot,21).travel;
    for(int j=0;j<shard_count(&s);j++){
        unsigned h=mix_citizen(s.seed+43*j+71*s.hits);
        float a=bearing+((int)(h%277)-138)*.01f*m.fan;
        float d=(35+((h>>9)&127))*m.range*(hot?2.6f:1);
        float dx=d*cosf(a),dz=d*sinf(a);
        float limit=end*sweep_piece(s.p,dx*end,dz*end,0,0,s.owner);
        burst->path[j]=(ShardPath){dx,dz,a,limit,h};
    }
}
static const SampleVertex *contact_face(PanelPoint,PanelPoint *);
static int mark_contact(PanelPoint end,Uint32 now,int spark){
    PanelPoint p;
    const SampleVertex *v=contact_face(end,&p);
    if(!v)return 0;
    int owner=v->world[3];
    // A native spark can accompany a trace. Suppress duplicate fragments.
    if(spark)for(int i=0;i<BULLET_MARKS;i++){
        Scar *s=scars+i;
        if(s->owner!=owner || s->face!=v->face || s->version!=generation[owner])continue;
        float x=p.x-s->p.x,y=p.y-s->p.y,z=p.z-s->p.z;
        if(abs((Sint32)(now-s->stamp))<=512 && x*x+y*y+z*z<52*52)return 1;
    }
    Scar *s=stamp_scar(owner,v->face,v->kind,p,now);
    float x=p.x-walls[owner].x,z=p.z-walls[owner].z;
    float len=SDL_max(1.f,hypotf(x,z));
    launch_spall(*s,x/len,z/len,0);
    return 1;
}
static void scar_fixture(void){
    static const int times[]={76,116,156,194};
    if(fixture_step>=4 || frames<times[fixture_step])return;
    for(int i=0;i<triangles;i++){
        SampleVertex *v=hi_vertices+3*i;
        if(v->world[3]!=75 || v->face!=65536+3125)continue;
        // Use the real mesh for both the test endpoint and the material lookup.
        float a=fixture_step==3?.11f:.49f,b=fixture_step==3?.77f:.22f;
        float p[3];
        for(int k=0;k<3;k++)p[k]=a*v[0].world[k]+b*v[1].world[k]+(1-a-b)*v[2].world[k];
        PanelPoint pt={p[0],p[1],p[2]};
        if(!fixture_step)fixture_anchor=pt;
        record_trace(-5200-fixture_step,RUBY,(PanelPoint){pt.x+1050,pt.y-200,pt.z+1280},pt);
        fixture_step++;
        return;
    }
}
// Hidden London probe only. Use the original mesh target, not the live
// mark, and the engine's full point path, not project_piece. Compare with
// the actual GLSL uniform, whose index follows the visible face order.
static void check_scar_anchor(int slot){
    if(slot<0 || slot>=scar_drawn || !fixture_step)return;
    struct EnginePoint ref={.X3d=lrintf(fixture_anchor.x)-engn_xc,
                            .Y3d=lrintf(fixture_anchor.y),
                            .Z3d=lrintf(fixture_anchor.z)-engn_zc};
    transform_point(&ref);
    char name[32];snprintf(name,sizeof name,"scars[%d]",slot);
    int location=glGetUniformLocation(hi_program,name);
    GLfloat mark[4]={0};
    if(location>=0)glGetUniformfv(hi_program,location,mark);
    const Scar *s=scars;
    int match=location>=0 && s->owner==75 && s->face==65536+3125 &&
        mark[0]==s->p.x && mark[1]==s->p.y && mark[2]==s->p.z && mark[3]==s->hits;
    fprintf(stderr,"GL scar anchor frame=%d ref=%ld,%ld gpu=%d point=%.6f,%.6f,%.6f camera=%d,%d,%d\n",
            frames,(long)ref.pp.X,(long)ref.pp.Y,match,mark[0],mark[1],mark[2],
            (int)engn_xc,(int)engn_yc,(int)engn_zc);
}
static void gap_mark(const Scar *,float *,float *);
static void prepare_scars(void){
    scar_drawn=scar_hits=0;
    if(!fx_active || !material_count)return;
    if(scar_test && !breach_test && !frontage_test)scar_fixture();
    for(int i=0;i<32;i++){
        Trace *t=trails+i;
        if(!t->style || t->marked || render_anim_turn-t->seen>=768)continue;
        t->marked=mark_contact(t->to,t->start,0);
    }
    for(int i=0;i<64;i++){
        Pulse *e=pulses+i;
        if(e->kind!=STRIKE_FX || e->id>=0 || !e->life || e->marked || render_anim_turn-e->birth>512)continue;
        e->marked=mark_contact((PanelPoint){e->x,e->y,e->z},e->birth,1);
    }
    // Only upload marks on submitted faces. Each triangle carries a small
    // range so untouched buildings never scan the global history per pixel.
    GLfloat data[SCAR_LIMIT][4],details[SCAR_LIMIT][4];
    int offsets[SCAR_LIMIT],ends[SCAR_LIMIT];
    memset(offsets,-1,sizeof offsets);
    for(int i=0;i<triangles && (scar_cursor || front_cursor_wall);i++){
        SampleVertex *v=hi_vertices+3*i;
        int owner=v->world[3];
        if(!owner)continue;
        for(int j=0;j<SCAR_LIMIT;j++){
            Scar *s=scars+j;
            if(owner!=s->owner || s->face!=v->face || s->version!=generation[owner])continue;
            if(offsets[j]<0){
                offsets[j]=scar_drawn;
                for(int k=j;k<SCAR_LIMIT;k++){
                    Scar *m=scars+k;
                    if(m->owner!=owner || m->face!=v->face || m->version!=generation[owner])continue;
                    float age=SDL_min(192.f,(render_anim_turn-m->stamp)/256.f);
                    int n=scar_drawn++;
                    data[n][0]=m->p.x;data[n][1]=m->p.y;data[n][2]=m->p.z;data[n][3]=m->hits;
                    details[n][0]=age;details[n][1]=m->seed%97;details[n][2]=m->kind;details[n][3]=k<BULLET_MARKS?0:wall_energy[k-BULLET_MARKS];
                    if(k<BULLET_MARKS)gap_mark(m,data[n],details[n]);
                    scar_hits+=m->hits;
                }
                ends[j]=scar_drawn;
            }
            for(int k=0;k<3;k++){v[k].marks[0]=offsets[j];v[k].marks[1]=ends[j];}
            break;
        }
    }
    if(scar_drawn){
        glUniform4fv(glGetUniformLocation(hi_program,"scars[0]"),scar_drawn,data[0]);
        glUniform4fv(glGetUniformLocation(hi_program,"scarInfo[0]"),scar_drawn,details[0]);
        if(scar_test)fixture_slot=offsets[0];
    }
}
static void draw_scar_chips(void){
    scar_chips=scar_facets=scar_glints=0;
    for(int i=0;i<32 && spall_cursor && fx_count<760;i++){
        Scar *s=&spall[i].origin;
        if(!s->owner || generation[s->owner]!=s->version ||
           fabsf(s->p.x-engn_xc)>9500 || fabsf(s->p.z-engn_zc)>9500)continue;
        float age=(render_anim_turn-s->stamp)/256.f;

        int glass=s->kind==W_GLASS || s->kind==W_NEON;
        int metal=s->kind==W_METAL || s->kind==W_BOARD;
        ShardMaterial material=shard_material(s->kind);
        for(int j=0;j<shard_count(s);j++){
            ShardPath path=spall[i].path[j];
            unsigned h=path.seed;
            float t=age-j*.44f;
            if(t<=0)continue;
            ShardPose pose=shard_pose(material,spall[i].hot,t);
            float d=SDL_min(path.limit,pose.travel);
            PanelPoint p=s->p;
            p.x=SDL_clamp(p.x+d*path.dx,1.f,32510.f);
            p.z=SDL_clamp(p.z+d*path.dz,1.f,32510.f);
            int color=glass?(j%3?0x8bc4d8:0xe9ffff):metal?0x8597a8:0x9d8c7d;
            if(t>=21){
                loose_chip(SCAR_CHIPS+i*13+j,s->stamp,t-21,p,h,overall_scale*(.004f+.0013f*((h>>17)&3)),color);
                continue;
            }
            float ground=ground_height(p.x,p.z)+3;
            p.y=SDL_max(p.y,ground);
            p.y+=pose.fall*(ground-p.y)+pose.rise;
            struct ShEnginePoint pt=project_piece(p);
            fx_depth=SDL_clamp(128+pt.Depth/48-2,2,254);
            float r=SDL_max(1.f,overall_scale*(.004f+.0017f*((h>>17)&3))*(1+.18f*s->hits));
            int before=fx_count;
            float angle=path.angle+pose.turn,u=SDL_min(1.f,t/16);
            ShardLight light=shard_light(s->kind,angle,slab_yaw,t,spall[i].hot);
            mote(pt.X,pt.Y,r,r*light.width,glass?24:3,angle,0,
                 spall[i].hot && u<.56f?(u<.26f?0xffef99:0xff7725):color,1-.36f*u);
            if(fx_count>before && (glass || metal)){
                light_shard(&motes[before],light);
                scar_facets++;scar_glints+=light.glint>.45f;
            }
            if(fx_count>before){
                float rest=overall_scale*(.004f+.0013f*((h>>17)&3));
                float slide=SDL_clamp((t-16)/5,0.f,1.f);
                shard_contact(p,ground,r+slide*(rest-r),0);
                scar_chips++;
            }
        }
    }
    fx_depth=0;
}
static void report_scars(void){
    // The terrain pass may be reused on intervening frames. Sample the
    // last uploaded slot and both projections at presentation time.
    if(!breach_test && !frontage_test)check_scar_anchor(fixture_slot);
    Scar *first=scars+(frontage_test?BULLET_MARKS:0);
    struct ShEnginePoint pt={0};if(scar_drawn)pt=project_piece(first->p);
    if(scar_test && !breach_test && !frontage_test)
        fprintf(stderr,"GL facets frame=%d active=%d glints=%d yaw=%d\n",frames,scar_facets,scar_glints,slab_yaw);
    fprintf(stderr,"GL scars frame=%d sites=%d hits=%d chips=%d first=%d material=%d x=%d y=%d world=%d,%d,%d\n",
            frames,scar_drawn,scar_hits,scar_chips,first->hits,first->kind,pt.X,pt.Y,(int)first->p.x,(int)first->p.y,(int)first->p.z);
}
