// SPDX-License-Identifier: GPL-2.0-or-later
#include "engincam.h"
#include "enginlights.h"
#include "engintrns.h"
#include "enginprops.h"
#include <math.h>

static int shape_on;
static int replace_shadow(ushort);
static int contact_shadow;
static void shape_shadow(int,Uint8,Uint8);
static int lighting, tracing_shadow, shadow_pixels,protected_sprites;
static const Uint8 *native_pixels;
static GLuint shadow_tex, glow_tex, glow_fbo;
static int gw,gh;
static Uint8 *shadow_mask, *shadow_index, *prior_index;

// Record only the changes made by the two actual shadow triangles. Leave
// the indexed buffer intact for hit tests and the unlit reference pass.
extern void __real_draw_sort_sprite_person_shadow(ushort);
extern void __real_trigpoly(struct PolyPoint*,struct PolyPoint*,struct PolyPoint*);
void __wrap_draw_sort_sprite_person_shadow(ushort id)
{
    tracing_shadow=(lighting || shape_on) && hi_ready && shadow_mask!=NULL;
    contact_shadow=tracing_shadow && replace_shadow(id);
    __real_draw_sort_sprite_person_shadow(id);
    tracing_shadow=0;
}

static void record_shadow(struct PolyPoint *a,struct PolyPoint *b,struct PolyPoint *c)
{
    int w=hi_w,h=hi_h;
    int x0=SDL_max(0,SDL_min(a->X,SDL_min(b->X,c->X))-1);
    int x1=SDL_min(w,SDL_max(a->X,SDL_max(b->X,c->X))+2);
    int y0=SDL_max(0,SDL_min(a->Y,SDL_min(b->Y,c->Y))-1);
    int y1=SDL_min(h,SDL_max(a->Y,SDL_max(b->Y,c->Y))+2);
    if(x1<=x0 || y1<=y0 || w!=vec_window_width || h!=vec_window_height){
        __real_trigpoly(a,b,c);return;
    }
    for(int y=y0;y<y1;y++)
        memcpy(prior_index+y*w+x0,vec_screen+y*vec_screen_width+x0,x1-x0);
    __real_trigpoly(a,b,c);
    for(int y=y0;y<y1;y++){
        for(int x=x0;x<x1;x++){
            int i=y*w+x;
            Uint8 after=vec_screen[y*vec_screen_width+x];
            if(after!=prior_index[i]){
                if(shape_on)shape_shadow(i,prior_index[i],after);
                if(!lighting)continue;
                // A shadow may be drawn over a sprite that is already in
                // the list. Never replace that sprite with the underlying tile.
                const Uint8 *native=native_pixels+3*i;
                if(!(native[1]|native[2]) || (prior_index[i]!=native[0] &&
                    !(shadow_mask[i] && prior_index[i]==shadow_index[i]))){
                    shadow_mask[i]=0;protected_sprites++;continue;
                }
                shadow_index[i]=after;
                shadow_mask[i]=contact_shadow && shadow_mask[i]!=255?1:255;
            }
        }
    }
}

static void begin_shadows(const Uint8 *geometry)
{
    if((!lighting && !shape_on) || !hi_ready)return;
    if(!shadow_mask){
        size_t n=2560*1440;
        shadow_mask=malloc(3*n);
        if(!shadow_mask){lighting=0;return;}
        shadow_index=shadow_mask+n;prior_index=shadow_index+n;
    }
    memset(shadow_mask,0,hi_w*hi_h);
    native_pixels=geometry;shadow_pixels=protected_sprites=0;
}

// Temporary map flashes live for one draw list. Project them after camera
// setup, just like the normal full lights. Keep a complete set for redraws.
typedef struct {int x,y,z,power;} Flash;
static Flash flashes[16];
static unsigned flash_count;
static int light_count;
static GLfloat sources[32][4], tints[32][3];
static int ground_height(int,int);
static void queue_flash(int x,int y,int z,int power){
    if(power>0 && flash_count<SDL_arraysize(flashes))
        flashes[flash_count++]=(Flash){x,y,z,power};
}
extern void __real_apply_super_quick_light(short,short,ushort);
void __wrap_apply_super_quick_light(short x,short z,ushort power)
{
    __real_apply_super_quick_light(x,z,power);
    // The native light paints the floor. Resolve its height on the map,
    // independently of the camera used to present the next draw list.
    if(lighting && power && flash_count<SDL_arraysize(flashes))
        queue_flash(x,ground_height(x,z),z,power);
}
typedef struct {int x,y,z,power,color;} SurfaceLamp;
static SurfaceLamp surface_lamps[8];
static int surface_lamp_count;
static int lamp_ids[32];
static void reflect_lamps(void);
static void add_source(int x,int y,int z,int power,int id)
{
    int dx=x-engn_xc,dz=z-engn_zc;
    if(power<=0 || abs(dx)>10000 || abs(dz)>10000)return;
    struct ShEnginePoint p;
    transform_shpoint(&p,dx,y-8*engn_yc,dz);
    float radius=overall_scale*(.19f+.001f*SDL_min(power,300));
    if(p.X<-radius || p.Y<-radius || p.X>hi_w+radius || p.Y>hi_h+radius)return;
    float strength=SDL_min(power/150.f,1.f);
    int slot=light_count;
    if(slot==32){
        slot=0;
        for(int k=1;k<32;k++) if(sources[k][3]<sources[slot][3])slot=k;
        if(sources[slot][3]>=strength)return;
    }else light_count++;
    static const float colors[][3]={
        {.63,.18,1.0},{.75,.16,.54},{.22,.68,1.0},{1,.54,.22},{.34,.33,1},{1,.30,.08}};
    float pulse=id<0?1.f:.95f+.05f*sinf(render_anim_turn/4096.f+id*1.7f);
    lamp_ids[slot]=id;
    sources[slot][0]=p.X;sources[slot][1]=p.Y;
    sources[slot][2]=radius;sources[slot][3]=strength;
    for(int k=0;k<3;k++)tints[slot][k]=pulse*colors[id==-2?1:id==-3?2:id<0?5:id%5][k];
}
static void project_flashes(void)
{
    for(unsigned i=0;i<flash_count;i++){
        Flash f=flashes[i];
        add_source(f.x,f.y,f.z,SDL_min(255,f.power),-1);
    }
    flash_count=0;
}
static void upload_lighting(void)
{
    light_count=0;
    for(int i=0;i<surface_lamp_count;i++){
        SurfaceLamp l=surface_lamps[i];
        add_source(l.x,l.y,l.z,l.power,l.color);
    }
    surface_lamp_count=0;
    project_flashes();
    if(game_full_lights) for(int i=1;i<next_full_light;i++){
        struct FullLight *l=&game_full_lights[i];
        add_source(l->X,l->Y,l->Z,l->Intensity,i);
    }
    reflect_lamps();
    if(!shadow_tex)glGenTextures(1,&shadow_tex);
    bind2(10,shadow_tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,hi_w,hi_h,0,GL_RED,GL_UNSIGNED_BYTE,shadow_mask);
}

// RGB at quarter size stores projected illumination plus highlights.
// Sampling several levels of its mip chain gives a compact two-scale bloom.
static const char *light_shader =
"uniform sampler2D shadows,glow;uniform bool soften,extracting,illuminate;"
"uniform int lampCount;uniform vec4 lamps[32];uniform vec3 tint[32];"
"float shadeAt(ivec2 p){return texelFetch(shadows,p,0).r;}"
"float penumbra(ivec2 p){"
" vec2 size=vec2(textureSize(shadows,0)),uv=(vec2(p)+.5)/size;"
" vec2 d=max(1.,size.y/460.)/size;float a=0.;"
" for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){"
" float w=float((3-abs(i))*(3-abs(j)));"
" a+=w*texture(shadows,uv+d*vec2(i,j)).r;}"
" return a/81.;}"
"vec3 extractLight(ivec2 p){"
" vec3 sum=vec3(0);ivec2 size=textureSize(resolved,0);"
" for(int j=0;j<4;j++)for(int i=0;i<4;i++){"
" ivec2 q=p*4+ivec2(i,j);if(any(greaterThanEqual(q,size)) || hud(q))continue;"
" vec3 c=texelFetch(resolved,q,0).rgb;"
" float peak=max(max(c.r,c.g),c.b);"
" float energy=smoothstep(.76,.97,peak);"
" sum+=energy*mix(c,vec3(.04,.64,1.),.91*(1.-smoothstep(.06,.32,peak-min(c.r,min(c.g,c.b)))));}"
" sum*=.115;"
" for(int i=0;i<lampCount;i++){"
" vec2 v=(vec2(p*4+2)-lamps[i].xy)/lamps[i].z;v.y*=1.22;"
" float f=max(0.,1.-dot(v,v));sum+=tint[i]*lamps[i].w*f*f*.17;}"
" return sum;}"
"vec3 lit(ivec2 p,vec3 c){"
" if(!illuminate || hud(p))return c;"
" vec2 uv=(vec2(p)+.5)/vec2(textureSize(resolved,0));"
" vec3 halo=.44*textureLod(glow,uv,1.15).rgb+.44*textureLod(glow,uv,2.6).rgb+.25*textureLod(glow,uv,3.8).rgb;"
" float gain=texelFetch(palette,ivec2(4,0),0).g;"
" return c+(1.-c)*halo*gain*(.64+.65*sqrt(luma(c)));}";

static int build_glow(int w,int h)
{
    if(!glow_fbo){glGenFramebuffers(1,&glow_fbo);glGenTextures(1,&glow_tex);}
    glBindFramebuffer(GL_FRAMEBUFFER,glow_fbo);
    if(gw!=(sw+3)/4 || gh!=(sh+3)/4){
        gw=(sw+3)/4;gh=(sh+3)/4;
        bind2(11,glow_tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,gw,gh,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,glow_tex,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            glBindFramebuffer(GL_FRAMEBUFFER,0);return 0;
        }
    }
    glActiveTexture(GL_TEXTURE11);glBindTexture(GL_TEXTURE_2D,0);
    glViewport(0,0,gw,gh);
    sampler(prog,"lampCount",light_count);
    glUniform4fv(glGetUniformLocation(prog,"lamps[0]"),light_count,&sources[0][0]);
    glUniform3fv(glGetUniformLocation(prog,"tint[0]"),light_count,&tints[0][0]);
    sampler(prog,"extracting",1);
    glDrawArrays(GL_TRIANGLES,0,3);
    sampler(prog,"extracting",0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);
    glBindTexture(GL_TEXTURE_2D,glow_tex);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return glGetError()==GL_NO_ERROR;
}
