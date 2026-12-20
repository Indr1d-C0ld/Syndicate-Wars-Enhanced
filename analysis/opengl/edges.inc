// SPDX-License-Identifier: GPL-2.0-or-later
#include "bfscreen.h"
extern void __real_draw_hud(int);
static int material_count;
static GLuint paint_tex;
static GLuint mask_tex,hi_tex,visible_tex;
static int ssaa,hi_ready,hi_w,hi_h;
static GLuint resolve_tex,resolve_fbo;
static int rw,rh;
static Uint8 visible[320*1440];
static int aa, sw, sh, mask_width;
static Uint8 *scene, *mask;

// Keep one copy in host memory. Only the one-bit overlay mask crosses the bus.
void __wrap_draw_hud(int thing)
{
    int w=lbDisplay.PhysicalScreenWidth,h=lbDisplay.PhysicalScreenHeight;
    int pitch=lbDisplay.GraphicsScreenWidth;
    sw=0;
    if((aa || ssaa) && context && lbDisplay.WScreen && w>0 && w<=pitch && w<=2560 &&
       h>0 && h<=lbDisplay.GraphicsScreenHeight && h<=1440){
        if(!scene) scene=malloc(2560*1440);
        if(!mask) mask=malloc(320*1440);
        if(scene && mask){
            sw=w;sh=h;mask_width=(w+7)/8;
            for(int y=0;y<h;y++) memcpy(scene+y*w,lbDisplay.WScreen+y*pitch,w);
        }
    }
    __real_draw_hud(thing);
}

static int upload_mask(void)
{
    if(!sw || !indexed || sw!=indexed->w || sh!=indexed->h) return 0;
    for(int y=0;y<sh;y++){
        const Uint8 *row=(const Uint8*)indexed->pixels+y*indexed->pitch;
        const Uint8 *before=scene+y*sw;
        for(int x=0;x<sw;x+=8){
            unsigned bits=0;
            if(x+8>sw || memcmp(row+x,before+x,8))
                for(int i=0;i<8 && x+i<sw;i++) bits|=(row[x+i]!=before[x+i])<<i;
            mask[y*mask_width+x/8]=bits;
        }
    }
    bind2(3,mask_tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,mask_width,sh,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,mask);
    return 1;
}

// Directional, single-frame edge smoothing. Estimate the dominant tangent,
// then search both ways for the ends of the stair step. Only blend across
// the edge when the nearer endpoint turns towards the current pixel.
static const char *edges =
"uniform usampler2D highRes,visibility,nativeGeom; uniform bool resolving,useResolved; uniform sampler2D resolved;\n"
"uniform usampler2D overlay; uniform bool smoothEdges;\n"
"bool hud(ivec2 p){uint bits=texelFetch(overlay,ivec2(p.x/8,p.y),0).r;"
" return (bits & (1u<<uint(p.x&7)))!=0u;}\n"
"vec3 sampleAt(ivec2 p){p=clamp(p,ivec2(0),textureSize(indices,0)-1);"
" if(useResolved)return texelFetch(resolved,p,0).rgb;"
" int i=int(texelFetch(indices,p,0).r);return texelFetch(palette,ivec2(i,0),0).rgb;}\n"
"float luma(vec3 c){return dot(c,vec3(.299,.587,.114));}\n"
"float lum(ivec2 p){return luma(sampleAt(p));}\n"
"vec3 filtered(ivec2 p){vec3 center=sampleAt(p);"
" if(!smoothEdges || hud(p))return center;"
" ivec2 X=ivec2(1,0),Y=ivec2(0,1);"
" float c=luma(center),n=lum(p-Y),s=lum(p+Y),w=lum(p-X),e=lum(p+X);"
" float hi=max(c,max(max(n,s),max(w,e))),lo=min(c,min(min(n,s),min(w,e)));"
" if(hi-lo<max(.045,.14*hi)) return center;"
" float nw=lum(p-X-Y),ne=lum(p+X-Y),sw=lum(p-X+Y),se=lum(p+X+Y);"
" float h=abs(nw+sw-2*w)+2*abs(n+s-2*c)+abs(ne+se-2*e);"
" float v=abs(nw+ne-2*n)+2*abs(w+e-2*c)+abs(sw+se-2*s);"
" ivec2 along=h>=v?X:Y,across=h>=v?Y:X;"
" float a=h>=v?n:w,b=h>=v?s:e;"
" if(abs(a-c)>abs(b-c)){across=-across;b=a;}"
" ivec2 q=p+across;"
" if(abs(b-c)<.035 || any(lessThan(q,ivec2(0))) || any(greaterThanEqual(q,textureSize(indices,0))) || hud(q))return center;"
" float mid=.5*(c+b),cut=.25*abs(c-b),d1=0.,d2=0.,l=0.,r=0.;"
" for(int i=1;i<=10;i++){"
" if(d1==0.){l=.5*(lum(p-i*along)+lum(q-i*along))-mid;if(abs(l)>=cut)d1=float(i);}"
" if(d2==0.){r=.5*(lum(p+i*along)+lum(q+i*along))-mid;if(abs(r)>=cut)d2=float(i);}"
" if(d1*d2>0.)break;}"
" if(d1==0.)d1=11.;if(d2==0.)d2=11.;"
" float weight=(d1<d2?l:r)*(c-mid)<0. ? .5-min(d1,d2)/(d1+d2):0.;"
" float sub=clamp(abs((2.*(n+s+w+e)+nw+ne+sw+se)/12.-c)/(hi-lo),0.,1.);"
" weight=max(weight,.38*smoothstep(.22,.85,sub));"
" return mix(center,sampleAt(q),weight);}\n";

// Resolve four independently shaded samples in RGB. Missing coverage at
// software boundaries uses the native pixel. Keep the CPU detail adjustment.
static const char *resolve =
"uniform bool usePack; uniform sampler2D paintMap;"
"vec3 resolveAt(ivec2 p){"
" if(hud(p))return sampleAt(p);"
" uint bits=texelFetch(visibility,ivec2(p.x/8,p.y),0).r;"
" bool shadowed=soften && shadeAt(p)>.5;"
" if(!shadowed && (bits&(1u<<uint(p.x&7)))==0u)return sampleAt(p);"
" int base=int(texelFetch(nativeGeom,p,0).r);"
" vec3 raw=texelFetch(palette,ivec2(base,0),0).rgb;"
" vec3 sum=vec3(0);"
" vec2 edge=min(vec2(p),vec2(textureSize(indices,0)-p-1));"
" float transition=smoothstep(.04,.18,min(edge.x,edge.y)/float(textureSize(indices,0).y));"
" for(int j=0;j<4;j++){"
" uvec2 s=texelFetch(highRes,2*p+ivec2(j&1,j>>1),0).rg;"
" vec3 c=s.y==0u?raw:texelFetch(palette,ivec2(int(s.x),0),0).rgb;"
" if(usePack){vec4 d=texelFetch(paintMap,2*p+ivec2(j&1,j>>1),0);"
" c=mix(c,d.rgb*texelFetch(palette,ivec2(4,0),0).rgb,d.a*transition);}"
" sum+=c;}"
" vec3 result=sum*.25+(shadowed?vec3(0):.5*(sampleAt(p)-raw));"
" if(soften)result*=1.-vec3(.46,.43,.36)*penumbra(p);"
" return clamp(result,0.,1.);}";
