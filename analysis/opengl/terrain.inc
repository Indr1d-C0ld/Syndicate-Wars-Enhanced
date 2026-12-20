// SPDX-License-Identifier: GPL-2.0-or-later
#include "engincam.h"
#include "enginsngobjs.h"
extern void __real_draw_object_face3d_textrd(ushort);
extern void __real_draw_object_face4d_textrd(ushort);
typedef void (*DrawFunc)(ushort);
// Opaque mode-5 tiles and building faces. Capture the port's projected triangles, page UVs
// and vertex lighting, then replay their visible samples in painter order.
extern ushort buckets[BUCKETS_COUNT];
extern int stat_drawexec_faces;
extern void __real_draw_drawlist_2(void);
extern void __real_draw_floor_tile1a(ushort);
extern void __real_draw_floor_tile1b(ushort);
extern void __real_trigpoly(struct PolyPoint*,struct PolyPoint*,struct PolyPoint*);
#include "poly_gp.h"
// Each projected triangle is split at the middle vertex. The shader does
// coverage and interpolation in the same fixed-point units as the port.
// No floating-point interpolation of palette indices.
static const char *ground_v =
"#version 330 core\n"
"layout(location=0) in ivec4 rect; layout(location=1) in ivec4 edges;"
"layout(location=2) in uvec4 base; layout(location=3) in uvec4 horizontal;"
"layout(location=4) in uvec4 vertical; layout(location=5) in ivec4 info;"
"uniform vec2 size; flat out ivec4 e,m; flat out uvec4 b,dx,dy;"
"void main(){int i=gl_VertexID;"
"vec2 p=vec2((i&1)==0?rect.x:rect.z,(i&2)==0?rect.y:rect.w);"
"gl_Position=vec4((p/size)*2.-1.,0.,1.);"
"e=edges;m=info;b=base;dx=horizontal;dy=vertical;}";
static const char *ground_f =
"#version 330 core\n"
"uniform usampler2D pages,fade; flat in ivec4 e,m; flat in uvec4 b,dx,dy;"
"layout(location=0) out uvec4 result;"
// Unpack the low and high halves before multiplication to preserve carries
// on GL 3.3, which lacks 64-bit integer arithmetic.
"uvec4 limbs(uvec4 v){return uvec4(v.y&65535u,v.y>>16,v.z&65535u,v.z>>16);}"
"void main(){ivec2 p=ivec2(gl_FragCoord.xy);int y=p.y-m.z;"
"int left=(e.x+e.z*y)>>16; int right=(e.y+e.w*y)>>16;"
"if(p.x<left || p.x>=right) discard;"
"uint x=uint(p.x-left),v=uint(p.y-m.w);"
"uvec4 t=limbs(b)+v*limbs(dy)+x*limbs(dx);"
"t.x+=((b.x&255u)+v*(dy.x&255u))>>8;"
"t.y+=t.x>>16;t.z+=t.y>>16;t.w+=t.z>>16;"
"uint row=(b.w+v*dy.w+x*dx.w+(t.w>>16))&255u;"
"int c=int(texelFetch(pages,ivec2(int(t.z&255u),int(row)+256*m.x),0).r);"
"int light=min(int((t.x>>8)&255u),63);"
"uint index=texelFetch(fade,ivec2(c,light),0).r;"
"result=uvec4(index,m.y&255,m.y>>8,255);}";
typedef struct {int rect[4],edges[4],base[4],dx[4],dy[4],info[4];} Vertex;
static int triangles;
typedef struct {int x0,y0,x1,y1,active,offset; DrawFunc draw;} Box;
static Vertex *vertices;
static Box *boxes;
static unsigned char *pixels, *reference;
static int allow_breach;
static int collecting, ready, invalid_tile, count, pages_used, tw,th, capacity;
static GLuint ground, mesh, buffer, fbo, target, pages, fade;
static unsigned samples, differences, replayed, cpu_tiles;
static int compare_ground, buildings, cursor, total;
static unsigned faces, cpu_faces, face_samples, uploads;
static ubyte cache[6][65536], fade_cache[256*64];
static int cached, fade_valid;
#include "facades.inc"
#include "supersample.inc"
#include "contact.inc"
#include "breakage.inc"
#include "frontage.inc"

static int init_ground(int width,int height)
{
    if(!ground){
        ground=program(ground_v,ground_f,0);
        if(!ground) return 0;
        glGenFramebuffers(1,&fbo);
        glGenTextures(1,&target);glGenTextures(1,&pages);glGenTextures(1,&fade);
        glGenVertexArrays(1,&mesh);glBindVertexArray(mesh);
        glGenBuffers(1,&buffer);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        for(int i=0;i<6;i++){
            glEnableVertexAttribArray(i);
            glVertexAttribIPointer(i,4,i>=2 && i<=4?GL_UNSIGNED_INT:GL_INT,
                sizeof(Vertex),(void*)(size_t)(i*4*sizeof(int)));
            glVertexAttribDivisor(i,1);
        }
        glUseProgram(ground);sampler(ground,"pages",0);sampler(ground,"fade",1);
        bind2(0,pages);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,256,256*VEC_TMAP_LIMIT,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,NULL);
        bind2(1,fade);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,256,64,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,NULL);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    if(width!=tw || height!=th){
        void *next=realloc(pixels,(size_t)width*height*3);
        if(!next) return 0;
        pixels=next;tw=width;th=height;
        bind2(2,target);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,tw,th,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    }
    return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
}

void __wrap_trigpoly(struct PolyPoint *a,struct PolyPoint *b,struct PolyPoint *c)
{
    if(vehicle_layer){paint_triangle(a,b,c);return;}
    if(tracing_shadow){record_shadow(a,b,c);return;}
    if(!collecting){ __real_trigpoly(a,b,c); return; }
    int page=0;
    while(page<6 && vec_tmap[page]!=vec_map) ++page;
    if(vec_mode!=5 || !vec_map || page>=6 || count+2>capacity*4 || (ssaa && triangles>=2*capacity)){invalid_tile=1;return;}
    if(a->X<0 || b->X<0 || c->X<0 || a->Y<0 || b->Y<0 || c->Y<0 ||
       a->X>=tw || b->X>=tw || c->X>=tw || a->Y>=th || b->Y>=th || c->Y>=th){
        // The visibility mask needs the base triangle ID even when the
        // projected breach straddles the viewport. Clip in the rasterizer.
        if(!allow_breach){invalid_tile=1;return;}
    }
    if(!gpoly_reorder_input_points(&a,&b,&c)) return;
    struct gpoly_state st={0};
    gpoly_init_state(&st,a,b,c);
    gpoly_sta_md05(&st);
    pages_used|=1<<page;
    Box *box=&boxes[collecting];
    struct PolyPoint *points[]={a,b,c};
    int layer=find_material(page,points);
    int kind=layer>=0?materials[layer].kind:W_AUTO;
    float depthTag=SDL_min(wall_depth,254.f);
    if(fx_active && !wall_depth && page==0 && layer>=0){
        Material m=materials[layer];
        if((m.x==32 && m.y==32) || (m.x==64 && m.y==64) ||
           (m.x==128 && m.y==64))depthTag=255;
    }
    if(wall_owner && things[wall_owner].SubType==SubTT_BLD_BILLBOARD)kind=W_NEON;
    if(!kind)kind=W_STONE;
    if(surface_test && wall_owner==75)kind=surface_test;
    if(wall_owner && kind==W_GLASS){
        glazed[wall_owner]=1;wall_glass++;
        wall_damage=-fabsf(wall_damage);
    }
    for(int i=0;i<3;i++){
        struct PolyPoint *p=points[i];
        if(ssaa) hi_vertices[3*triangles+i]=(SampleVertex){
            p->X,p->Y,p->U/65536.f,p->V/65536.f,p->S/65536.f,page,0,0,layer,depthTag,wall_damage,wall_seed,0,0,0,kind,0,0,0,0,{0},{0},{0},{0},0,{0},{0},{0}};
        if(ssaa && layer>=0){
            Material m=materials[layer];
            hi_vertices[3*triangles+i].s=(p->U/65536.f-m.x)/m.w;
            hi_vertices[3*triangles+i].t=(p->V/65536.f-m.y)/m.h;
        }
        if(p->X<box->x0) box->x0=p->X;
        if(p->Y<box->y0) box->y0=p->Y;
        if(p->X>box->x1) box->x1=p->X;
        if(p->Y>box->y1) box->y1=p->Y;
    }
    triangles++;
    for(int half=0;half<2;half++){
        int y0=half?b->Y:a->Y, y1=half?c->Y:b->Y;
        if(y0>=y1 || y1<=0 || y0>=th) continue;
        int split_left=st.var_134>=0;
        int middle=half && split_left;
        struct gpoly_blends blend=middle?st.bldB:st.bldA;
        int long_edge=(unsigned)st.ptA.X_prc+(unsigned)(y0-a->Y)*st.ratioCA_X2Y;
        int short_edge=half?st.ptB.X_prc:st.ptA.X_prc;
        int slope=half?st.ratioCB_X2Y:st.ratioBA_X2Y;
        Vertex *out=&vertices[count++];
        *out=(Vertex){
            .rect={box->x0,y0,box->x1,y1},
            .edges={split_left?short_edge:long_edge,split_left?long_edge:short_edge,
                    split_left?slope:st.ratioCA_X2Y,split_left?st.ratioCA_X2Y:slope},
            .base={blend.B[1]&255,blend.B[2],blend.B[0],(blend.B[1]>>8)&255},
            .info={page,collecting,y0,middle?b->Y:a->Y}
        };
        memcpy(out->dx,st.incB.S,sizeof out->dx);
        memcpy(out->dy,middle?st.incC.S:st.incD.S,sizeof out->dy);
    }
}

// Restore map coordinates on the original projected building vertices.
// The light pass runs after collection so it also reaches earlier faces.
static void capture_wall_points(int obj,int face,int corners,int first){
    if(!wall_owner || obj<0 || obj>=next_object)return;
    struct SingleObject *o=game_objects+obj;
    int hits=0;
    for(int k=0;k<corners;k++){
        int id=corners==4?game_object_faces4[face].PointNo[k]:game_object_faces3[face].PointNo[k];
        if(id<0 || id>=next_object_point)continue;
        struct SinglePoint v=game_object_points[id];
        struct SpecialPoint screen=game_screen_point_pool[v.PointOffset];
        for(int j=first*3;j<triangles*3;j++){
            SampleVertex *sv=hi_vertices+j;
            if(sv->x!=screen.X+dword_176D00 || sv->y!=screen.Y+dword_176D04 || sv->world[3])continue;
            sv->world[0]=o->MapX+v.X;sv->world[1]=o->OffsetY+v.Y;sv->world[2]=o->MapZ+v.Z;
            sv->world[3]=wall_owner;sv->face=face+(corners==4?65536:0);hits++;
        }
    }
    if(hits!=3*(triangles-first))
        for(int j=first*3;j<triangles*3;j++)hi_vertices[j].world[3]=0;
}
static void collect(void)
{
    scan_facades();
    int saved=stat_drawexec_faces;
    ubyte mode=vec_mode, colour=vec_colour, *map=vec_map;
    cursor=total=0;triangles=0;count=0;pages_used=0;
    memset(boxes,0,capacity*sizeof(Box));
    for(int n=BUCKETS_COUNT-1;n>=0;n--){
        int limit=BUCKET_ITEMS_MAX;
        for(int j=buckets[n];j && limit--;j=game_draw_list[j].Child){
            struct DrawItem *item=&game_draw_list[j];
            ushort off=item->Offset;
            DrawFunc draw;
            int eligible,obj=-1;
            if(item->Type==DrIT_Unkn4 || item->Type==DrIT_Unkn6){
                draw=item->Type==DrIT_Unkn4?__real_draw_floor_tile1a:__real_draw_floor_tile1b;
                if(!off || off>=next_floor_tile){count=0;goto done;}
                struct FloorTile *t=&game_floor_tiles[off];
                eligible=t->Flags==5 && !t->TearAround && t->Texture;
            }else if(buildings && (item->Type==DrIT_ObFace3Txtr || item->Type==DrIT_Unkn10)){
                struct SingleObjectFace3 *f=&game_object_faces3[off];
                draw=__real_draw_object_face3d_textrd;
                obj=f->Object;
                eligible=f->Flags==5 && f->Texture && !(f->GFlags&(FGFlg_Unkn04|FGFlg_Unkn02));
            }else if(buildings && item->Type==DrIT_ObFace4Txtr){
                struct SingleObjectFace4 *f=&game_object_faces4[off];
                draw=__real_draw_object_face4d_textrd;
                obj=f->Object;
                eligible=f->Flags==5 && f->Texture && !(f->GFlags&(FGFlg_Unkn04|FGFlg_Unkn02));
            }else continue;
            // Sequence numbers also distinguish repeated uses of a face.
            int id=++total;
            if(id>=capacity || id>65535){count=0;goto done;}
            boxes[id]=(Box){tw,th,0,0,0,off,draw};
            if(!eligible) continue;
            int start=count, prior=triangles;
            select_wall(obj,n,off,item->Type==DrIT_ObFace4Txtr?4:3);
            collecting=id;invalid_tile=0;
            allow_breach=ssaa && wall_owner && item->Type==DrIT_ObFace4Txtr &&
                (scar_pending[off] || (partials[off].owner==wall_owner &&
                 partials[off].version==generation[wall_owner] && partials[off].planned));
            draw(off);
            collecting=0;
            if(invalid_tile){count=start;triangles=prior;}
            else if(start<count){
                boxes[id].active=1;
                if(ssaa && wall_owner)capture_wall_points(obj,off,item->Type==DrIT_ObFace4Txtr?4:3,prior);
                if(ssaa && item->Type==DrIT_ObFace4Txtr)break_panel(obj,off,prior,triangles);
            }
        }
    }
done:
    stat_drawexec_faces=saved;vec_mode=mode;vec_colour=colour;vec_map=map;
}

static int render_ground(void)
{
    if(next_floor_tile<=1 || !vec_screen || vec_window_width<=0 || vec_window_height<=0 ||
       vec_window_width>vec_screen_width || vec_window_width>2560 || vec_window_height>1440) return 0;
    buildings=getenv("SWFX_GL_BUILDINGS") && game_perspective!=ProjM_IsomObjWirefr
        && game_perspective!=ProjM_IsomSimpLight;
    if(capacity<next_draw_item){
        int n=next_draw_item+128;
        Vertex *v=malloc(n*4*sizeof(Vertex));
        Box *b=malloc(n*sizeof(Box));
        if(!v || !b){free(v);free(b);return 0;}
        if(ssaa){
            SampleVertex *hi=malloc(6*n*sizeof(*hi));
            if(!hi){free(v);free(b);return 0;}
            free(hi_vertices);hi_vertices=hi;
        }
        free(vertices);free(boxes);boxes=b;vertices=v;capacity=n;
    }
    if(!init_ground(vec_window_width,vec_window_height)) return -1;
    if(ssaa && !attempted) load_materials();
    collect();
    if(!count) return 0;
    glViewport(0,0,tw,th);
    glUseProgram(ground);glBindVertexArray(mesh);
    glUniform2f(glGetUniformLocation(ground,"size"),tw,th);
    bind2(0,pages);
    uploads=0;
    for(int i=0;i<6;i++) if((pages_used&(1<<i)) &&
        (!(cached&(1<<i)) || memcmp(cache[i],vec_tmap[i],65536))){
        memcpy(cache[i],vec_tmap[i],65536);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,i*256,256,256,GL_RED_INTEGER,GL_UNSIGNED_BYTE,cache[i]);
        cached|=1<<i;uploads+=65536;
    }
    bind2(1,fade);
    if(!fade_valid || memcmp(fade_cache,pixmap.fade_table,sizeof fade_cache)){
        memcpy(fade_cache,pixmap.fade_table,sizeof fade_cache);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,64,GL_RED_INTEGER,GL_UNSIGNED_BYTE,fade_cache);
        fade_valid=1;uploads+=sizeof fade_cache;
    }
    glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glBufferData(GL_ARRAY_BUFFER,count*sizeof(Vertex),vertices,GL_STREAM_DRAW);
    const GLuint clear[]={0,0,0,0};
    glClearBufferuiv(GL_COLOR,0,clear);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,count);
    // FBO y=0 corresponds to the top of the CPU buffer by construction.
    glReadPixels(0,0,tw,th,GL_RGB_INTEGER,GL_UNSIGNED_BYTE,pixels);
    if(glGetError()!=GL_NO_ERROR) return -1;
    if(ssaa){
        hi_ready=render_hi();
        if(!hi_ready){
            fprintf(stderr,"GL SSAA disabled after geometry error\n");
            ssaa=0;
        }
    }
    return 1;
}

static void draw_tile(ushort off,DrawFunc original,int face)
{
    if(!ready){original(off);return;}
    int id=++cursor;
    if(id>total || boxes[id].draw!=original || boxes[id].offset!=off || !boxes[id].active){
        if(face) cpu_faces++; else cpu_tiles++;
        original(off);return;
    }
    if(compare_ground) {
        ubyte *dest=vec_screen;
        vec_screen=reference;
        original(off);
        vec_screen=dest;
    }
    else stat_drawexec_faces+=original==__real_draw_object_face3d_textrd?1:2;
    Box b=boxes[id];
    unsigned before=differences;
    if(face) faces++; else replayed++;
    for(int y=b.y0<0?0:b.y0;y<b.y1 && y<th;y++){
        ubyte *row=vec_screen+y*vec_screen_width;
        const ubyte *data=pixels+3*y*tw;
        for(int x=b.x0<0?0:b.x0;x<b.x1 && x<tw;x++){
            const ubyte *p=data+3*x;
            if((p[1]+256*p[2])!=id) continue;
            if(compare_ground){samples++;face_samples+=face;differences+=(reference[y*vec_screen_width+x]!=p[0]);}
            row[x]=p[0];
        }
    }
    if(compare_ground && before!=differences && getenv("SWFX_GL_TRACE"))
        fprintf(stderr,"tile %u [%d,%d to %d,%d] diff=%u\n",id,b.x0,b.y0,b.x1,b.y1,differences-before);
}
void __wrap_draw_floor_tile1a(ushort id){draw_tile(id,__real_draw_floor_tile1a,0);}
void __wrap_draw_floor_tile1b(ushort id){draw_tile(id,__real_draw_floor_tile1b,0);}
void __wrap_draw_object_face3d_textrd(ushort id){
    if(ready && buildings) draw_tile(id,__real_draw_object_face3d_textrd,1);
    else __real_draw_object_face3d_textrd(id);
}
void __wrap_draw_object_face4d_textrd(ushort id){
    if(ready && buildings) draw_tile(id,__real_draw_object_face4d_textrd,1);
    else __real_draw_object_face4d_textrd(id);
}
void __wrap_draw_drawlist_2(void)
{
    static int passes;
    hi_ready=0;
    if(!terrain || !context){__real_draw_drawlist_2();return;}
    int result=render_ground();
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    if(result<0){
        fprintf(stderr,"GL terrain disabled after FBO or GL error\n");terrain=0;
    }
    ready=result>0;
    compare_ground=ready && verify && (passes%60==0);
    if(compare_ground) {
        free(reference);
        reference=calloc(th,vec_screen_width);
        if(!reference) compare_ground=0;
    }
    face_samples=faces=cpu_faces=samples=differences=replayed=cpu_tiles=0;
    memset(reserved_blast,0,sizeof reserved_blast);
    reserved_count=swapped_flames=0;
    begin_actors();
    begin_shadows(pixels);
    __real_draw_drawlist_2();
    if(hi_ready) mark_visible();
    finish_actors();
    prepare_fx();
    if(hi_ready && lighting) upload_lighting();
    else flash_count=0;
    if(ready && (!passes || compare_ground))
        fprintf(stderr,"GL terrain pass=%d triangles=%d tiles=%u cpu_tiles=%u index differences=%u/%u\n",
            passes,triangles,replayed,cpu_tiles,differences,samples);
    if(ready && (!passes || compare_ground))
        fprintf(stderr,"GL geometry faces=%u cpu_faces=%u face_samples=%u read_bytes=%d texture_bytes=%u\n",
            faces,cpu_faces,face_samples,3*tw*th,uploads);
    if(ready) passes++;
    if(compare_ground && differences) {
        fprintf(stderr,"GL verification failed, reverting terrain to software\n");
        terrain=0;
    }
    ready=0;
}
static void free_ground(void){free(hi_vertices);hi_vertices=NULL;free(reference);reference=NULL;free(pixels);free(vertices);free(boxes);pixels=NULL;vertices=NULL;boxes=NULL;}
