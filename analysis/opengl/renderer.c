// SPDX-License-Identifier: GPL-2.0-or-later
// Independent Linux/SDL2 backend linked against the same objects as the HD port.
#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bfgentab.h"
#include "poly.h"
#include "enginbckt.h"
#include "engindrwlstx.h"
#include "enginfloor.h"
#include "engintxtrmap.h"

extern SDL_Window *__real_SDL_CreateWindow(const char*,int,int,int,int,Uint32);
extern SDL_Surface *__real_SDL_GetWindowSurface(SDL_Window*);
extern int __real_SDL_UpperBlit(SDL_Surface*,const SDL_Rect*,SDL_Surface*,SDL_Rect*);
extern int __real_SDL_UpdateWindowSurface(SDL_Window*);
extern void __real_SDL_Quit(void);
static SDL_Window *window;
static SDL_GLContext context;
static SDL_Surface *screen, *indexed, *last_source;
static GLuint prog, vao, tex[3];
static int terrain, verify, frames, texw, texh;
static const char *vert =
"#version 330 core\n"
"void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
"gl_Position=vec4(p*2.-1.,0.,1.); }";
static void bind2(int,GLuint);
#include "edges.inc"
static void sampler(GLuint,const char*,int);
#include "lights.inc"
#include "actors.inc"
static const char *frag =
"#version 330 core\n"
"uniform usampler2D indices; uniform sampler2D palette, rgb;"
"uniform ivec2 viewport; uniform bool direct; out vec4 color;"
"\n";
static const char *present =
"void main(){ivec2 p=ivec2(gl_FragCoord.xy);"
"if(extracting){color=vec4(extractLight(p),1.);return;}"
"if(resolving){color=vec4(resolveAt(p),1.);return;}"
"p.y=viewport.y-1-p.y;"
"if(direct){color=texelFetch(rgb,p*textureSize(rgb,0)/viewport,0).bgra;return;}"
"p=p*textureSize(indices,0)/viewport;color=vec4(lit(p,costume(p,filtered(p))),1.);"
"if(thermal && !hud(p)){float lum=luma(color.rgb);"
"vec3 hot=mix(vec3(1.,.13,.025),vec3(1.,1.,.6),sqrt(lum));"
"color.rgb=mix(vec3(.16,.42,.71)*lum,hot,smoothstep(.04,.8,warmth));}}";

static GLuint program(const char *v,const char *f,int presentation)
{
    GLuint p=glCreateProgram();
    const char *sources[]={v,f};
    char log[2048];
    GLint ok;
    for(int i=0;i<2;i++){
        GLuint sh=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        const char *parts[]={sources[i],edges,light_shader,car_shader,actor_shader,resolve,present};
        glShaderSource(sh,presentation && i?7:1,parts,NULL);
        glCompileShader(sh);
        glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
        if(!ok){
            glGetShaderInfoLog(sh,sizeof log,NULL,log);
            fprintf(stderr,"GL shader: %s\n",log);
            glDeleteShader(sh);glDeleteProgram(p);return 0;
        }
        glAttachShader(p,sh);glDeleteShader(sh);
    }
    glLinkProgram(p);
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){
        glGetProgramInfoLog(p,sizeof log,NULL,log);
        fprintf(stderr,"GL link: %s\n",log);
        glDeleteProgram(p);return 0;
    }
    return p;
}

static void bind2(int unit,GLuint id)
{
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
}
static void sampler(GLuint p,const char *name,int unit)
{
    glUniform1i(glGetUniformLocation(p,name),unit);
}
#include "vga.inc"
#include "effects.inc"
static GLuint arc_program,arc_texture;
static int room_ready;
static void room_texture(void);
static void cleanup(void)
{
    free_steps();
    if(screen) SDL_FreeSurface(screen);
    if(context) SDL_GL_DeleteContext(context);
    arc_program=arc_texture=0;
    screen=NULL;context=NULL;window=NULL;indexed=NULL;last_source=NULL;
}

SDL_Window *__wrap_SDL_CreateWindow(const char *title,int x,int y,int w,int h,Uint32 flags)
{
    if(window) return __real_SDL_CreateWindow(title,x,y,w,h,flags);
    if(getenv("SWFX_GL_HIDDEN")) flags=(flags & ~SDL_WINDOW_SHOWN)|SDL_WINDOW_HIDDEN;
    lighting=getenv("SWFX_GL_LIGHTING")!=NULL;
    ssaa=getenv("SWFX_GL_SSAA")!=NULL;
    aa=getenv("SWFX_GL_AA")!=NULL;
    verify=getenv("SWFX_GL_VERIFY")!=NULL;
    terrain=getenv("SWFX_RENDERER") && !strcmp(getenv("SWFX_RENDERER"),"terrain");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    window=__real_SDL_CreateWindow(title,x,y,w,h,flags|SDL_WINDOW_OPENGL);
    if(window) context=SDL_GL_CreateContext(window);
    if(context) prog=program(vert,frag,1);
    if(!context || !prog){
        SDL_Window *failed=window;
        fprintf(stderr,"GL unavailable, falling back to SDL: %s\n",SDL_GetError());
        cleanup();if(failed) SDL_DestroyWindow(failed);
        SDL_GL_ResetAttributes();
        return __real_SDL_CreateWindow(title,x,y,w,h,flags);
    }
    SDL_GL_SetSwapInterval(0);
    glDisable(GL_DITHER);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glGenTextures(3,tex);glGenTextures(1,&mask_tex);glGenTextures(1,&visible_tex);
    vga_init();
    citizen_vga=vga_program && !(verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_VGA_BASELINE"));
    glUseProgram(prog);
    sampler(prog,"tailored",citizen_vga);
    sampler(prog,"shadows",10);sampler(prog,"glow",11);
    sampler(prog,"bodyMap",14);sampler(prog,"bodies",15);
    sampler(prog,"outfits",12);sampler(prog,"actorMap",13);load_skins();fx_init();
    // Camera tests need a fixed number of simulation turns per angle.
    if(verify && getenv("SWFX_GL_HIDDEN") && (getenv("SWFX_SPRITE_SPIN") || combat_test || limb_test || idle_test || wear_test)){
        extern short frameskip;frameskip=1;
    }
    sampler(prog,"paintMap",9);
    sampler(prog,"resolved",7);
    sampler(prog,"highRes",4);sampler(prog,"visibility",5);sampler(prog,"nativeGeom",6);
    sampler(prog,"overlay",3);sampler(prog,"indices",0);sampler(prog,"palette",1);sampler(prog,"rgb",2);
    bind2(1,tex[1]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    fprintf(stderr,"GL active: %s | %s | terrain=%d buildings=%d aa=%d\n",glGetString(GL_RENDERER),glGetString(GL_VERSION),terrain,getenv("SWFX_GL_BUILDINGS")!=NULL,aa);
    return window;
}

SDL_Surface *__wrap_SDL_GetWindowSurface(SDL_Window *w)
{
    if(!context || w!=window) return __real_SDL_GetWindowSurface(w);
    int x,y;SDL_GetWindowSize(w,&x,&y);
    if(!screen || screen->w!=x || screen->h!=y) {
        SDL_FreeSurface(screen);indexed=NULL;last_source=NULL;sw=hi_ready=0;
        screen=SDL_CreateRGBSurfaceWithFormat(0,x,y,32,SDL_PIXELFORMAT_ARGB8888);
        fprintf(stderr,"GL viewport %dx%d\n",x,y);
    }
    return screen;
}

// Bypass the CPU palette expansion for complete 8-bit frames. SDL retains
// the compatibility surface for movies, scaled blits and partial updates.
int __wrap_SDL_UpperBlit(SDL_Surface *src,const SDL_Rect *a,SDL_Surface *dst,SDL_Rect *b)
{
    if(screen && dst==screen){
        indexed=NULL;
        if(!a && !b && src && src->format->palette && src->format->palette->ncolors==256 &&
           src->w==dst->w && src->h==dst->h && dst->clip_rect.w==dst->w && dst->clip_rect.h==dst->h){
            indexed=src;last_source=src;
            return 0;
        }
        // A clipped copy must preserve untouched pixels from the latest
        // indexed frame. Reconstitute it only when the port requests one.
        if(last_source==src && (dst->clip_rect.w!=dst->w || dst->clip_rect.h!=dst->h)){
            SDL_Rect clip=dst->clip_rect;
            SDL_SetClipRect(dst,NULL);
            __real_SDL_UpperBlit(src,NULL,dst,NULL);
            SDL_SetClipRect(dst,&clip);
        }
        last_source=NULL;
    }
    return __real_SDL_UpperBlit(src,a,dst,b);
}

// Validation only. Compare the GPU average to an independent palette
// expansion on the CPU, including the detail delta and missing coverage.
static void check_resolve(void)
{
    size_t n=(size_t)sw*sh;
    Uint8 *hi=malloc(8*n), *out=malloc(4*n), *base=malloc(n);
    if(!hi || !out || !base){
        fprintf(stderr,"GL SSAA validation failed to allocate buffers\n");
        goto done;
    }
    glActiveTexture(GL_TEXTURE4);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RG_INTEGER,GL_UNSIGNED_BYTE,hi);
    glActiveTexture(GL_TEXTURE6);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,base);
    glReadPixels(0,0,sw,sh,GL_RGBA,GL_UNSIGNED_BYTE,out);
    SDL_Color *palette=indexed->format->palette->colors;
    unsigned mixed=0,total=0,bad=0;
    for(int y=0;y<sh;y++){
        for(int x=0;x<sw;x++){
            int bit=1<<(x%8),pos=y*mask_width+x/8;
            if(!(visible[pos]&bit) || (mask[pos]&bit)) continue;
            int k=y*sw+x;
            const Uint8 *ref=(const Uint8*)&palette[base[k]];
            const Uint8 *detail=(const Uint8*)&palette[scene[k]];
            int sum[3]={0},first=-1,diff=0;
            for(int j=0;j<4;j++){
                Uint8 *p=hi+2*((2*y+j/2)*2*sw+2*x+j%2);
                int idx=p[1]?p[0]:base[k];
                if(!j) first=idx;
                diff|=idx!=first;
                const Uint8 *c=(const Uint8*)&palette[idx];
                for(int i=0;i<3;i++) sum[i]+=c[i];
            }
            mixed+=diff;total++;
            for(int i=0;i<3;i++){
                int avg=(sum[i]+2*(detail[i]-ref[i])+2)/4;
                if(abs(SDL_clamp(avg,0,255)-out[4*k+i])>1){bad++;break;}
            }
        }
    }
    fprintf(stderr,"GL resolve frame=%d mixed=%u mismatches=%u/%u\n",frames,mixed,bad,total);
done:
    free(hi);free(out);free(base);
}

// Keep the resolve on the GPU. Use a separate target so the directional
// filter can inspect neighbouring resolved colors without recomputing them.
static int resolve_scene(int w,int h,int hd,int soft)
{
    if(!resolve_fbo){
        glGenFramebuffers(1,&resolve_fbo);
        glGenTextures(1,&resolve_tex);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,resolve_fbo);
    if(rw!=sw || rh!=sh){
        bind2(7,resolve_tex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,sw,sh,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,resolve_tex,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            return 0;
        }
        rw=sw;rh=sh;
    }
    glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,0);
    glViewport(0,0,sw,sh);
    sampler(prog,"soften",soft);
    sampler(prog,"usePack",hd);
    sampler(prog,"resolving",1);
    glDrawArrays(GL_TRIANGLES,0,3);
    if(verify && frames==120 && !hd && !soft) check_resolve();
    sampler(prog,"resolving",0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glViewport(0,0,w,h);
    bind2(7,resolve_tex);
    return glGetError()==GL_NO_ERROR;
}

static Uint8 *ss_reference,*actor_reference;
static size_t ss_size;
static void check_pixels(int w,int h,int filtered)
{
    if(!indexed || indexed->w!=w || indexed->h!=h) return;
    Uint8 *buf=malloc((size_t)w*h*4);
    if(!buf) return;
    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,buf);
    __real_SDL_UpperBlit(indexed,NULL,screen,NULL);
    int errors=0, protected=0, changed=0;
    for(int y=0;y<h;y++){
        Uint32 *ref=(Uint32*)((Uint8*)screen->pixels+y*screen->pitch);
        for(int x=0;x<w;x++){
            Uint8 *p=buf+4*((h-1-y)*w+x);
            int ui=filtered && (mask[y*mask_width+x/8]&(1<<(x%8)));
            if(ui) protected++;
            if((ref[x]&0xffffff)!=(((Uint32)p[0]<<16)|(p[1]<<8)|p[2])){
                changed++;
                if(!filtered || ui) errors++;
            }
        }
    }
    if(material_count && frames==120 && filtered==2){
        free(ss_reference);ss_reference=buf;ss_size=(size_t)w*h;
    }
    if(filtered==3 && ss_reference && ss_size==(size_t)w*h){
        unsigned delta=0;
        for(size_t i=0;i<ss_size;i++)
            delta+=memcmp(buf+4*i,ss_reference+4*i,3)!=0;
        fprintf(stderr,"GL mod vs SSAA frame=%d different=%u/%zu\n",frames,delta,ss_size);
        free(ss_reference);ss_reference=NULL;
    }
    if(lighting && frames==120 && filtered==(material_count?3:2)){
        ss_reference=buf;ss_size=(size_t)w*h;
    }
    if(filtered==4 && ss_reference && ss_size==(size_t)w*h){
        unsigned delta=0;
        for(size_t i=0;i<ss_size;i++)
            delta+=memcmp(buf+4*i,ss_reference+4*i,3)!=0;
        fprintf(stderr,"GL lighting vs base frame=%d different=%u/%zu\n",frames,delta,ss_size);
        free(ss_reference);ss_reference=NULL;
    }
    if(filtered==5 && actor_reference){
        unsigned delta[3]={0},outside=0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int i=4*((h-1-y)*w+x);
            if(!memcmp(actor_reference+i,buf+i,3))continue;
            int layer=actors[y*w+x].layer&127;
            if(!layer){outside++;continue;}
            Skin skin=skins[layer-1];
            delta[skin.vehicle?2:skin.type==SubTT_PERS_AGENT?0:1]++;
        }
        fprintf(stderr,"GL sprite delta frame=%d agents=%u people=%u vehicles=%u outside=%u angles=%02x\n",
            frames,delta[0],delta[1],delta[2],outside,angle_mask);
        free(actor_reference);actor_reference=NULL;
    }
    if(getenv("SWFX_GL_CAPTURE") && frames==120){
        SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(snap){
            for(int y=0;y<h;y++) memcpy((Uint8*)snap->pixels+y*snap->pitch,buf+4*(h-1-y)*w,4*w);
            SDL_SaveBMP(snap,filtered==5?"metro.bmp":filtered==4?"lights.bmp":filtered==3?"hd.bmp":filtered==2?"ssaa.bmp":filtered?"aa-on.bmp":"aa-off.bmp");
            SDL_FreeSurface(snap);
        }
    }
    if(filtered) fprintf(stderr,"GL %s frame=%d changed=%d HUD mismatches=%d/%d\n",filtered==5?"METRO":filtered==4?"LIGHTS":filtered==3?"HD":filtered==2?"SSAA":"AA",frames,changed,errors,protected);
    else fprintf(stderr,"GL compare frame=%d %dx%d RGB mismatches=%d/%d\n",frames,w,h,errors,w*h);
    if(buf!=ss_reference) free(buf);
}

// Probe only the rendering uniform of one visible agent. Compare against
// the same frame and restore the active profiles before presentation.
static void probe_implants(int w,int h,Uint8 *reference,Uint8 *trial){
    if(shape_count<=crowd_drawn || !getenv("SWFX_GL_HIDDEN") || !getenv("SWFX_PROBE_IMPLANTS"))return;
    int slot=-1;
    for(int i=0;i<shape_count;i++)if((identities[i]&255)<=CIV_FIRST){
        if(slot<0 || (identities[i]&255)==52)slot=i;
    }
    if(slot<0)return;
    GLint loc=glGetUniformLocation(prog,"identity[0]");
    GLint original=identities[slot];
    const int levels[]={3,3<<3,3<<6,3<<9,4<<12,0x46db};
    for(int n=0;n<(citizen_vga?11:6);n++){
        // Keep the installed mods for weapon probes and vice versa.
        identities[slot]=n<6?(original&~(32767<<8))|(levels[n]<<8):
            (original&0x7fffff)|((n-5)<<23);
        glUniform1iv(loc,shape_count,identities);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,trial);
        int delta=0,invalid=0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int k=4*((h-1-y)*w+x);
            if(!memcmp(trial+k,reference+k,3))continue;
            delta++;
            if((shapes[y*w+x].pose&127)!=slot+1 ||
               (mask[y*mask_width+x/8]&(1<<(x%8))))invalid++;
        }
        if(n>=6)fprintf(stderr,"GL equip slot=%d model=%d changed=%d outside=%d\n",slot,n-5,delta,invalid);
        else fprintf(stderr,"GL innesti slot=%d mods=%04x changed=%d outside=%d\n",slot,levels[n],delta,invalid);
    }
    if(citizen_vga){
        GLint drive=glGetUniformLocation(prog,"circuits[0]")+slot;
        int previous=0;
        glGetUniformiv(prog,drive,&previous);
        identities[slot]=(original&~(32767<<8))|(levels[5]<<8);
        glUniform1iv(loc,shape_count,identities);
        // Compare against a fully installed, passive suit on the same frame.
        glUniform1i(drive,3*4681);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,reference);
        for(int mode=1;mode<=5;mode++)if(mode!=3){
            glUniform1i(drive,mode*4681+(13<<15));
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,trial);
            int delta=0,invalid=0;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int k=4*((h-1-y)*w+x);
                if(!memcmp(trial+k,reference+k,3))continue;
                delta++;
                if((shapes[y*w+x].pose&127)!=slot+1 ||
                   (mask[y*mask_width+x/8]&(1<<(x%8))))invalid++;
            }
            fprintf(stderr,"GL cyber mode=%d changed=%d outside=%d\n",mode,delta,invalid);
        }
        glUniform1i(drive,previous);
    }
    if(getenv("SWFX_GL_CAPTURE") && citizen_vga){
        identities[slot]=(original&~(32767<<8))|(levels[5]<<8);
        glUniform1iv(loc,shape_count,identities);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,trial);
    }
    if(getenv("SWFX_GL_CAPTURE")){
        SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(snap){
            for(int y=0;y<h;y++)memcpy((Uint8*)snap->pixels+y*snap->pitch,trial+4*(h-1-y)*w,4*w);
            SDL_SaveBMP(snap,"innesti.bmp");SDL_FreeSurface(snap);
        }
    }
    identities[slot]=original;
    glUniform1iv(loc,shape_count,identities);
    glDrawArrays(GL_TRIANGLES,0,3);
}

#include "dossier_gl.inc"
#include "thermal_test.inc"
int __wrap_SDL_UpdateWindowSurface(SDL_Window *w)
{
    if(!context || w!=window) return __real_SDL_UpdateWindowSurface(w);
    int x,y;SDL_GL_GetDrawableSize(w,&x,&y);
    if(x<=0 || y<=0) {indexed=NULL; return 0;}
    // A fast display can present the same terrain three or more times.
    // In the hidden glide wait for the requested mesh before advancing
    // an even capture frame. Never project a hit onto an older view.
    if(wall_track && frames<=110 && !(frames&1) && wall_sample!=frames){
        indexed=NULL;
        return 0;
    }
    WallView saved_view={0};
    if(wall_track)saved_view=wall_set_view(wall_view);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glViewport(0,0,x,y);
    glUseProgram(prog);glBindVertexArray(vao);
    glUniform2i(glGetUniformLocation(prog,"viewport"),x,y);
    sampler(prog,"direct",!indexed);
    if(indexed){
        bind2(0,tex[0]);
        if(texw!=indexed->w || texh!=indexed->h){
            texw=indexed->w;texh=indexed->h;
            glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,texw,texh,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,NULL);
        }
        glPixelStorei(GL_UNPACK_ROW_LENGTH,indexed->pitch);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,texw,texh,GL_RED_INTEGER,GL_UNSIGNED_BYTE,indexed->pixels);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        if(fx_active)room_texture();
        bind2(1,tex[1]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,256,1,GL_RGBA,GL_UNSIGNED_BYTE,indexed->format->palette->colors);
    }else{
        bind2(2,tex[2]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,screen->w,screen->h,0,GL_RGBA,GL_UNSIGNED_BYTE,screen->pixels);
    }
    sampler(prog,"silhouettes",0);
    sampler(prog,"dress",0);
    sampler(prog,"contour",0);
    sampler(prog,"illuminate",0);
    int active=(aa || hi_ready) && upload_mask();
    int high=active && hi_ready && hi_w==sw && hi_h==sh;
    int check=verify && (frames<3 || frames%60==0);
    sampler(prog,"useResolved",0);
    if(check && active){
        sampler(prog,"smoothEdges",0);
        glDrawArrays(GL_TRIANGLES,0,3);
        check_pixels(x,y,0);
    }
    sampler(prog,"smoothEdges",active && aa);
    if(check && high && aa){
        glDrawArrays(GL_TRIANGLES,0,3);
        check_pixels(x,y,1);
    }
    int hd=high && material_count>0;
    int fx=high && lighting;
    if((hd || fx) && check && resolve_scene(x,y,0,0)){
        sampler(prog,"useResolved",1);
        glDrawArrays(GL_TRIANGLES,0,3);
        check_pixels(x,y,2);
        sampler(prog,"useResolved",0);
    }
    if(hd && fx && check && resolve_scene(x,y,1,0)){
        sampler(prog,"useResolved",1);
        glDrawArrays(GL_TRIANGLES,0,3);
        check_pixels(x,y,3);
        sampler(prog,"useResolved",0);
    }
    if(high && !resolve_scene(x,y,hd,fx)){
        fprintf(stderr,"GL SSAA disabled after resolve error\n");
        fx=high=ssaa=hi_ready=0;
    }
    if(fx && !build_glow(x,y)){
        fprintf(stderr,"GL lights disabled after glow error\n");
        fx=lighting=0;
    }
    if(fx && check)fprintf(stderr,"GL lighting frame=%d lights=%d shadow_pixels=%d protected=%d glow=%dx%d turn=%u\n",
        frames,light_count,shadow_pixels,protected_sprites,gw,gh,(unsigned)render_anim_turn);
    sampler(prog,"illuminate",fx);
    sampler(prog,"useResolved",high);
    int dressed=high && actors_active;
    if(check && dressed){
        glDrawArrays(GL_TRIANGLES,0,3);
        check_pixels(x,y,fx?4:hd?3:2);
        free(actor_reference);
        actor_reference=malloc((size_t)x*y*4);
        if(actor_reference)glReadPixels(0,0,x,y,GL_RGBA,GL_UNSIGNED_BYTE,actor_reference);
        fprintf(stderr,"GL sprite frame=%d agents=%u people=%u vehicle_faces=%u agent_pixels=%u people_pixels=%u vehicle_pixels=%u\n",
            frames,actor_counts[0],actor_counts[1],actor_counts[2],actor_pixels[0],actor_pixels[1],actor_pixels[2]);
    }
    sampler(prog,"dress",dressed);
    Uint8 *plain=NULL;
    if(check && dressed && aa && indexed && indexed->w==x && indexed->h==y){
        plain=malloc((size_t)x*y*4);
        if(plain){
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,x,y,GL_RGBA,GL_UNSIGNED_BYTE,plain);
            if(frames==120 && getenv("SWFX_GL_CAPTURE")){
                SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,x,y,32,SDL_PIXELFORMAT_RGBA32);
                if(snap){
                    for(int j=0;j<y;j++)memcpy((Uint8*)snap->pixels+j*snap->pitch,plain+4*(y-1-j)*x,4*x);
                    SDL_SaveBMP(snap,"metro-raw.bmp");SDL_FreeSurface(snap);
                }
            }
        }
    }
    int bodies=dressed && shape_on && (shape_count || civil_count || car_count);
    if(bodies && shape_count){
        GLint pins[128]={0},circuits[128]={0},hardware[128]={0};
        if(!verify || getenv("SWFX_DOSSIER_TEST")){
            if(!vga_palette[15][0])vga_colors();
            int dressed_agents=0;
            for(int j=0;j<shape_count;j++){
                int a=career_slot(coat_owner[j]);
                if(a<0)continue;
                const Uint8 *rgb=vga_palette[trim(a)+12];
                pins[j]=rgb[0]|(rgb[1]<<8)|(rgb[2]<<16);
                if(bio_pose(coat_owner[j])&4)pins[j]|=1<<24;
                circuits[j]=cyber_visual(a);hardware[j]=weapon_details(coat_owner[j]);
                dressed_agents++;
            }
            if(verify && frames==60)fprintf(stderr,"GL career uniforms=%d\n",dressed_agents);
        }
        glUniform1iv(glGetUniformLocation(prog,"hardware[0]"),shape_count,hardware);
        glUniform1iv(glGetUniformLocation(prog,"circuits[0]"),shape_count,circuits);
        glUniform1iv(glGetUniformLocation(prog,"insignia[0]"),shape_count,pins);
        glUniform1iv(glGetUniformLocation(prog,"spill[0]"),shape_count,spill);
        glUniform1iv(glGetUniformLocation(prog,"wear[0]"),shape_count,damage);
        glUniform1iv(glGetUniformLocation(prog,"identity[0]"),shape_count,identities);
    }
    sampler(prog,"silhouettes",bodies && !check);
    sampler(prog,"contour",dressed && aa);
    glDrawArrays(GL_TRIANGLES,0,3);
    if(plain){
        Uint8 *post=malloc((size_t)x*y*4);
        if(post){
            glReadPixels(0,0,x,y,GL_RGBA,GL_UNSIGNED_BYTE,post);
            int changed=0,invalid=0,poses=0;
            for(int j=0;j<y;j++)for(int i=0;i<x;i++){
                int k=4*((y-j-1)*x+i),a=j*x+i;
                if(!memcmp(plain+k,post+k,3))continue;
                changed++;
                if(!actors[a].layer || (mask[j*mask_width+i/8]&(1<<(i%8))) ||
                   ((i==0 || actors[a-1].layer) && (i==x-1 || actors[a+1].layer) &&
                    (j==0 || actors[a-x].layer) && (j==y-1 || actors[a+x].layer)))invalid++;
            }
            for(int i=0;i<8;i++)poses+=__builtin_popcount(walk_mask[i]);
            fprintf(stderr,"GL contour frame=%d changed=%d outside=%d walk=%d/48\n",frames,changed,invalid,poses);
            free(post);
        }
        free(plain);
    }
    if(check) check_pixels(x,y,dressed?5:fx?4:high?(hd?3:2):active);
    if(check && bodies){
        size_t bytes=(size_t)x*y*4;
        Uint8 *before=malloc(bytes),*after=malloc(bytes);
        if(before)glReadPixels(0,0,x,y,GL_RGBA,GL_UNSIGNED_BYTE,before);
        sampler(prog,"silhouettes",1);
        glDrawArrays(GL_TRIANGLES,0,3);
        if(before && after && x==hi_w && y==hi_h){
            glReadPixels(0,0,x,y,GL_RGBA,GL_UNSIGNED_BYTE,after);
            unsigned changed=0,outside=0,expanded=0,civilians=0;
            for(int j=0;j<y;j++)for(int i=0;i<x;i++){
                int k=4*((y-j-1)*x+i);
                if(!memcmp(before+k,after+k,3))continue;
                int pose=shapes[j*x+i].pose;
                changed++;
                int civil=pose?((identities[(pose&127)-1]&255)>CIV_FIRST):(shapes[j*x+i].bg==1 && actors[j*x+i].layer);
                civilians+=civil;
                int car=!pose && shapes[j*x+i].bg>=2 && actors[j*x+i].layer;
                if((!pose && !civil && !car) || (mask[j*mask_width+i/8]&(1<<(i%8))))outside++;
                if(pose && pose<128)expanded++;
            }
            if(coachwork)fprintf(stderr,"GL cars frame=%d paint=%u glass=%u lamps=%u tyres=%u decals=%u damaged=%u\n",
                frames,car_stats[1]+car_stats[8],car_stats[2],car_stats[3]+car_stats[4]+car_stats[6],car_stats[5],car_stats[7],car_damaged);
            fprintf(stderr,"GL crowd frame=%d models=%d reused=%d angles=%02x phases=%02x\n",
                frames,crowd_drawn,crowd_hits,crowd_angles,crowd_phases);
            fprintf(stderr,"GL cittadini frame=%d count=%d pixels=%u\n",frames,civil_count,civilians);
            fprintf(stderr,"GL sagome frame=%d count=%d changed=%u expanded=%u outside=%u\n",frames,shape_count,changed,expanded,outside);
            if(frames==120 && getenv("SWFX_GL_CAPTURE")){
                SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,x,y,32,SDL_PIXELFORMAT_RGBA32);
                if(snap){
                    for(int j=0;j<y;j++)memcpy((Uint8*)snap->pixels+j*snap->pitch,after+4*(y-1-j)*x,4*x);
                    SDL_SaveBMP(snap,"sagome.bmp");SDL_FreeSurface(snap);
                }
            }
            if(frames==120)probe_implants(x,y,after,before);
        }
        free(before);free(after);
    }
    if(check && frames==120 && bodies && citizen_vga && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_VGA_SHOWCASE")){
        GLint sample[128];
        memcpy(sample,identities,sizeof sample);
        int n=0;
        const unsigned style[]={0,0x001b,0x06c0,0x46db},gun[]={1,2,3,4};
        for(int i=0;i<shape_count && n<4;i++)if((sample[i]&255)<=CIV_FIRST){
            sample[i]=(sample[i]&255)|(style[n]<<8)|(gun[n]<<23);
            n++;
        }
        GLint loc=glGetUniformLocation(prog,"identity[0]");
        glUniform1iv(loc,shape_count,sample);
        glDrawArrays(GL_TRIANGLES,0,3);
        glUniform1iv(loc,shape_count,identities);
    }
    if(dressed && ocular_mode()==1){
        if(check && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_EYE_TEST") && x==hi_w && y==hi_h)
            probe_native_heat(x,y,bodies);
        sampler(prog,"thermal",1);
        glDrawArrays(GL_TRIANGLES,0,3);
        sampler(prog,"thermal",0);
    }
    if(high)draw_fx(x,y,check);
    if(check_uploads && frames==240){
        report_sprite_upload("actors",&clothing_upload);
        report_sprite_upload("poses",&pose_upload);
    }
    arc_render(x,y);
    if(wall_track)wall_set_view(saved_view);
    GLenum e=glGetError();
    if(e) fprintf(stderr,"GL frame error %x\n",e);
    SDL_GL_SwapWindow(w);indexed=NULL;frames++;
    if(verify && getenv("SWFX_GL_HIDDEN") &&
       (env_test && getenv("SWFX_SMOKE_TEST") ?
        (frames>=241 && (smoke_trails.tick>=151 || frames>=481)) :
        frames==(wing_test?761:burn_clip?481:241))){
        SDL_Event quit={.type=SDL_QUIT};
        SDL_PushEvent(&quit);
    }
    return 0;
}
static void free_ground(void);
void __wrap_SDL_Quit(void)
{
    free(ss_reference);ss_reference=NULL;
    free(shadow_mask);shadow_mask=NULL;
    free(actor_reference);actor_reference=NULL;
    free(shapes);free(after_shape);shapes=NULL;after_shape=NULL;shape_on=0;
    free(actors);free(backdrop);actors=NULL;backdrop=NULL;
    free(scene);free(mask);scene=mask=NULL;sw=0;
    cleanup();free_ground();__real_SDL_Quit();
}
#include "terrain.inc"
#include "shell.inc"
#include "cover.inc"
