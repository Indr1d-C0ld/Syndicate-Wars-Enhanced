// SPDX-License-Identifier: GPL-2.0-or-later
// Run the actual optical fragment shader against an unobstructed test card.
#include "renderer.c"
#include <assert.h>

enum { Width=480, Height=270, Pixels=Width*Height };
typedef Uint8 Pixel[4];
static Pixel card[4*Pixels],before[Pixels],after[Pixels];

static void sample_flow(Uint32 tick,Pixel *out){
    glClear(GL_COLOR_BUFFER_BIT);
    optical_time(tick);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,Width,Height,GL_RGBA,GL_UNSIGNED_BYTE,out);
    assert(glGetError()==GL_NO_ERROR);
}

static int flow_differences(int layer){
    int changed=0;
    for(int i=0;i<Pixels;i++){
        if(layer==SHAFT)changed+=before[i][3]!=after[i][3];
        else changed+=memcmp(before[i],after[i],3)!=0;
    }
    return changed;
}

static void check_flow(int layer){
    sampler(optic_program,"effect",layer);
    // Previous reset, a later reset, the full clock and the first lattice
    // crossings of the different octaves, including the sine component.
    Uint32 ticks[]={1048576,2097152,0};
    const double rates[]={.13,.29,1.66,.29*.67,1.66*.67,.29*.77,1.66*.77,
                          .29*2.7+1,1.66*2.7+1,512./6.283185307179586};
    int worst=0;
    for(unsigned i=0;i<SDL_arraysize(ticks)+SDL_arraysize(rates);i++){
        Uint32 end=i<SDL_arraysize(ticks)?ticks[i]:
            (Uint32)ceil(4294967296./round(rates[i-SDL_arraysize(ticks)]*4096.));
        sample_flow(end-1,before);
        sample_flow(end,after);
        int delta=flow_differences(layer);
        if(delta>worst)worst=delta;
        // A 1/4096 s step should touch only sparse quantisation boundaries.
        assert(delta<Pixels/100);
        sample_flow(end,before);
        assert(!memcmp(before,after,sizeof before));
    }
    sample_flow(0,before);
    sample_flow(4096,after);
    int moving=flow_differences(layer);
    assert(moving>Pixels/20);
    printf("GL drift layer=%d boundaries=%zu peak=%d/%d paused=0 moving=%d\n",
           layer,SDL_arraysize(ticks)+SDL_arraysize(rates),worst,Pixels,moving);
}

static void check_sprite_maps(void){
    // Alternate dimensions, cross row bands, disappear, then leave the map
    // empty. The hidden readback compares every byte, including empty pixels.
    const int sizes[][2]={{257,67},{1,1},{320,1440},{257,67}};
    SpriteUpload map={0};
    GLuint texture;
    glGenTextures(1,&texture);bind2(13,texture);
    check_uploads=1;
    for(unsigned s=0;s<SDL_arraysize(sizes);s++){
        int w=sizes[s][0],h=sizes[s][1];
        assert(w*h<=(int)SDL_arraysize(card));
        for(int pass=0;pass<6;pass++){
            SpriteSpan occupied[SPRITE_BANDS]={0};
            memset(card,0,4*w*h);
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                if(pass==0 || (pass==1 && x==0) || (pass==2 && x==w-1) ||
                   (pass==3 && y==h-1 && x==w/2)){
                    card[y*w+x][pass%4]=pass+1;
                    include_sprite_pixel(&occupied[y/SPRITE_ROWS],x);
                }
            }
            Uint64 prior=map.sent;
            upload_sprite_map(&map,occupied,card,w,h);
            assert(!map.errors && map.allocations==s+1);
            if(pass==5)assert(map.sent==prior);
            GLint stride=-1;
            glGetIntegerv(GL_UNPACK_ROW_LENGTH,&stride);
            assert(!stride && glGetError()==GL_NO_ERROR);
        }
    }
    report_sprite_upload("synthetic",&map);
    check_uploads=0;
    glDeleteTextures(1,&texture);
}

int main(void){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);
    window=SDL_CreateWindow("Optics",0,0,Width,Height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    assert(window);
    context=SDL_GL_CreateContext(window);
    assert(context);
    const char *vertex=
        "#version 330 core\n"
        "uniform int effect;out vec2 uv;flat out vec4 paint,params;"
        "void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.;"
        "gl_Position=vec4(uv,0.,1.);paint=vec4(1.);params=vec4(effect,0.,43.,0.);}";
    optic_program=program(vertex,optic_fragment,0);
    assert(optic_program);
    glUseProgram(optic_program);
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glUniform2f(glGetUniformLocation(optic_program,"screenSize"),Width,Height);
    // Unique RGB value at every source pixel reveals even one-pixel refraction.
    for(int i=0;i<Pixels;i++){
        card[i][0]=i;card[i][1]=i>>8;card[i][2]=i>>16;card[i][3]=255;
    }
    GLuint textures[3];glGenTextures(3,textures);
    bind2(0,textures[0]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,Width,Height,0,GL_RGBA,GL_UNSIGNED_BYTE,card);
    for(int i=1;i<=2;i++){
        bind2(i,textures[i]);
        memset(card,i==1?0:255,sizeof card);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,2*Width,2*Height,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,card);
    }
    sampler(optic_program,"image",0);
    sampler(optic_program,"overlay",1);
    sampler(optic_program,"people",1);
    sampler(optic_program,"outlines",1);
    sampler(optic_program,"visibility",2);
    sampler(optic_program,"geometry",2);
    glViewport(0,0,Width,Height);
    glDisable(GL_DITHER);
    check_flow(SHAFT);
    check_flow(THERMAL);
    check_sprite_maps();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
