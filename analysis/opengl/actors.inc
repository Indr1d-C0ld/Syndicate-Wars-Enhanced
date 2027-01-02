// SPDX-License-Identifier: GPL-2.0-or-later
#include "thing.h"
#include "people.h"
#include "enginsngobjs.h"
#include "bfsprite.h"
#include "frame_sprani.h"
#include <png.h>

typedef struct {Uint8 index,u,v,layer;} ActorPixel;
typedef struct {int vehicle,type,frame,angle,replace;} Skin;
static Skin skins[127];
static int skin_count,actors_active,person_layer,vehicle_layer;
static GLuint skin_tex,actor_tex;
static ActorPixel *actors;
static Uint8 *backdrop,vehicle3[65536],vehicle4[65536];
static unsigned actor_counts[3],actor_pixels[3];
static int bx,by,bw,bh,left,top,right,bottom;
static int trace_actors,native_heat;
static int prepare_native_heat(void);
static unsigned angle_mask,walk_mask[8];

#include "sprite_upload.inc"
#include "shapes.inc"
#include "vehicles.inc"
static void load_skins(void)
{
    clothing_upload=(SpriteUpload){0};
    pose_upload=(SpriteUpload){0};
    check_uploads=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_MAP_TEST");
    const char *dir=getenv("SWFX_GL_ACTORS");
    if(!dir)return;
    char path[4096],line[512],file[128],kind[16];
    if(snprintf(path,sizeof path,"%s/sprite.txt",dir)>=(int)sizeof path)return;
    FILE *f=fopen(path,"r");
    if(!f)return;
    size_t bytes=128*128*4;
    Uint8 *data=malloc(127*bytes);
    if(!data){fclose(f);return;}
    while(skin_count<127 && fgets(line,sizeof line,f)){
        Skin s={0};
        if(line[0]=='#'||line[0]=='\n')continue;
        if(sscanf(line,"%15s%d%d%d%127s",kind,&s.type,&s.frame,&s.angle,file)!=5 ||
           (strcmp(kind,"persona") && strcmp(kind,"veicolo") && strcmp(kind,"frame")) ||
           s.type< -1 || s.type>255 || s.frame< -1 || s.frame>65535 || s.angle< -1 || s.angle>7 ||
           strchr(file,'/') || strchr(file,'\\') || strstr(file,"..") ||
           snprintf(path,sizeof path,"%s/%s",dir,file)>=(int)sizeof path){
            fprintf(stderr,"GL sprite skipped invalid row: %s",line);continue;
        }
        s.vehicle=!strcmp(kind,"veicolo");s.replace=!strcmp(kind,"frame");
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        int ok=png_image_begin_read_from_file(&im,path);
        im.format=PNG_FORMAT_RGBA;
        if(!ok || im.width!=128 || im.height!=128 ||
           !png_image_finish_read(&im,NULL,data+skin_count*bytes,0,NULL)){
            fprintf(stderr,"GL sprite skipped %s (expected PNG 128x128)\n",file);
        }else skins[skin_count++]=s;
        png_image_free(&im);
    }
    fclose(f);
    if(skin_count){
        glGenTextures(1,&skin_tex);glGenTextures(1,&actor_tex);
        glActiveTexture(GL_TEXTURE12);glBindTexture(GL_TEXTURE_2D_ARRAY,skin_tex);
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,128,128,skin_count,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        actors=malloc(2560*1440*sizeof(*actors));backdrop=malloc(2560*1440);
        if(!actors || !backdrop || glGetError()!=GL_NO_ERROR)skin_count=0;
    }
    load_shapes(dir);
    coachwork=shape_on && getenv("SWFX_GL_CARS");
    if(coachwork && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_DAMAGE_TEST"))
        preview_damage=SDL_clamp(atoi(getenv("SWFX_DAMAGE_TEST")),0,255);
    trace_actors=getenv("SWFX_SPRITE_TRACE")!=NULL;
    fprintf(stderr,"GL sprite layers=%d pack=%s\n",skin_count,dir);
    free(data);
}
static int skin_for(int vehicle,int type,int frame,int angle)
{
    for(int k=0;k<skin_count;k++){
        Skin s=skins[k];
        if(s.vehicle==vehicle && (s.type<0 || s.type==type) &&
           (s.frame<0 || s.frame==frame) && (s.angle<0 || s.angle==angle))
            return k+1;
    }
    return 0;
}
static void begin_actors(void)
{
    memset(spill,0,sizeof spill);
    gun_count=wear_draws=0;
    actors_active=skin_count && hi_ready && vec_screen==lbDisplay.WScreen &&
        vec_screen_width==lbDisplay.GraphicsScreenWidth;
    if(!actors_active)return;
    native_heat=prepare_native_heat();
    shape_count=civil_count=car_count=0;
    memset(car_stats,0,sizeof car_stats);car_damaged=0;
    if(shape_on){start_crowd();memset(shapes,0,hi_w*hi_h*sizeof *shapes);}
    memset(actors,0,hi_w*hi_h*sizeof(*actors));
    memset(actor_counts,0,sizeof actor_counts);
    memset(actor_pixels,0,sizeof actor_pixels);
}
static void snapshot(int x,int y,int w,int h)
{
    bx=x;by=y;bw=w;bh=h;
    left=SDL_max(0,x);top=SDL_max(0,y);
    right=SDL_min(hi_w,x+w);bottom=SDL_min(hi_h,y+h);
    if(left>=right || top>=bottom){bw=0;return;}
    for(int j=top;j<bottom;j++)
        memcpy(backdrop+j*hi_w+left,vec_screen+j*vec_screen_width+left,right-left);
}
static void put_actor(int x,int y,int layer,int u,int v)
{
    int i=y*hi_w+x;
    Uint8 col=vec_screen[y*vec_screen_width+x];
    if(backdrop[i]==col)return;
    actors[i]=(ActorPixel){col,SDL_clamp(u,0,255),SDL_clamp(v,0,255),layer};
}

// Capture the exact rectangle computed from the selected animation parts.
// The original draw still runs once, including selection and hit testing.
extern void __real_SetAlphaScalingData(long,long,long,long,long,long);
void __wrap_SetAlphaScalingData(long x,long y,long w,long h,long dw,long dh)
{
    if(person_layer && dw>0 && dh>0)snapshot(x,y,dw,dh);
    __real_SetAlphaScalingData(x,y,w,h,dw,dh);
}
// Export only on explicit request. A template is a reference for painting
// an individual frame, in the engine's rectangle before HUD or occlusion.
static void export_shape(int type,struct SortSprite s)
{
    static unsigned saved;
    static char seen[65536];
    if(!getenv("SWFX_SPRITE_EXPORT") || !verify || !getenv("SWFX_GL_HIDDEN") ||
       saved>=128 || seen[s.Frame] || left!=bx || top!=by || right!=bx+bw ||
       bottom!=by+bh || bw<=0 || bh<=0 || !last_source || !last_source->format->palette)return;
    SDL_Color *palette=last_source->format->palette->colors;
    Uint8 image[128][128][4];
    int touched=0;
    for(int y=0;y<128;y++)for(int x=0;x<128;x++){
        int dx=left+x*bw/128,dy=top+y*bh/128;
        Uint8 i=vec_screen[dy*vec_screen_width+dx];
        int opaque=i!=backdrop[dy*hi_w+dx];
        if(opaque)memcpy(image[y][x],&palette[i],3);else memset(image[y][x],0,3);
        image[y][x][3]=opaque?255:0;
        touched+=opaque;
    }
    if(touched<128)return;
    char path[128];snprintf(path,sizeof path,"template-%d-%u-%u.png",type,s.Frame,s.Angle);
    png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=128;im.format=PNG_FORMAT_RGBA;
    if(png_image_write_to_file(&im,path,0,image,0,NULL)){saved++;seen[s.Frame]=1;}
}

// At exactly 1:1 the port bypasses SetAlphaScalingData. Reconstruct the
// bounds using the same five packed variant selectors and element offsets.
static void native_bounds(const struct SortSprite *s)
{
    int x0=32767,y0=32767,x1=-32768,y1=-32768;
    for(ushort el=frame[s->Frame].FirstElement;el;el=melement_ani[el].Next){
        struct Element e=melement_ani[el];
        int group=(e.Flags>>4)&31;
        if(group>=5 || (((ushort)s->Scale>>(3*group))&7)!=((e.Flags>>9)&7))continue;
        struct TbSprite *part=(struct TbSprite*)((Uint8*)m_sprites+e.ToSprite);
        if(part<=m_sprites || part>=m_sprites_end)continue;
        int x=s->X+(e.X>>1),y=s->Y+(e.Y>>1);
        x0=SDL_min(x0,x);y0=SDL_min(y0,y);
        x1=SDL_max(x1,x+part->SWidth);y1=SDL_max(y1,y+part->SHeight);
    }
    if(x1>x0 && y1>y0)snapshot(x0,y0,x1-x0,y1-y0);
}
// Unskinned humans still have a native sprite. Reuse the otherwise empty u
// byte of a layer-zero pixel. Never treat a sprite rectangle as a silhouette.
static int heat_source(const struct Thing *t){
    return t && t->Type==TT_PERSON && t->SubType>SubTT_PERS_NONE &&
        t->SubType<SubTT_PERS_COUNT && t->SubType!=SubTT_PERS_MECH_SPIDER &&
        t->Health>0 && !(t->Flag&(TngF_Destroyed|TngF_InVehicle)) &&
        !(t->Flag2&TgF2_ExistsOffMap);
}
static void mark_native_heat(int type){
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
        int i=y*hi_w+x;
        Uint8 col=vec_screen[y*vec_screen_width+x];
        if(col!=backdrop[i])actors[i]=(ActorPixel){col,type,0,0};
    }
}
extern void __real_draw_sort_sprite_frame_pers_v(int);
void __wrap_draw_sort_sprite_frame_pers_v(int id)
{
    if(!actors_active){__real_draw_sort_sprite_frame_pers_v(id);return;}
    struct SortSprite s=game_sort_sprites[id];
    struct Thing *t=(struct Thing*)s.SrcItem;
    int type=t?t->SubType:0;
    // Cycle the actual movement table for a hidden visual test only.
    int cycle=verify && type==SubTT_PERS_AGENT && skin_count && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_SPRITE_WALK");
    ushort original=s.Frame;
    if(cycle && s.Angle<8){
        s.Frame=nstart_ani[1+s.Angle];
        int phase=0;
        while(phase<6 && (walk_mask[s.Angle]&(1u<<phase)))phase++;
        if(phase==6)phase=(frames+2)%6;
        for(int i=0;i<phase;i++)s.Frame=frame[s.Frame].Next;
        game_sort_sprites[id].Frame=s.Frame;
    }
    person_layer=skin_for(0,type,s.Frame,s.Angle);
    if(!person_layer && native_heat && heat_source(t))person_layer=-1;
    bw=0;
    if(person_layer && (overall_scale==256 || !overall_scale || overall_scale>=4096))native_bounds(&s);
    __real_draw_sort_sprite_frame_pers_v(id);
    if(cycle)game_sort_sprites[id].Frame=original;
    int layer=person_layer;person_layer=0;
    if(trace_actors && !layer)fprintf(stderr,"unmapped type=%d frame=%d angle=%d\n",type,s.Frame,s.Angle);
    if(!layer || !bw)return;
    if(layer<0){
        if(trace_actors)fprintf(stderr,"GL native person frame=%d id=%d type=%d box=%d,%d,%d,%d\n",
            frames,t->ThingOffset,type,bx,by,bw,bh);
        mark_native_heat(type);return;
    }
    export_shape(type,s);
    if(shape_on && type==SubTT_PERS_AGENT && (skins[layer-1].replace || combat_on))mark_shape(s,t,0,0);
    if(type==SubTT_PERS_AGENT && s.Angle<8 && skins[layer-1].replace)
        angle_mask|=1u<<s.Angle;
    if(type==SubTT_PERS_AGENT && s.Angle<8 && s.Frame>=1 && s.Frame<=48 &&
       (s.Frame-1)/6==s.Angle && skins[layer-1].replace)
        walk_mask[s.Angle]|=1u<<((s.Frame-1)%6);
    actor_counts[type==SubTT_PERS_AGENT?0:1]++;
    if(trace_actors)fprintf(stderr,"person type=%d frame=%u angle=%u anchor=%d,%d box=%d,%d,%d,%d layer=%d\n",
        type,s.Frame,s.Angle,s.X,s.Y,bx,by,bw,bh,layer);
    int civil=shape_on && ((type>=3 && type<=5) || (type>=9 && type<=11) || (type>=13 && type<=15));
    unsigned style=civil?citizen_style(t):0;
    int modeled=civil && mark_shape(s,t,1,style);
    if(civil){
        civil_count++;
        if(trace_actors)fprintf(stderr,"civil id=%d style=%04x\n",t->ThingOffset,style);
    }
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
        put_actor(x,y,layer,(2*(x-bx)+1)*128/bw,(2*(y-by)+1)*128/bh);
        int i=y*hi_w+x;
        if(civil && !modeled && backdrop[i]!=vec_screen[y*vec_screen_width+x])
            shapes[i]=(Shape){style&255,style>>8,0,1};
    }
}

// Vehicles are rotating meshes. Tag only the face ranges submitted by
// TT_VEHICLE, never other rotating objects sharing the same draw routines.
extern int __real_draw_rot_object(int,int,int,struct SingleObject*,struct Thing*);
int __wrap_draw_rot_object(int x,int y,int z,struct SingleObject *obj,struct Thing *t)
{
    int result=__real_draw_rot_object(x,y,z,obj,t);
    if(skin_count && t->Type==TT_VEHICLE){
        int layer=skin_for(1,t->SubType,t->U.UVehicle.Object,-1);
        if(trace_actors)fprintf(stderr,"vehicle type=%d model=%d layer=%d pos=%d,%d\n",
            t->SubType,t->U.UVehicle.Object,layer,x,z);
        if(layer)car_finish(obj,t);
        if(obj->StartFace+obj->NumbFaces<=65536)memset(vehicle3+obj->StartFace,layer,obj->NumbFaces);
        if(obj->StartFace4+obj->NumbFaces4<=65536)memset(vehicle4+obj->StartFace4,layer,obj->NumbFaces4);
    }
    return result;
}
extern s32 dword_176D00,dword_176D04;
static int corners[4][2],corner_count,wheel[4][2];
static void vehicle_face(ushort id,int n,void (*draw)(ushort))
{
    vehicle_layer=actors_active?(n==3?vehicle3[id]:vehicle4[id]):0;
    if(vehicle_layer){
        current_trim=coachwork?(n==3?trim3[id]:trim4[id]):(Finish){0};
        corner_count=n;
        for(int i=0;i<n;i++){
            int v=n==3?game_object_faces3[id].PointNo[i]:game_object_faces4[id].PointNo[i];
            if(current_trim.side){
                wheel[i][0]=game_object_points[v].Z;
                wheel[i][1]=game_object_points[v].Y;
            }
            struct SpecialPoint p=game_screen_point_pool[game_object_points[v].PointOffset];
            corners[i][0]=p.X+dword_176D00;corners[i][1]=p.Y+dword_176D04;
        }
        actor_counts[2]++;
    }
    draw(id);vehicle_layer=0;
}
extern void __real_draw_object_face3g_textrd(ushort);
extern void __real_draw_object_face4g_textrd(ushort);
void __wrap_draw_object_face3g_textrd(ushort id){vehicle_face(id,3,__real_draw_object_face3g_textrd);}
void __wrap_draw_object_face4g_textrd(ushort id){vehicle_face(id,4,__real_draw_object_face4g_textrd);}

extern void __real_draw_object_face3_reflect(ushort);
extern void __real_draw_object_face4_reflect(ushort);
void __wrap_draw_object_face3_reflect(ushort id){if(!coachwork){__real_draw_object_face3_reflect(id);return;}vehicle_face(id,3,__real_draw_object_face3_reflect);}
void __wrap_draw_object_face4_reflect(ushort id){if(!coachwork){__real_draw_object_face4_reflect(id);return;}vehicle_face(id,4,__real_draw_object_face4_reflect);}

static void paint_triangle(struct PolyPoint *a,struct PolyPoint *b,struct PolyPoint *c)
{
    struct PolyPoint *pt[]={a,b,c};
    int u[3],v[3];
    for(int j=0;j<3;j++){
        int i=0;
        while(i<corner_count && (pt[j]->X!=corners[i][0] || pt[j]->Y!=corners[i][1]))i++;
        if(i==corner_count){__real_trigpoly(a,b,c);return;}
        u[j]=255*(i&1);v[j]=255*(i>>1);
        if(current_trim.side){
            u[j]=wheel[i][0];v[j]=wheel[i][1];
        }
    }
    float dx=b->X-a->X,dy=b->Y-a->Y,ex=c->X-a->X,ey=c->Y-a->Y;
    float det=dx*ey-dy*ex;
    int x0=SDL_min(a->X,SDL_min(b->X,c->X)),y0=SDL_min(a->Y,SDL_min(b->Y,c->Y));
    snapshot(x0,y0,1+SDL_max(a->X,SDL_max(b->X,c->X))-x0,1+SDL_max(a->Y,SDL_max(b->Y,c->Y))-y0);
    __real_trigpoly(a,b,c);
    if(!bw || fabsf(det)<1)return;
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
        float f=((x-a->X)*ey-(y-a->Y)*ex)/det;
        float g=((y-a->Y)*dx-(x-a->X)*dy)/det;
        float s=u[0]+f*(u[1]-u[0])+g*(u[2]-u[0]),t=v[0]+f*(v[1]-v[0])+g*(v[2]-v[0]);
        int i=y*hi_w+x;
        if(backdrop[i]==vec_screen[y*vec_screen_width+x])continue;
        if(current_trim.side){
            float axle=current_trim.side==1?-208.f:(s<212?140.f:282.f);
            s=128+4.5f*(s-axle);t=128+4.5f*(t-27);
        }
        put_actor(x,y,vehicle_layer,s,t);
        if(current_trim.kind){
            shapes[i]=(Shape){current_trim.kind,current_trim.wear,0,current_trim.view};
            car_count++;
        }
    }
}
static void finish_actors(void)
{
    if(skin_count){memset(vehicle3,0,sizeof vehicle3);memset(vehicle4,0,sizeof vehicle4);}
    if(coachwork){memset(trim3,0,sizeof trim3);memset(trim4,0,sizeof trim4);}
    if(!actors_active || !hi_ready){actors_active=0;return;}
    SpriteSpan current[SPRITE_BANDS]={0};
    for(int y=0;y<hi_h;y++)for(int x=0;x<hi_w;x++){
        ActorPixel *p=&actors[y*hi_w+x];
        // Later geometry can hide a person. Drop the whole sample so that
        // a discarded garment coordinate cannot become a heat marker.
        if(!p->layer && !p->u)continue;
        if(vec_screen[y*vec_screen_width+x]!=p->index){*p=(ActorPixel){0};continue;}
        include_sprite_pixel(&current[y/SPRITE_ROWS],x);
        if(!p->layer)continue;
        Skin s=skins[p->layer-1];
        actor_pixels[s.vehicle?2:s.type==SubTT_PERS_AGENT?0:1]++;
        if(coachwork && !shapes[y*hi_w+x].pose && shapes[y*hi_w+x].bg>=2){
            Shape *m=&shapes[y*hi_w+x];
            if(!s.vehicle)*m=(Shape){0};
            else {
                int kind=m->u&15,dx=p->u-128,dy=p->v-128;
                if(kind!=TYRE || dx*dx+dy*dy<128*128)car_stats[kind]++;
                car_damaged+=m->v>0;
            }
        }
        if(s.replace)p->layer|=128;
    }
    upload_shapes();
    bind2(13,actor_tex);
    upload_sprite_map(&clothing_upload,current,actors,hi_w,hi_h);
}
static const char *actor_shader=
"uniform usampler2D actorMap;uniform sampler2DArray outfits;uniform bool dress;"
"uniform bool silhouettes;uniform usampler2D bodyMap;uniform sampler2DArray bodies;"
"uniform int identity[128],wear[128],spill[128],insignia[128],circuits[128],hardware[128];"
"vec3 dressAt(ivec2 p,vec3 base){if(!dress || hud(p))return base;"
"uvec4 a=texelFetch(actorMap,p,0);if(a.a==0u)return base;"
"vec2 st=vec2(a.gb)/255.;int layer=int(a.a&127u)-1;"
"vec4 ink=textureLod(outfits,vec3(st,layer),1.);"
"vec3 pal=texelFetch(palette,ivec2(4,0),0).rgb;"
"if(silhouettes){uvec4 m=texelFetch(bodyMap,p,0);if(m.b==0u && m.a>=2u)return carPaint(base,st,m,pal);}"
"if(a.a>=128u)return mix(base,ink.rgb*pal,ink.a);"
"vec3 sum=base*4.;float count=4.;"
"for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){"
"ivec2 q=clamp(p+ivec2(i,j),ivec2(0),textureSize(actorMap,0)-1);"
"uvec4 b=texelFetch(actorMap,q,0);if(b.a!=a.a)continue;"
"sum+=texelFetch(palette,ivec2(int(b.r),0),0).rgb;count++;}"
"vec3 soft=sum/count;float y=luma(soft);"
"if(silhouettes){uvec4 style=texelFetch(bodyMap,p,0);"
"if(style.b==0u && style.a==1u && st.y>.205 && st.y<.89){"
"float hue=float(style.r)/255.;"
"vec3 dye=.52+.36*cos(6.283185*(hue+vec3(0.,.6667,.3333)));"
"float value=.55+.65*float(style.g&31u)/31.;"
"float band=float(style.g>>5u);"
"if(st.y<.54){ink.rgb=mix(ink.rgb,dye*value,.73);"
"if(band<4. && abs(st.y-(.29+.045*band))<.021)ink.rgb*=1.6;"
"if(band>=4. && abs(st.x-.48)<.036)ink.rgb*=.5;}"
"else ink.rgb=mix(ink.rgb,dye*.34,.55);}}"
"vec3 dyed=ink.rgb*(.25+1.55*y)*pal+soft*.17;"
"return mix(base,mix(soft,dyed,ink.a),min(ink.a*4.,1.));}"
// Estimate uncovered area at silhouette steps. Straight runs have two
// occupied tangent neighbours and receive no extra filtering. Never sample
// another costume or a UI pixel as background, even at viewport limits.
"uniform bool contour,tailored,thermal;float warmth=0.;"
"vec4 suitSample(vec2 uv,int layer,float lod,uint mods,int code,int pin,int circuit,int kit){"
"if(layer>=112){int slot=layer-112;float level=clamp(lod-1.,0.,4.);"
"float inset=exp2(ceil(level))/256.;"
"vec2 local=clamp(uv,vec2(inset),vec2(1.-inset));"
"vec2 tile=vec2(slot&1,(slot>>1)&1);"
"return textureLod(bodies,vec3((local+tile)*.5,112+slot/4),level);}"
"int bank=int(mods>>19u);bool fight=(mods&262144u)!=0u;mods&=262143u;"
"int base=layer+(fight?256:0),regions=layer+(fight?352:56);"
"if(bank>0){int k=(bank-1)*96+layer; base=448+k/4;regions=base+168;"
"if(bank>=8){k=(bank%4)*96+layer;base=(bank>=12?976:784)+k/4;regions=base+96;}"
"lod=clamp(lod-1.,0.,4.);float pad=exp2(ceil(lod))/256.;"
"uv=.5*(clamp(uv,vec2(pad),vec2(1.-pad))+vec2(k&1,(k>>1)&1));}"
"int mech=code;int idle=((code>>4)&511)-1;code&=15;"
"if(idle>=128){base=1680+idle-128;regions=base+128;"
"lod=clamp(lod-.4150375,0.,4.);float pad=exp2(ceil(lod))/192.;"
"uv=.75*clamp(uv,vec2(pad),vec2(1.-pad));}"
"else if(idle>=0){base=1168+idle;regions=base+384;}"
"vec4 ink=textureLod(bodies,vec3(uv,base),lod);"
"int gun=int(mods>>15u);mods&=32767u;"
"vec4 arm=vec4(0);"
"vec3 tint=gun==3?vec3(1.,.04,.16):gun==4?vec3(.04,.95,1.):gun==5?vec3(.8,.3,1.):vec3(1.,.56,.12);"
"if(gun>0 && !fight){int index=144+layer+(gun==1||gun==3?0:56);"
"if(idle>=0)index=base+(gun==1||gun==3?128:256);"
"arm=textureLod(bodies,vec3(uv,index),lod);"
"float band=max(0.,arm.r-arm.g);"
"arm.rgb=min(vec3(arm.a),arm.rgb+band*(1.9*tint-vec3(1.,0.,0.)));}"
"if((pin==0 && mods==0u && !fight && code==0) || ink.a<.01)return arm+ink*(1.-arm.a);"
"int zone=int(texelFetch(bodies,ivec3(clamp(ivec2(uv*256.),ivec2(0),ivec2(255)),regions),0).r*255.+.5);"
"int mark=(zone>>3)&15;zone&=7;int stage=code&3;"
#include "meccanismi_shader.inc"
// The region map follows the pose. Preserve cloth shadows and leave weapons alone.
"if(pin!=0 && (zone==2 || zone==3 || zone==4)){"
"vec3 thread=vec3(pin&255,(pin>>8)&255,(pin>>16)&255)/255.;"
"float value=luma(ink.rgb);"
"float sat=zone==4?.64:zone==3?.48:.31;"
"ink.rgb=mix(ink.rgb,thread*(value*1.35+.075*ink.a),sat);}"
"if(stage>0 && mark>0){"
"vec3 edge=(code>>2)==2?vec3(1.,.32,.08):vec3(.76,.67,.55);"
"if(mark<=2)ink.rgb=mix(ink.rgb,edge*ink.a,mark==1?.47:.83);"
"if(stage>=2 && mark>=5 && mark<=9)ink.rgb=vec3(.075,.026,.032)*ink.a;"
"if(stage>=3 && mark>=8 && mark<=9)ink*=.04;"
"if(stage>=2 && mark>=10){"
"vec3 torn=mark==13?edge:vec3(.15,.038,.025);"
"if(stage==3 && (mods&448u)!=0u)torn=mark==13?vec3(.25,1.,1.):mark==12?vec3(.56,.64,.68):vec3(.09,.16,.22);"
"ink.rgb=torn*ink.a;zone=0;}}"

"if(zone<1 || zone>5)return arm+ink*(1.-arm.a);"
"float level=float((mods>>uint((zone-1)*3))&7u);"
"if(level==0.)return arm+ink*(1.-arm.a);"
"float gain=min(1.,level/(zone==5?4.:3.));"
"vec3 metal=vec3(.39,.48,.51);"
"if(zone==3)metal=vec3(.21,.32,.34);"
"if(zone==4)metal=vec3(.65,.69,.66);"
"if(zone==5)metal=vec3(.52,.56,.52);"
"vec3 finish=metal*(.68*ink.a+.72*luma(ink.rgb));"
"if(tailored){"
"vec3 accent=zone==1?vec3(.35,.68,1.):zone==2?vec3(1.,.52,.12):zone==3?vec3(.12,.95,.88):"
"zone==4?vec3(1.,.13,.26):vec3(.66,.65,.95);"
"float cell=zone==3?uv.x*13.:zone==5?(uv.x+uv.y)*11.:uv.y*17.;"
"float stripe=1.-smoothstep(.10,.24,abs(fract(cell)-.5));"
"if(zone==4)stripe=1.;"
"finish=mix(finish,accent*ink.a,stripe*(.42+.58*gain));"
"gain=.22+.78*gain;}"
"ink.rgb=mix(ink.rgb,finish,gain*(zone==5?.72:.92));"
#include "cyber_shader.inc"
"return arm+ink*(1.-arm.a);}"
"vec3 costume(ivec2 p,vec3 base){"
"if(silhouettes && !hud(p)){"
"uvec4 a=texelFetch(bodyMap,p,0);"
"if(a.b!=0u){uint profile=uint(identity[int(a.b&127u)-1]);"
"int layer=int(profile&255u)-1;"
"vec2 st=(vec2(a.rg)+.5)/256.;"
"ivec2 size=textureSize(bodyMap,0)-1;"
"vec2 stepUV=vec2(0);"
"for(int i=-1;i<=1;i+=2){"
"uvec4 x=texelFetch(bodyMap,clamp(p+ivec2(i,0),ivec2(0),size),0);"
"uvec4 y=texelFetch(bodyMap,clamp(p+ivec2(0,i),ivec2(0),size),0);"
"if((x.b&127u)==(a.b&127u))stepUV.x=max(stepUV.x,abs(float(x.r)-float(a.r)));"
"if((y.b&127u)==(a.b&127u))stepUV.y=max(stepUV.y,abs(float(y.g)-float(a.g)));}"
"stepUV=max(stepUV,vec2(1));"
"float lod=max(0.,log2(min(stepUV.x,stepUV.y))-.65);"
"vec4 ink=vec4(0);"
"for(int i=0;i<4;i++){vec2 uv=st+(vec2(i&1,i>>1)-.5)*stepUV/512.;"
"ink+=.25*suitSample(uv,layer,lod,profile>>8u,wear[int(a.b&127u)-1],insignia[int(a.b&127u)-1],circuits[int(a.b&127u)-1],hardware[int(a.b&127u)-1]);}"
"if((insignia[int(a.b&127u)-1] & (1<<24))!=0)ink.rgb*=.61;"
"if(thermal)warmth=ink.a;"
"int light=spill[int(a.b&127u)-1];"
"if(light!=0){"
"vec2 tip=vec2(light&255,(light>>8)&255)/255.;"
"vec2 delta=st-tip;float level=float((light>>16)&255)/255.;"
"int hue=light>>24;"
"vec3 fire=hue==1?vec3(.18,.92,1.):hue==2?vec3(1.,.09,.18):hue==3?vec3(.68,.3,1.):vec3(1.,.49,.12);"
"float lit=level*exp(-9.*dot(delta,delta));"
"float sheen=smoothstep(.15,.55,luma(ink.rgb)/max(.01,ink.a));"
"float fold=smoothstep(.08,.35,luma(ink.rgb)/max(.01,ink.a));"
"float rim=1.-smoothstep(.23,.94,ink.a);"
"float facing=.5+.5*clamp((st.x-.5)*sign(tip.x-.5)*5.,-1.,1.);"
"ink.rgb+=lit*ink.a*(fire*(.23+.46*fold+.63*sheen+.27*rim)*(.76+.52*facing)+vec3(.27)*sheen);}"
"vec3 bg=a.b>=128u?texelFetch(palette,ivec2(int(a.a),0),0).rgb:base;"
"return ink.rgb*texelFetch(palette,ivec2(4,0),0).rgb+bg*(1.-ink.a);}}"
"if(thermal && dress){uvec4 a=texelFetch(actorMap,p,0);"
"if(a.a==0u && a.g!=0u && a.r==texelFetch(indices,p,0).r)warmth=1.;}"
"vec3 c=dressAt(p,base);"
"if(!contour || hud(p) || texelFetch(actorMap,p,0).a==0u)return c;"
"ivec2 size=textureSize(actorMap,0);vec3 bg=vec3(0);float w=0.;"
"for(int i=0;i<4;i++){"
"ivec2 d=i<2?ivec2(2*i-1,0):ivec2(0,2*i-5);"
"ivec2 q=p+d,t=d.yx;"
"if(any(lessThan(q,ivec2(0))) || any(greaterThanEqual(q,size)))continue;"
"if(hud(q) || texelFetch(actorMap,q,0).a!=0u)continue;"
"float k=0.;"
"for(int side=-1;side<=1;side+=2){"
"ivec2 a=clamp(p+side*t,ivec2(0),size-1);"
"if(texelFetch(actorMap,a,0).a==0u)k+=.18;"
"else if(texelFetch(actorMap,a+d,0).a!=0u)k+=.05;"
"else if(texelFetch(actorMap,clamp(a+side*t,ivec2(0),size-1),0).a==0u)k+=.07;}"
"bg+=k*sampleAt(q);w+=k;}"
"return w>0.?mix(c,bg/w,min(.42,w)):c;}";

// Hidden regression harness only. Temporarily centre the rendered view on
// an existing entity. Do not edit positions, animation state or saved data.
static int wing_test;
static void wing_fixture(struct Thing *);
static int traffic_camera,traffic_x,traffic_z;
static int slab_camera,slab_yaw,demolition_test;
// A repeatable glide for the hidden London impact comparison. Keep the
// last rendered pose for the GL pass if the engine reuses the terrain.
typedef struct {s32 x,y,z;} WallView;
static WallView wall_view;
static int wall_track,wall_sample;
static WallView wall_set_view(WallView v){
    WallView old={engn_xc,engn_yc,engn_zc};
    engn_xc=v.x;engn_yc=v.y;engn_zc=v.z;
    transform_reinit_camera();
    return old;
}
static WallView wall_glide(int frame){
    // The movie samples even frames. When the following presentation
    // reuses the terrain, keep both halves of that pair on the same pose.
    float t=SDL_clamp((frame-60)/50.f,0.f,1.f);
    float left=1-t*t*(3-2*t);
    return (WallView){6619+lrintf(200*left),25,20772-lrintf(96*left)};
}
extern void __wrap_collapse_building(short,short,short,struct Thing *);
extern void __real_engine_draw_whole_screen_top_down(void);
void __wrap_engine_draw_whole_screen_top_down(void)
{
    wall_track=verify && frames>=54 && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_SCAR_TEST") &&
               !getenv("SWFX_BREACH_TEST") && !getenv("SWFX_FRONTAGE");
    if(wall_track){
        wall_sample=frames+(frames&1);
        wall_view=wall_glide(wall_sample);
        WallView saved=wall_set_view(wall_view);
        __real_engine_draw_whole_screen_top_down();
        wall_set_view(saved);
        return;
    }
    const char *target=verify && skin_count && getenv("SWFX_GL_HIDDEN")?getenv("SWFX_SPRITE_VIEW"):NULL;
    slab_camera=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_SLAB_CAMERA") && getenv("SWFX_ROOM_TEST");
    int close_room=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_FRONTAGE") && getenv("SWFX_ROOM_ZOOM");
    if(!traffic_camera && !close_room && !target && !slab_camera && !demolition_test && !remnant_test && !idle_test && !step_test){__real_engine_draw_whole_screen_top_down();return;}
    s32 x=engn_xc,y=engn_yc,z=engn_zc,yaw=engn_cam_yaw;
    int selected=target?atoi(target):0;
    static int logged;
    if(!logged && trace_actors){
        for(int i=1;i<THINGS_LIMIT;i++){
            struct Thing *t=&things[i];
            if(t->Type==TT_VEHICLE || (t->Type==TT_PERSON && t->SubType==4))
                fprintf(stderr,"view id=%d type=%d subtype=%d x=%d z=%d\n",i,t->Type,t->SubType,(int)(t->X>>8),(int)(t->Z>>8));
        }
        logged=1;
    }
    if(selected>0 && selected<THINGS_LIMIT && (things[selected].Type==TT_VEHICLE || things[selected].Type==TT_PERSON)){
        engn_xc=things[selected].X>>8;engn_yc=things[selected].Y>>8;engn_zc=things[selected].Z>>8;
    }
    if(getenv("SWFX_CITY_TEST") && getenv("SWFX_CITY")){
        engn_xc=18366;engn_zc=15719;engn_yc=0;
    }
    if(getenv("SWFX_SPRITE_SPIN"))engn_cam_yaw=(yaw+(frames/(getenv("SWFX_SPRITE_WALK")?12:16))*8192)&65535;
    // Only the hidden London regression mission invokes the native collapse.
    if(demolition_test && things){
        struct Thing *t=things+75;
        engn_xc=t->X>>8;engn_zc=t->Z>>8;engn_yc=36;
        transform_reinit_camera();
        if(wing_test && (frames==90 || (frames==278 && getenv("SWFX_ROOM_HIT"))) && t->Type==TT_BUILDING)wing_fixture(t);
        if(frames==(wing_test?388:100) && t->Type==TT_BUILDING && !(t->Flag&TngF_Destroyed))
            __wrap_collapse_building(engn_xc,0,engn_zc,t);
    }
    // London regression camera at the neighbouring building. No scene edits.
    if(wing_test && getenv("SWFX_RECEIVER_VIEW") && frames>=390){
        float t=SDL_clamp((frames-390)/84.f,0.f,1.f);
        t=t*t*(3-2*t);
        engn_xc+=lrintf((5016-engn_xc)*t);engn_zc+=lrintf((22326-engn_zc)*t);
        if(!getenv("SWFX_SPRITE_SPIN"))
            engn_cam_yaw=(yaw+atoi(getenv("SWFX_RECEIVER_VIEW"))*8192)&65535;
        transform_reinit_camera();
    }
    if(slab_camera && frames>250){
        float t=SDL_clamp((frames-250)/70.f,0.f,1.f);
        t=t*t*(3-2*t);
        engn_xc=x+(5129-x)*t;engn_zc=z+(20390-z)*t;
        float turn=SDL_clamp((frames-320)/150.f,0.f,1.f);
        float sweep=sinf(turn*3.14159265f);
        engn_cam_yaw=yaw-(int)(7600*sweep*sweep);
        transform_reinit_camera();
    }
    int old_scale=overall_scale;
    // Inspect the shared slab on the London test wall with native projection.
    if(traffic_camera){
        engn_xc=traffic_x;engn_zc=traffic_z;engn_yc=0;
        overall_scale=old_scale*2;
        // The opposite pavement keeps the pedestrians clear of the roof.
        if(traffic_camera==3){
            engn_yc=36;
            overall_scale=old_scale*3/2;
        }
        if(traffic_camera==2){
            engn_xc=15160;engn_zc=3180;engn_yc=46;
            engn_cam_yaw=(yaw+32768)&65535;
            overall_scale=old_scale*3/2;
        }
        transform_reinit_camera();
    }
    if(close_room){
        engn_xc=5052;engn_zc=20001;engn_yc=20;
        overall_scale=old_scale*SDL_clamp(atoi(getenv("SWFX_ROOM_ZOOM")),1,4);
        transform_reinit_camera();
    }
    // Hidden capture only. Keep the roof and the foot of the tower in frame.
    int wide=wing_test && getenv("SWFX_TOPPLE_VIEW");
    if(wide){
        float t=SDL_clamp((frames-318)/68.f,0.f,1.f);
        float back=SDL_clamp((frames-552)/110.f,0.f,1.f);
        float pan=t*t*(3-2*t)*(1-back*back*(3-2*back));
        overall_scale=lrintf(old_scale*(1-.52f*pan));
        engn_yc+=lrintf(116*pan);
        transform_reinit_camera();
    }
    if(idle_test || step_test){
        float t=SDL_clamp((frames-((handling_test || ballistic_test)?24:78))/50.f,0.f,1.f);
        t=t*t*(3-2*t);
        overall_scale=lrintf(old_scale*(1+.68f*t));
        transform_reinit_camera();
    }
    if(remnant_test && frames>=190 && frames<=230){
        float shift=sinf((frames-190)*3.14159265f/40);
        engn_xc=x+lrintf(112*shift);
        transform_reinit_camera();
    }
    slab_yaw=engn_cam_yaw&65535;
    __real_engine_draw_whole_screen_top_down();
    engn_xc=x;engn_yc=y;engn_zc=z;engn_cam_yaw=yaw;
    if(traffic_camera || close_room || wide || idle_test || step_test)overall_scale=old_scale;
    if(traffic_camera || close_room || slab_camera || demolition_test || remnant_test || idle_test || step_test)transform_reinit_camera();
}
