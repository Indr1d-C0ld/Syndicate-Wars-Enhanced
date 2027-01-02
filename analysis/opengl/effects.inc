// SPDX-License-Identifier: GPL-2.0-or-later
// Visual events. The optional single-player city simulation applies contacts in the turn hook.
enum PulseKind {FLASH_FX,STRIKE_FX,BURST_FX,RUBBLE_FX,EXHAUST_FX,FIRE_FX,GLASS_FX,DISCHARGE_FX};
enum BlastProfile {CONVENTIONAL,INCENDIARY,PLASMA,ELECTRIC};
typedef struct {int kind,id,x,y,z;Uint32 birth,seed;int life,marked,profile,contact;float power;int depth;} Pulse;
typedef struct {int type,uid,hp;Uint32 when;} HealthSample;
typedef struct {float xywh[4],color[4],effect[4];} Billboard;
static Pulse pulses[64];
static int weapon_details(const struct Thing *);
static struct {int look,uid;} shot_origin[64];
static void draw_scar_chips(void);
static void draw_tactical(void);
static void stage_retreat(void);
static void stage_navigation(void);
static void draw_tracks(void);
static void draw_drill(void);
static int guide_enabled,guide_focus; // 0 hides the squad sketch, 1..4 select a HUD slot.
static int guide_surface; // Show distance on rubble instead of total distance in previews.
static int fire_watch_mode;
static int fire_watch_status(int *orders,int *previews);
// Lower nonzero values have priority while a request is pending.
enum { REQUEST_OTHER=1, REQUEST_QUIETER, REQUEST_CLEANER, REQUEST_FASTER, REQUEST_PREVIEW };
enum { ROUTE_UNCHANGED, ROUTE_FLANK, ROUTE_OPENING, ROUTE_QUEUED, ROUTE_DECLINED, ROUTE_BUSY,
       ROUTE_PREVIEW_FLANK, ROUTE_PREVIEW_GATE, ROUTE_QUIETER, ROUTE_CANCELLED,
       ROUTE_CLEANER, ROUTE_NOT_CLEANER, REPORT_TURNS=32 };
typedef struct {
    int state,before,after;
    unsigned tick;
    int time_pct,peers_before,peers_after,revised;
    int rough_before,rough_after,request;
} RouteReport;
static int guide_report(int,RouteReport *);
static int best_sketch(const RouteReport views[4]);
static int quieter_sketch(const RouteReport views[4]);
static int cleaner_sketch(const RouteReport views[4]);
static int guide_key(const SDL_KeyboardEvent *key);
static void draw_route_guide(void);
static void guide_clear_panels(Billboard *,int,const Uint8 *,int,int);
static void report_guide(void);
static int guide_count,guide_dots;
static void report_scars(void);
static void frontage_report(void);
static int frontage_test;
static int scar_test,breach_test,breach_fire_test,flash_test;
static void report_partial(void);
static int wall_test,wall_owner,fx_depth,heap_cursor;
static Uint8 glazed[THINGS_LIMIT];
static Pulse heaps[32];
static void start_ruin(int,Pulse);
static int wing_parent;
static void topple_report(void);
static void wing_clear(void);
static void wing_report(void);
static void shell_bind(int,int);
static void shell_clear(void);
static void shell_spray(void);
static void room_particles(void);
static void flight_particles(void);
static void shell_report(void);
static HealthSample health_history[THINGS_LIMIT];
static Billboard motes[896];
static int fx_active,fx_demo,fx_count;
static unsigned fx_types,fx_real,fx_cursor;
static Uint32 fx_time;
static GLuint plume_program;
// A draw list may be presented more than once. Take measurements while
// preparing the effects and report them for the actual displayed frame.
static int wall_count,wall_hits,wall_glass,wall_near,wall_far;
typedef struct {int falling,settled,drawn;} PanelStats;
typedef struct {int seen,particles,burning,arcs,lamps;} ImpactStats;
static PanelStats panel_stats;
static int chain_test,chain_stage,room_test;
static struct {int count,open,lit,flames,shards;SurfaceLamp lights[4];} interiors;
static float chain_growth,wind_x,wind_y;
typedef struct {int chips,bounced,smoke,waiting;} Dynamics;
static Dynamics dynamics,secondary;
static ImpactStats impact_stats;
static int settled_count,fire_lights;
#include "panels.inc"
typedef struct {
    PanelPoint pos;
    float nx,nz,age,heat,blast;
    unsigned seed;
    int owner;
    float lifetime;
} Vent;
static Vent vents[6];
static int vent_count,burn_clip;
static struct {int sparks,smoke,jets,bursts;} vent_stats;
#include "environment.inc"
static const char *plume_vertex=
"#version 330 core\n"
"uniform vec4 data[192]; uniform vec2 screenSize;out vec2 uv;flat out vec4 paint,params;"
"void main(){int i=3*(gl_VertexID/6),j=gl_VertexID%6;vec4 box=data[i];paint=data[i+1];params=data[i+2];"
"uv=vec2((j==1||j==4||j==5)?1.:-1.,(j==2||j==3||j==5)?1.:-1.);"
"float a=params.y;vec2 p=box.xy+mat2(cos(a),sin(a),-sin(a),cos(a))*(uv*box.zw);"
"if((params.x>=5. && params.x<=10.) || (params.x>=17. && params.x<22.))p=box.xy+box.zw*uv.x+params.yz*uv.y;"
"gl_Position=vec4((2.*p/screenSize-1.)*vec2(1,-1),0,1);}";
static const char *plume_fragment=
"#version 330 core\n"
"uniform usampler2D overlay,geometry,visibility,occupants;uniform bool maskedCases;uniform vec2 screenSize;in vec2 uv;flat in vec4 paint,params;out vec4 color;"
"float hash(vec2 p){vec3 a=fract(p.xyx*vec3(.103,.111,.097));a+=dot(a,a.yzx+17.33);return fract((a.x+a.y)*a.z);}"
"float noise2(vec2 p){vec2 b=floor(p),f=smoothstep(vec2(0),vec2(1),fract(p));"
"return mix(mix(hash(b),hash(b+vec2(1,0)),f.x),mix(hash(b+vec2(0,1)),hash(b+1.),f.x),f.y);}"
"float density3(vec3 p){float z=floor(p.z);vec2 offset=vec2(13.,31.);"
"return mix(noise2(p.xy+offset*z),noise2(p.xy+offset*(z+1.)),smoothstep(0.,1.,fract(p.z)));}"
"void main(){ivec2 p=ivec2(gl_FragCoord.xy);p.y=int(screenSize.y)-1-p.y;"
"if((texelFetch(overlay,ivec2(p.x/8,p.y),0).r & (1u<<uint(p.x&7)))!=0u)discard;"
"if(((params.x>=5. && params.x<=10.)||(params.x>=17. && params.x<25.)) && "
"(texelFetch(visibility,ivec2(p.x/8,p.y),0).r & (1u<<uint(p.x&7)))==0u)discard;"
"uint d=texelFetch(geometry,2*p,0).g;"
"if(d>1u && params.w>float(d)+2.)discard;"
"float r=length(uv);float alpha=paint.a;vec3 c=paint.rgb;int kind=int(params.x);"
"if(((kind>=33 && kind<=36)||(kind>=42 && kind<=47)) && maskedCases && (texelFetch(occupants,p,0).b&128u)!=0u)discard;"
#include "fire_watch_shader.inc"
// Keep preview dots on visible roads. Amber rings announce slower
// ground, solid amber discs sit on it. Keep the two legible in grayscale.
"else if(kind==44){if((d!=1u && d!=255u) || (texelFetch(visibility,ivec2(p.x/8,p.y),0).r & (1u<<uint(p.x&7)))==0u)discard;"
"float aa=clamp(.55*fwidth(r),.05,.2);"
"float edge=params.z>0.?.70:.52;"
"float ink=1.-smoothstep(edge-aa,edge+aa,r);"
"if(params.z==1.)ink*=smoothstep(.36-aa,.36+aa,r);"
"c=mix(vec3(.01,.03,.08),c,ink);"
"alpha*=1.-smoothstep(.93-aa,.93+aa,r);}"
// Each numbered squad destination occupies just one masked billboard.
"else if(kind==43 && params.z>0.){ivec2 cell=ivec2(floor(uv*5.+vec2(1.5,2.5)));"
"bool digit=cell.x>=0 && cell.x<3 && cell.y>=0 && cell.y<5 && ((int(params.z)>>(3*cell.y+cell.x))&1)==1;"
"float aa=.55*fwidth(r);float border=1.-smoothstep(.085-aa,.085+aa,abs(r-.79));"
// Reverse the numeral against an ivory centre for the previewed
// teammate. Keep the original coloured rim, silhouette and depth mask.
"vec3 dark=vec3(.015,.05,.11);"
"if((int(params.z)&32768)!=0){"
"float centre=1.-smoothstep(.625-aa*.55,.625+aa*.55,r);"
"c=digit?dark:mix(mix(dark,c,border),vec3(1.,.988,.87),centre);}"
"else c=digit?vec3(1.):mix(dark,c,border);alpha*=1.-smoothstep(.96-aa,.96+aa,r);}"
// One amber bar on the approach and two on the rubble itself.
"else if(kind==42 && params.z>0.){vec2 q=abs(uv);"
"float stripe=params.z>1.5?abs(abs(uv.x+.53)-.19)-.095:abs(uv.x+.43)-.115;"
"float bars=max(stripe,q.y-.53);"
"float tip=max(abs(uv.x+.83*q.y-.60)-.15,q.y-.63);"
"float aa=clamp(.48*fwidth(uv.x),.035,.10);"
"c=mix(vec3(.015,.04,.07),c,1.-smoothstep(-aa,aa,tip));"
"c=mix(c,vec3(1.,.61,.07),1.-smoothstep(-aa,aa,bars));"
"alpha*=1.-smoothstep(.10,.10+aa,min(bars,tip));}"
"else if(kind==42||kind==43){vec2 q=abs(uv);float e=kind==42?max(abs(uv.x+.88*q.y-.29)-.18,q.y-.66):abs(q.x+q.y-.65)-.10;"
"float aa=clamp(.52*fwidth(e),.04,.18);float line=1.-smoothstep(-aa,aa,e);"
"c=mix(vec3(.015,.07,.11),c,line);alpha*=1.-smoothstep(.17,.17+aa,e);}"
"else if(kind==33){float n=noise2(uv*5.+params.z);float d=r+.41*(n-.5);"
"alpha*=1.-smoothstep(.31,.91,d);c*=.6+.74*n;}"
"else if(kind==34){alpha*=1.-smoothstep(.15,.94,r);c+=.35*(1.-r);}"
"else if(kind==0){vec2 t=uv*2.7+params.z;float n=.60*noise2(t)+.27*noise2(t*2.7)+.13*noise2(t*6.);"
"alpha*=1.-smoothstep(.16,.88,r+.83*(n-.5));c*=.62+.77*n-.25*uv.y;}"
"else if(kind==1){float hot=exp(-r*r*44.);"
"c+=vec3(.75,.76,.55)*hot;alpha*=min(1.,hot*1.6+exp(-r*r*5.)*.46+.4*exp(-abs(uv.y)*40.)*(1.-abs(uv.x)));}"
"else if(kind==2){alpha*=1.-smoothstep(.2,1.,r);c+=.44*(1.-r);}"
"else if(kind==32 || kind==36){float u=uv.x,v=uv.y+.21*sin(4.*u+params.z+params.y*.45);"
"float edge=max(abs(u)+.14*sin(14.*v),abs(v)+.23*u);"
"alpha*=1.-smoothstep(.62,1.,edge);c*=.91+.32*sin(4.*u+params.z+params.y*.45);"
"c+=vec3(.18,.17,.13)*smoothstep(.43,.75,abs(v))*step(.0,sin(u*14.+params.z));}"
"else if(kind==35 || kind==37){float e=max(abs(uv.x+.15*uv.y),abs(uv.y+.24*uv.x)+.21*uv.x);"
"float bevel=smoothstep(.37,.84,e);float glint=exp(-19.*pow(abs(uv.x-.54*sin(params.y+params.z)),2.));"
"alpha*=1.-smoothstep(.68,1.,e);c*=.46+.39*glint;c+=vec3(.44,.51,.55)*bevel+vec3(.35)*step(uv.y,-.32);}"
"else if(kind==3){float edge=max(abs(uv.x+.22*uv.y),abs(uv.y-.18*uv.x));alpha*=1.-smoothstep(.6,.9,edge);c*=uv.y<-.3?1.55:.78;}"
"else if(kind>=5 && kind<=10){vec2 d=abs(uv);float edge=max(d.x,d.y);"
"float aa=clamp(fwidth(edge)*.65,.035,.28);float chip=noise2(uv*12.);"
"alpha*=1.-smoothstep(.95-aa,.95+aa,edge+.09*(chip-.45));"
"if(kind==6 || kind==9){float side=uv.x+.48*uv.y;"
"alpha*=1.-smoothstep(-aa,aa,side);c+=.49*exp(-abs(side)*12.);}"
"else if(kind==7){alpha*=1.-smoothstep(.72,1.1,r+.18*chip);c*=.54+.8*chip;}"
"else if(kind==10){if(abs(uv.x)<.38 && abs(uv.y)<.29)c=vec3(.025);"
"else if(fract(uv.x*5.)<.16)c+=vec3(.43,.28,.05);}"
"else c*=.75+.3*chip+.1*cos(uv.x*24.);"
"c*=mix(1.,uv.y>.73||uv.x<-.73?1.42:.43,smoothstep(.73-aa,.73+aa,edge));"
"c*=.46+.54*smoothstep(.0,.055+aa,abs(uv.y+.3*uv.x+.15*chip));}"
"else if(kind==11){float a=atan(uv.y,uv.x);float ray=pow(abs(cos(a*3.+params.z)),12.);"
"float k=r/(.32+.51*ray+.24*noise2(uv*8.+params.z));alpha*=1.-smoothstep(.24,1.,k);"
"c+=vec3(.69,.85,.86)*(1.-smoothstep(.0,.48,r));}"
"else if(kind==12){float v=abs(uv.y);float aa=clamp(.5*fwidth(uv.y),.025,.48);float core=1.-smoothstep(.025,.12+aa,v);"
"c=mix(c,vec3(1.,.98,.93),core*.91);alpha*=core+(1.-core)*.68*exp(-v*v*6.);}"
#include "fireball_shader.inc"
"else if(kind==38 || kind==39){"
"if(kind==39 && maskedCases && (texelFetch(occupants,p,0).b&128u)!=0u)discard;"
"vec2 q=abs(uv);float edge=max(q.x,q.y);"
"alpha*=1.-smoothstep(.85,1.,edge);"
"float ridge=smoothstep(.57,.74,q.y)+smoothstep(.79,.88,q.x);"
"c*=.48+.38*ridge+.23*cos(uv.y*11.);"
"if(uv.x<-.62)c=vec3(.08,.1,.14);"
"if(uv.x>.69)c+=vec3(.32,.33,.31);"
"if(q.x<.55 && abs(uv.y-.18)<.21 && cos(uv.x*19.)>.25)c*=.23;"
"c+=vec3(.43,.48,.54)*exp(-55.*pow(abs(uv.y+.42*sin(params.z)),2.));}"
// Integrate a thin, turbulent condensation shell along the view ray.
"else if(kind==41){if(r>=1.)discard;float zmax=sqrt(1.-r*r);float fog=0.;"
"for(int i=0;i<5;i++){vec3 q=vec3(uv,zmax*(float(i)*.4-.8));"
"float n=density3(q*3.1+vec3(params.z,.5*params.z,params.z));"
"float d=length(q)+.32*(n-.5)-.72;fog+=exp(-46.*d*d)*n;}"
"alpha*=1.-exp(-.65*zmax*fog);c*=1.13-.25*uv.y;}"
"else if(kind==40){float y=uv.y;float n=noise2(uv*3.+params.z);"
"float x=uv.x+.31*sin(y*5.+params.z)+.28*(n-.5);"
"alpha*=exp(-10.*x*x)*(1.-smoothstep(.15,.94,abs(y)))*(.4+.6*n);}"
"else if(kind==31){vec2 q=uv;float t=params.z;"
"q.x+=.22*sin(4.*uv.y+t)+.17*(noise2(uv*5.+t)-.5);"
"float wisp=noise2(q*vec2(4.,2.)+vec2(t,-t));"
"alpha*=smoothstep(.0,.48,wisp)*(1.-smoothstep(.11,.91,length(q)+.4*(wisp-.5)));"
"c*=.73+.55*wisp-.17*q.y;}"
"else if(kind==29){if(maskedCases && (texelFetch(occupants,p,0).b&128u)!=0u)discard;"
"alpha*=1.-smoothstep(.08,1.,r);}"
"else if(kind==28 || kind==30){"
"if(kind==30 && maskedCases && (texelFetch(occupants,p,0).b&128u)!=0u)discard;"
"vec2 d=abs(uv);float edge=max(d.x,d.y);"
"alpha*=1.-smoothstep(.72,1.,edge);float glint=exp(-19.*pow(abs(uv.y+.26*sin(params.z)),2.));"
"c*=.46+.47*glint+.22*uv.y;c+=vec3(.54,.42,.18)*glint;"
"if(uv.x>.55)c*=.48;if(uv.x<-.52)c+=vec3(.23,.18,.1);"
"c*=1.-.53*exp(-140.*(uv.x+.52)*(uv.x+.52));"
"if(uv.x>.6 && d.y<.56)c*=.28;}"
"else if(kind==27){vec2 d=abs(floor(uv*params.z+.5));float m=max(d.x,d.y);"
"if(min(d.x,d.y)>0. && (m>1. || params.z<4.))discard;"
"c=mix(vec3(1.,1.,.91),c,smoothstep(0.,params.z,m));alpha*=1.-.73*m/params.z;}"
"else if(kind==26){float edge=abs(r-.88);float aa=clamp(fwidth(r),.004,.08);"
"alpha*=.36*exp(-edge*18.)+.64*(1.-smoothstep(.006,.011+aa,edge));"
"c+=vec3(.39,.42,.49)*exp(-edge*70.);}"
"else if(kind==14){float a=atan(uv.y,uv.x);float edge=r+.13*sin(5.*a)+.07*cos(3.*a);"
"float aa=clamp(fwidth(edge),.04,.38);alpha*=1.-smoothstep(.8-aa,.8+aa,edge);"
"float hot=params.z*(.33+.67*smoothstep(.15,.75,edge));"
"c+=vec3(1.,.24,.015)*hot+vec3(.95,.83,.26)*hot*hot;}"
"else if(kind==15){float n=.52*noise2(uv*3.+params.z)+.32*noise2(uv*8.+params.z)+.16*noise2(uv*19.);"
"alpha*=1.-smoothstep(.29,.98,r+.72*(.5-n));c*=.59+.69*n-.32*uv.y;}"
"else if(kind==16){float t=params.z;float y=.5-.5*uv.y;"
"vec2 st=vec2(uv.x*2.7,y*3.4-t*.66);"
"float swirl=noise2(st*.56+vec2(.17*t,0.))-.5;"
"float n=.56*noise2(st+swirl)+.29*noise2(2.4*st)+.15*noise2(5.2*st);"
"float x=uv.x+.58*swirl*y+.14*sin(y*8.-t)*y;"
"float flame=1.-y-abs(x)*(1.14+.52*y)+1.08*(n-.46);"
"alpha*=smoothstep(-.08,.14,flame)*smoothstep(.05,.29,y-abs(x)*.16)*(1.-smoothstep(.8,1.,y));"
"c=mix(vec3(.94,.069,.004),vec3(1.,.51,.026),smoothstep(.04,.48,flame));"
"c+=vec3(.04,.53,.77)*smoothstep(.47,.89,flame);}"
// Integrate extinction and scattered light from the front to the back
// of a noisy ellipsoid. The chord vanishes continuously at the edge.
"else if(kind==22 || kind==25){if(r>=1.)discard;float h=sqrt(1.-r*r);float trans=1.,light=0.;"
"for(int i=0;i<7;i++){float z=h*(1.-(float(i)+.5)*2./7.);vec3 pt=vec3(uv,z);"
"vec3 st=pt*2.35+vec3(params.z,.53*params.z,params.z);"
"float grain=.68*density3(st)+.32*density3(st*2.65);"
"float rho=max(0.,1.-dot(pt,pt)+1.55*(grain-.56));"
"float absorb=1.-exp(-.56*h*rho);"
"light+=trans*absorb*(.61+.28*z-.26*uv.y+.31*grain);trans*=1.-absorb;}"
"alpha*=1.-trans;c*=light/max(.001,1.-trans);}"
"else if(kind==24){float edge=max(-uv.x-.8,abs(uv.y)-.49*(1.-uv.x));"
"float aa=clamp(fwidth(edge)*.65,.025,.45);alpha*=1.-smoothstep(-aa,aa,edge);"
"c+=vec3(.42,.51,.56)*smoothstep(-.37,.0,edge);}"
"else if(kind==23){float y=abs(uv.y);alpha*=1.-smoothstep(.72,1.,y);"
"c*=.46+.76*smoothstep(.22,.6,y)+.18*noise2(uv*8.);"
"c+=vec3(.85,.33,.06)*params.z+vec3(.27,.23,.17)*smoothstep(.85,1.,abs(uv.x));}"
"else if(kind==18){c*=.46+.95*exp(-7.*uv.y*uv.y);alpha*=1.-smoothstep(.65,1.,abs(uv.y));}"
"else if(kind>=17){vec2 q=abs(uv);float d=max(q.x,q.y);"
"if(kind>=19)d=max(d,uv.x+uv.y+2.*fract(params.x)-1.);"
"float grit=noise2(uv*16.);float n=noise2(uv*4.);"
"float aa=clamp(.65*fwidth(d),.025,.26);"
"alpha*=1.-smoothstep(1.-aa,1.+aa,d+.068*(grit-.5));"
"c*=.61+.28*grit+.48*n;"
"c+=vec3(.18,.15,.13)*smoothstep(.82,.98,d)*(.38+grit);"
"float seam=abs(uv.x+.39*uv.y+.35*(n-.5)+.1*grit);"
"if(kind==21){float rib=cos(13.*uv.y);c*=.82+.19*rib;c+=vec3(.28)*smoothstep(.85,1.,rib);}"
"else if(kind==19){c=mix(c,paint.rgb,.54);c+=vec3(.28,.44,.49)*(smoothstep(.81,1.,d)+.72*(1.-smoothstep(.01,.085,seam)));}"
"else c*=.43+.57*smoothstep(.0,.08,seam);}"
"else alpha*=1.-smoothstep(.01,.08,abs(r-.84));"
"color=vec4(c,alpha);}";
static void fx_at(int,float,float,float,float,unsigned);
#include "optics.inc"
#include "ocular_test.inc"
#include "dynamics.inc"
#include "fireball.inc"
// Packed sprite-space lamp. Use the actual registered muzzle for every view.
static void flash_cloth(const GunDraw *g,float power){
    if(ballistic_test && getenv("SWFX_NO_SPILL"))return;
    if(power<=0 || g->slot<1 || g->slot>127)return;
    Barrel b=tips[g->pose];
    int hue=g->weapon==WEP_LASER?2:g->weapon==WEP_QDEVASTATOR?3:
        g->weapon==WEP_ELLASER || g->weapon==WEP_BEAM?1:0;
    int level=SDL_clamp(lrintf(255*power),0,255);
    GLint *dst=spill+g->slot-1;
    if(level>((*dst>>16)&255))
        *dst=lrintf(255*b.x)|(lrintf(255*b.y)<<8)|(level<<16)|(hue<<24);
    // Transfer the flash into the neighbouring sprite's local UV space.
    if(power<.30f || ballistic_test)return;
    for(int i=0;i<gun_count;i++){
        const GunDraw *n=guns+i;
        if(n==g || n->size<1 || n->slot<1 || n->slot>127)continue;
        Barrel anchor=tips[n->pose];
        float x=anchor.x+(g->tip.x-n->tip.x)/n->size;
        float y=anchor.y+(g->tip.y-n->tip.y)/n->size;
        float d=hypotf(x-.5f,y-.44f);
        if(d>=.87f)continue;
        int value=lrintf(level*.72f*(1-d/.87f));
        GLint *other=spill+n->slot-1;
        if(value>((*other>>16)&255))
            *other=SDL_clamp((int)(255*x),0,255)|(SDL_clamp((int)(255*y),0,255)<<8)|
                (value<<16)|(hue<<24);
    }
}
#include "action.inc"
#include "burst_profiles.inc"
#include "pressure.inc"
static void fx_init(void){
    traffic_camera=0;
    env_on=getenv("SWFX_CITY")!=NULL;
    env_test=env_on && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_CITY_TEST");
    env_tick=0;
    pressure_test=0;
    brace_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_BRACE_TEST")?atoi(getenv("SWFX_BRACE_TEST")):0;
    trace_next=action_test=breach_test=scar_test=shot_test=0;memset(trails,0,sizeof trails);
    fx_active=0;fx_count=0;fx_cursor=0;fx_types=fx_real=0;fx_time=0;
    memset(mechanisms,0,sizeof mechanisms);
    memset(pulses,0,sizeof pulses);memset(health_history,0,sizeof health_history);
    memset(ground_fronts,0,sizeof ground_fronts);memset(heaps,0,sizeof heaps);heap_cursor=0;shell_clear();wing_clear();
    reset_panels();panel_test=surface_test=0;
    if(!getenv("SWFX_GL_FX") || !coachwork)return;
    plume_program=program(plume_vertex,plume_fragment,0);
    if(plume_program){
        init_optics();
        glUseProgram(plume_program);sampler(plume_program,"overlay",3);sampler(plume_program,"geometry",4);sampler(plume_program,"visibility",5);sampler(plume_program,"occupants",14);glUseProgram(prog);
        wall_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_WALL_TEST")?
            SDL_clamp(atoi(getenv("SWFX_WALL_TEST")),0,255):0;
        panel_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_PANEL_TEST");
        if(panel_test && getenv("SWFX_SURFACE_TEST"))
            surface_test=SDL_clamp(atoi(getenv("SWFX_SURFACE_TEST")),0,5);
        room_test=panel_test && getenv("SWFX_ROOM_TEST");
        flash_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_FLASH_TEST")?SDL_clamp(atoi(getenv("SWFX_FLASH_TEST")),1,4):0;
        pressure_test=flash_test && getenv("SWFX_PRESSURE_TEST")?SDL_clamp(atoi(getenv("SWFX_PRESSURE_TEST")),1,4):0;
        if(pressure_test)surface_test=pressure_test;
        demolition_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_DEMOLITION");
        wing_test=demolition_test && getenv("SWFX_WING_TEST");
        burn_clip=(pressure_test && (flash_test==2 || flash_test==3 || (getenv("SWFX_PRESSURE_POWER") && atoi(getenv("SWFX_PRESSURE_POWER"))>=130))) || demolition_test || (room_test && getenv("SWFX_BURN_CLIP"));
        shot_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_SHOT_TEST");
        // Hidden tests schedule shots and collapses by presentation number.
        // Avoid extra screen refreshes in LbSleepUntil. A divisor of one
        // still draws every turn, independent of resolution and GPU speed.
        if(shot_test || demolition_test){extern short frameskip;frameskip=1;}
        chain_test=panel_test && getenv("SWFX_CHAIN_TEST");
        action_test=panel_test && getenv("SWFX_ACTION_TEST");
        scar_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_SCAR_TEST");
        frontage_test=scar_test && getenv("SWFX_FRONTAGE")?atoi(getenv("SWFX_FRONTAGE")):0;
        if(frontage_test){extern short frameskip;frameskip=1;burn_clip=1;}
        if(scar_test && getenv("SWFX_BREACH_TEST"))breach_test=atoi(getenv("SWFX_BREACH_TEST"));
        breach_fire_test=breach_test && getenv("SWFX_BREACH_FIRE");
        if(breach_fire_test){extern short frameskip;frameskip=1;burn_clip=1;}
        if(scar_test)surface_test=SDL_clamp(atoi(getenv("SWFX_SCAR_TEST")),1,3);
        if(shot_test)action_test=1;
        fx_active=1;fx_demo=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_FX_TEST");
    }
}
static void typed_pulse(int kind,int id,int x,int y,int z,int life,int interval,int profile){
    int physical=kind==RUBBLE_FX && id>0 && city_allowed();
    if(!fx_active || (!physical && (abs(x-engn_xc)>9500 || abs(z-engn_zc)>9500)))return;
    for(int i=0;i<64;i++){
        Pulse *e=&pulses[i];
        if(!physical && e->life && e->id==id && e->kind==kind && render_anim_turn-e->birth<(Uint32)interval*256)return;
    }
    pulses[fx_cursor++%64]=(Pulse){kind,id,x,y,z,render_anim_turn,
        mix_citizen((Uint32)id*157+(physical?env_tick*256:render_anim_turn)),life*256,0,profile,0,1.f,0};
    if(pressure_test && id==-6500 && getenv("SWFX_PRESSURE_POWER"))
        pulses[(fx_cursor-1)%64].power=SDL_clamp(atoi(getenv("SWFX_PRESSURE_POWER")),55,166)*.01f;
    if(kind==RUBBLE_FX || kind==FIRE_FX ||
        (kind==STRIKE_FX && id<0))leave_mark(x,y,z,kind);
    if(kind==RUBBLE_FX){
        int slot=heap_cursor++%32;
        heaps[slot]=pulses[(fx_cursor-1)%64];
        start_ruin(slot,heaps[slot]);
        shell_bind(slot,id);
    }
    fx_real|=1u<<kind;
}
static void emit_pulse(int kind,int id,int x,int y,int z,int life,int interval){
    typed_pulse(kind,id,x,y,z,life,interval,CONVENTIONAL);
}
static void observe_health(struct Thing *t,int uid,int x,int y,int z){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT)return;
    HealthSample *s=&health_history[id];
    if(s->type==t->Type && s->uid==uid && render_anim_turn-s->when<2048 && t->Health<s->hp){
        emit_pulse(STRIKE_FX,id,x,y,z,10,1);
        if(motion_on && t->Type==TT_PERSON && t->SubType==SubTT_PERS_AGENT)
            flinch[id]=(Flinch){uid,s->hp-t->Health,render_anim_turn};
    }
    *s=(HealthSample){t->Type,uid,t->Health,render_anim_turn};
}
static void effect_vehicle(struct Thing *t,int damage){
    if(!fx_active)return;
    int x=t->X>>8,y=(t->Y>>5)+120,z=t->Z>>8;
    observe_health(t,t->U.UVehicle.UniqueID,x,y,z);
    if(damage>=104)emit_pulse(EXHAUST_FX,t->ThingOffset,x,y,z,24,3);
    if(damage>=185)emit_pulse(FIRE_FX,t->ThingOffset,x,y,z,9,2);
}
extern short __real_draw_thing_object(struct Thing *);
short __wrap_draw_thing_object(struct Thing *t){
    wing_parent=fx_active && t->Type==TT_BUILDING?t->ThingOffset:0;
    short result=__real_draw_thing_object(t);
    wing_parent=0;
    if(!fx_active || result==-9999)return result;
    int id=t->ThingOffset,x=t->X>>8,y=t->Y>>5,z=t->Z>>8;
    switch(t->Type){
    case TT_PERSON:{
        Wear *w=agent_wear(t);
        if(w){
            if(w->hp>t->Health && w->hp>0){
                int mode=t->U.UPerson.AnimMode;
                agent_hit(t,w->hp,mode==ANIM_PERS_Unkn10?DMG_RAP:mode==ANIM_PERS_Unkn12?DMG_BEAM:DMG_NULL);
            }
            w->hp=t->Health;
        }
        observe_health(t,t->U.UPerson.UniqueID,x,y+100,z);
        // Brief flashes for firing animations which have no rendered beam.
        static struct {int uid,phase;Uint32 stamp;} phase[THINGS_LIMIT];
        if(id<=0 || id>=THINGS_LIMIT)break;
        int now=t->U.UPerson.WeaponTurn;
        if((t->Flag&TngF_TriggerUse) && phase[id].uid==t->U.UPerson.UniqueID &&
            phase[id].stamp && render_anim_turn-phase[id].stamp<1024 && now>phase[id].phase){
            float a=t->U.UPerson.Angle*.78539816f;
            unsigned prior=fx_cursor;
            emit_pulse(FLASH_FX,id,x+lrintf(62*sinf(a)),y+120,z-lrintf(62*cosf(a)),3,1);
            if(prior!=fx_cursor){
                shot_origin[prior%64].look=shot_look(0,t->U.UPerson.CurrentWeapon);
                shot_origin[prior%64].uid=t->U.UPerson.UniqueID;
                fire_kick(t);
            }
        }
        phase[id].uid=t->U.UPerson.UniqueID;phase[id].phase=now;phase[id].stamp=render_anim_turn;
        break;
    }
    case SmTT_SPARK:emit_pulse(STRIKE_FX,id,x,y,z,8,6);break;
    case SmTT_BANG:
        typed_pulse(BURST_FX,id,x,y,z,21,18,owner_burst(((struct SimpleThing *)t)->Owner2));
        link_flames((struct SimpleThing *)t);
        break;
    case SmTT_SCALE_EFFECT:
        // Subtype 46 is the napalm flame in process_scale_effect().
        if(t->SubType==46)typed_pulse(DISCHARGE_FX,id,x,y,z,21,30,INCENDIARY);
        break;
    case TT_LASER_ELEC:
        typed_pulse(DISCHARGE_FX,id,t->VX,t->VY*8,t->VZ,16,24,ELECTRIC);
        break;
    case SmTT_FIRE:emit_pulse(FIRE_FX,id,x,y,z,9,3);break;
    case TT_LASER11:case TT_LASER29:case TT_LASER38:
        if(t->Type==TT_LASER29)typed_pulse(DISCHARGE_FX,id,t->VX,t->VY*8,t->VZ,16,24,PLASMA);
        if(t->Owner>0 && t->Owner<THINGS_LIMIT){
            struct Thing *owner=&things[t->Owner];
            Trace *beam=record_trace(id,shot_look(t->Type,owner->Type==TT_PERSON?owner->U.UPerson.CurrentWeapon:0),
                (PanelPoint){owner->X>>8,(owner->Y>>5)+135,owner->Z>>8},
                (PanelPoint){t->VX,t->VY*8.f,t->VZ});
            if(owner->Type==TT_PERSON){
                beam->load=(weapon_details(owner)>>2)&3;beam->owner=t->Owner;beam->uid=owner->U.UPerson.UniqueID;
                if(beam->start==render_anim_turn)fire_kick(owner);
            }
        }
        break;
    }
    return result;
}
extern void __real_collapse_building(short,short,short,struct Thing *);
void __wrap_collapse_building(short x,short y,short z,struct Thing *t){
    int intact=fx_active && t->Type==TT_BUILDING && !(t->Flag&TngF_Destroyed);
    int id=t->ThingOffset;
    if(intact && id>0 && id<THINGS_LIMIT)
        origin[id]=(__typeof__(*origin)){x,z,1};
    __real_collapse_building(x,y,z,t);
    if(intact && !city_allowed() && ((t->Flag&TngF_Destroyed) || t->Type==TT_UNKN55))
        emit_pulse(RUBBLE_FX,id,t->X>>8,t->Y>>8,t->Z>>8,48,30);
}
static void mote(float x,float y,float a,float b,int kind,float rot,float seed,int rgb,float opacity){
    if(fx_count>=896 || opacity<=.002f || x+a+b<0 || y+a+b<0 || x-a-b>hi_w || y-a-b>hi_h)return;
    motes[fx_count++]=(Billboard){{x,y,a,b},{(rgb>>16)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,opacity},{kind,rot,seed,fx_depth}};
}
static void fx_at(int kind,float x,float y,float scale,float t,unsigned seed){
    int dust=kind==RUBBLE_FX,blast=kind==BURST_FX,smoke=kind==EXHAUST_FX,fire=kind==FIRE_FX;
    int start=fx_count,glass=kind==GLASS_FX;
    // Excess native bursts retain their original sprites. Never stamp
    // a row of identical fallback flares along the collapsing wall.
    if(blast && (full_bursts>=6 || fx_count>735))return;
    float fade=1-t;
    if(dust || blast || smoke || fire){
        int count=dust?24:blast?10:smoke?4:3;
        for(int i=0;i<count;i++){
            unsigned s=mix_citizen(seed+i);
            float a=(s&255)*.02454f,v=((s>>8)&255)/255.f;
            float radius=scale*(dust?1.3f:blast?.59f:.19f)*(.23f+.82f*v)*sqrtf(t);
            float size=scale*(dust?.69f:blast?.39f:smoke?.22f:.18f)*(.32f+t)*(.6f+v*.75f);
            float yy=y+radius*.42f*sinf(a)-scale*t*(dust?.42f:smoke?.82f:.36f);
            mote(x+radius*cosf(a)+scale*t*t*(dust?wind_x:.26f),yy+(dust?scale*t*t*wind_y:0),size,size*1.14f,0,a+t,(s>>16)%127+t,
                dust?0x998474:fire?0xfd6523:0x36343b,(dust?.68f:fire?.95f:.57f)*fade);
        }
    }
    if(dust || blast)blast_cloud(x,y,scale,t,seed,dust);
    if(dust && t<.96f){
        // Stagger the rising plumes along the base of the collapsed structure.
        for(int i=0;i<9;i++){
            unsigned h=mix_citizen(seed+37*i);
            float u=(t-.03f*(i%4))/.9f;
            if(u<=0 || u>=1)continue;
            float offset=(i-4)*.26f*scale;
            float lift=scale*u*(.68f+.73f*((h>>8)&255)/255.f);
            float width=scale*(.18f+.36f*u);
            mote(x+offset*(.37f+u)+wind_x*lift*u,y-lift+wind_y*lift*u,width,width*1.41f,0,
                .25f*sinf(i+u),h%43+u,0x89796b,.62f*(1-u));
        }
    }
    if(blast){full_bursts++;fireball(x,y,scale,t,seed);}
    if(blast || kind==STRIKE_FX)eject_glow(x,y,scale*(blast?1.f:.55f),t,seed,blast);
    if(!smoke && !fire && kind!=FLASH_FX){
        int count=dust?42:blast?30:glass?26:14;
        for(int i=0;i<count;i++){
            unsigned s=mix_citizen(seed+i*11);
            float a=(s&255)*.02454f,v=((s>>8)&255)/255.f;
            float speed=scale*(.47f+v)*(dust?1.3f:blast?1.05f:.68f);
            float dx=speed*cosf(a),dy=speed*(sinf(a)-.58f),g=scale*(dust?2.45f:1.04f);
            float yy=y+t*(dy+t*g),xx=x+t*dx;
            // Reflect the vertical trajectory at the local ground plane.
            float floor_y=y+scale*.23f;
            if(yy>floor_y){
                if(!dust && !glass)continue;
                float hit=(-dy+sqrtf(dy*dy+.92f*scale*g))/(2*g);
                float elapsed=t-hit,up=.26f*(dy+2*g*hit);
                yy=floor_y-SDL_max(0.f,elapsed*(up-g*elapsed));
                xx=x+dx*(hit+.21f*elapsed);
            }
            if(glass){
                mote(xx,yy,scale*.021f,scale*.008f,3,a+t*13,0,i%3?0x8dbace:0xe1ffff,fade);
                continue;
            }
            if(dust || (blast && i%4==0)){
                float sz=scale*(.012f+.041f*v)*(.4f+fade);
                mote(xx,yy,sz,sz*.69f,3,a+t*10,0,i%3?0x554843:0xa79a83,fade);
            }else mote(xx,yy,scale*.077f*fade,SDL_max(1.f,scale*.009f),2,atan2f(dy+2*g*t,dx),0,0xff963a,fade);
        }
    }
    if(!smoke && !dust && !glass){
        float r=scale*(kind==FLASH_FX?.58f:blast?.91f:fire?.34f:.35f);
        mote(x,y-r*.13f,r,r*.79f,1,0,0,kind==FLASH_FX?0xffdc99:0xff7719,fade*fade);
    }
    if(fx_count>start)fx_types|=1u<<kind;
}
#include "surface_fx.inc"
#include "street_fx.inc"
#include "fire_watch.inc"
#include "window_fire.inc"
#include "slabs.inc"
#include "skid.inc"
#include "casings.inc"
#include "remnants.inc"
#include "impact.inc"
static void muzzle_flash(GunDraw *g,int look,Uint32 dt,float fade,unsigned seed){
    flash_cloth(g,fade*fade);
    if(g->lit)return;
    shot_flash((weapon_details(things+g->id)>>2)&3,look,g->tip.x,g->tip.y,g->tip.angle,g->size*.24f,dt/1536.f,fade,seed);
    g->lit=1;
}
// Hidden vehicle preview only. Retain the actual flame anchor across redraws.
static struct {int x,y,height;} fire_probe;
static void prepare_fx(void){
    guide_count=guide_dots=0;
    watch_view.count=0;
    fire_probe.height=0;
    memset(&fracture_stats,0,sizeof fracture_stats);
    memset(&spent,0,sizeof spent);
    memset(&residue_stats,0,sizeof residue_stats);
    vga_count=vga_sparks=0;
    fx_count=volume_count=full_bursts=0;
    memset(&aftermath,0,sizeof aftermath);
    memset(&dynamics,0,sizeof dynamics);
    memset(optical_count,0,sizeof optical_count);
    shadow_pending=shadow_added=0;
    if(!fx_active || !hi_ready)return;
    static Uint8 buildings[THINGS_LIMIT];
    int reset=optic_map!=current_map || optic_mission!=ingame.CurrentMission || render_anim_turn<fx_time;
    if(reset)reset_deposits();
    update_dust_wind();
    advance_weather(&weather_flow,visual_weather(),render_anim_turn-fx_time,wind_x,wind_y,reset);
    precipitation();
    if(optic_test)optics_fixture();
    if(reset){
        reset_scraps();
        memset(rounds,0,sizeof rounds);round_cursor=0;
        memset(clips,0,sizeof clips);clip_cursor=0;
        memset(worn,0,sizeof worn);
        reset_motion();
        memset(recoil,0,sizeof recoil);
        memset(trails,0,sizeof trails);
        memset(buildings,0,sizeof buildings);
        memset(mechanisms,0,sizeof mechanisms);
        memset(pulses,0,sizeof pulses);memset(health_history,0,sizeof health_history);
        memset(ground_fronts,0,sizeof ground_fronts);memset(heaps,0,sizeof heaps);heap_cursor=0;shell_clear();wing_clear();
    }
    // Also cover internal calls in building.c that bypass the linker wrapper.
    if(things && fx_time!=render_anim_turn && !city_allowed()){
        for(int i=1;i<THINGS_LIMIT;i++){
            struct Thing *t=&things[i];
            if(buildings[i] && t->Type==TT_UNKN55 && (t->Flag&TngF_Destroyed))
                emit_pulse(RUBBLE_FX,i,t->X>>8,t->Y>>8,t->Z>>8,48,30);
            buildings[i]=t->Type==TT_BUILDING && !(t->Flag&TngF_Destroyed);
        }
    }
    if(wall_test && frames>=78 && !heap_cursor)
        emit_pulse(RUBBLE_FX,-3000,engn_xc,8*engn_yc,engn_zc,48,30);
    fx_time=render_anim_turn;
    float scale=overall_scale*.21f;
    surface_lamp_count=0;
    // Give replaced sprites priority even in a crowded collapse.
    for(int i=0;i<64;i++)if(reserved_blast[i]){
        Pulse e=pulses[i];
        if(e.kind!=BURST_FX || !e.life)continue;
        struct ShEnginePoint p=project_piece((PanelPoint){e.x,e.y,e.z});
        fx_depth=SDL_clamp(128+p.Depth/48,2,254);
        draw_burst(e,p.X,p.Y,scale,(render_anim_turn-e.birth)/(float)e.life);
    }
    fx_depth=0;
    prepare_traces();
    draw_tactical();
    draw_tracks();
    draw_drill();
    if(combat_test && frames>=42 && frames<234){
        int tick=(frames-42)%24;
        for(int k=0;k<gun_count;k++){
            GunDraw *g=guns+k;
            if(ballistic_test)tick=ballistic_tick(g->slot)+6;
            if(aim_test)tick=aim_tick()==0?6:0;
            int hot=tick>=6 && tick<10 && (!handling_test || (frames>=96 && frames<100));
            if(hot){
                fx_depth=0;
                float fade=tick==6?1.f:.64f;
                flash_cloth(g,fade*fade);
                if(g->weapon==WEP_BEAM){
                    float distance=1.28f*g->size;
                    draw_trail(0,RIBBON,0,0,g->tip.x,g->tip.y,g->tip.x+distance*cosf(g->tip.angle),
                        g->tip.y+distance*sinf(g->tip.angle),0,0,(tick-6)*.1f,fade,g->id);
                }else muzzle_flash(g,shot_look(0,g->weapon),(tick-6)*128,fade,g->id);
            }
            if(!(frames&1))fprintf(stderr,"GL combat frame=%d slot=%d pose=%d size=%d x=%.2f y=%.2f flash=%d\n",
                frames,g->slot,g->pose,g->size,g->tip.x,g->tip.y,hot);
        }
    }
    plume_stats=(typeof(plume_stats)){0};
    impact_volumes();
    draw_fronts();
    prepare_impacts();
    for(int i=0;i<interiors.count && surface_lamp_count<8;i++)
        surface_lamps[surface_lamp_count++]=interiors.lights[i];
    Dynamics prior=dynamics;
    draw_window_fire();
    secondary=(Dynamics){dynamics.chips-prior.chips,dynamics.bounced-prior.bounced,
                         dynamics.smoke-prior.smoke,0};
    if(!city_stats.groups)prepare_street();
    find_flashes();
    draw_scar_chips();
    prepare_panels();
    spill_particles();
    prepare_slabs();
    flight_particles();
    room_particles();
    shell_spray();
    if(city_stats.groups)prepare_street();
    draw_skids();
    int lights=0;
    for(int i=0;i<64;i++){
        Pulse *e=&pulses[i];
        if(!e->life)continue;
        Uint32 dt=render_anim_turn-e->birth;
        if(dt>=(Uint32)e->life){e->life=0;continue;}
        int dx=e->x-engn_xc,dz=e->z-engn_zc;
        if(abs(dx)>9500 || abs(dz)>9500)continue;
        struct ShEnginePoint p;
        transform_shpoint(&p,dx,e->y-8*engn_yc,dz);
        fx_depth=SDL_clamp(128+p.Depth/48,2,255);
        if(e->kind==FIRE_FX && dt<512 && lights<6 && flash_count<SDL_arraysize(flashes)){
            radiant(p.X,p.Y,scale,fx_depth,0xff7022,.9f,e->id%91,1);
            queue_flash(e->x,e->y,e->z,96+(int)(23*sinf(render_anim_turn*.003f+e->id)));
            if(preview_damage>=185 && getenv("SWFX_SPRITE_VIEW") && e->id==atoi(getenv("SWFX_SPRITE_VIEW"))){
                fire_probe.x=p.X;fire_probe.y=p.Y;fire_probe.height=e->y-8*engn_yc;
            }
            lights++;
        }
        if(e->kind==FLASH_FX){
            float f=1.f-(float)dt/e->life;
            GunDraw *g=gun_for(e->id,shot_origin[i].uid);
            if(g){
                muzzle_flash(g,shot_origin[i].look,dt,f,e->seed);
                if(surface_lamp_count<8)surface_lamps[surface_lamp_count++]=(SurfaceLamp){e->x,e->y,e->z,135*f,-1};
                continue;
            }
            radiant(p.X,p.Y,scale*.81f,fx_depth,0xffac55,f,e->seed%71,0);
            mote(p.X,p.Y,scale*.33f,scale*.24f,11,e->seed%7,e->seed%73,0xff942e,f);
            if(surface_lamp_count<8)surface_lamps[surface_lamp_count++]=(SurfaceLamp){e->x,e->y,e->z,135*f,-1};
        }
        if(e->kind==BURST_FX || e->kind==DISCHARGE_FX){
            if(!e->marked){
                if(e->kind==BURST_FX && (e->id!=-6500 || pressure_test))launch_front(*e,e->power);
                leave_mark(e->x,e->y,e->z,e->profile?PROFILE_MARK+e->profile:BURST_FX);
                e->marked=1;
            }
            if(!reserved_blast[i] || e->kind==DISCHARGE_FX)
                draw_burst(*e,p.X,p.Y,scale*(e->kind==DISCHARGE_FX?.61f:1.f),(float)dt/e->life);
            if(e->profile!=CONVENTIONAL)continue;
        }
        if((e->kind==BURST_FX || e->kind==STRIKE_FX) && surface_lamp_count<8 && dt<(unsigned)e->life/2)
            surface_lamps[surface_lamp_count++]=(SurfaceLamp){e->x,e->y,e->z,
                (e->kind==BURST_FX?220:70)*(1.f-2.f*dt/e->life),-1};
        // Native spark sprites have a position but no incoming vector.
        // Cache the face query, including misses, for the pulse lifetime.
        if(e->kind==STRIKE_FX && e->id<0){
            if(!e->contact)e->contact=1+shot_material((PanelPoint){e->x,e->y,e->z});
            if(e->contact>1){
                float u=(float)dt/e->life;
                shot_contact(e->contact-1,p.X,p.Y,scale,u,1-u*u,e->seed,NAN);
                continue;
            }
        }
        if(e->kind!=BURST_FX)fx_at(e->kind,p.X,p.Y,scale,(float)dt/e->life,e->seed);
    }
    // Settled debris stays in map space, independently of camera rotation.
    int start=fx_count;
    for(int i=0;i<32;i++){
        Pulse *e=heaps+i;
        if(!e->life || render_anim_turn-e->birth<12*256)continue;
        if(abs(e->x-engn_xc)>9500 || abs(e->z-engn_zc)>9500)continue;
        for(int j=0;j<20;j++){
            unsigned s=mix_citizen(e->seed+j);
            PanelPoint chip={e->x+(int)(s&511)-256,0,e->z+(int)((s>>9)&511)-256};
            float a=scale*(.016f+(s>>27)*.0014f);
            loose_chip(HEAP_CHIPS+i*20+j,e->birth,(render_anim_turn-e->birth)/256.f-12,
                       chip,s,a,j%3?0x473e38:0x887968);
        }
    }
    project_deposits();
    settled_count=fx_count-start;
    draw_rounds();
    if(aim_test && !(frames&1))fprintf(stderr,
        "GL postfire frame=%d drop=%d air=%d bounce=%d rest=%d heat=%d echo=%d\n",
        frames,residue_stats.drop,residue_stats.air,residue_stats.bounce,
        residue_stats.rest,residue_stats.heat,residue_stats.echo);
    fx_depth=0;
    memset(&litter,0,sizeof litter);
    int arc_count=0,fall_count=0,metal_count=0;
    if(wear_test)for(int k=0;k<shape_count;k++)fall_count+=((unsigned)identities[k]>>27)>=8;
    for(int k=0;k<shape_count;k++)if(arcs[k].age>=0 && arcs[k].score){
        arc_count++;
        metal_count+=arcs[k].metal;
        if(!wear_test){
            if(arcs[k].age<12)draw_impact(arcs+k);
            else residual_arc(arcs+k);
            continue;
        }
        int p=arcs[k].pixel,x=p%hi_w,y=p/hi_w;
        float age=arcs[k].age/12.f,f=1-age,r=hi_h*.042f;
        int rgb=((damage[k]>>2)&3)==3?0x67edff:0xffaa44;
        radiant(x,y,r,0,rgb,.72f*f,k,0);
        mote(x,y,r*.18f,r*.18f,27,0,1,0xeaffff,f);
        for(int j=0;j<7;j++){
            float a=j*2.4f+k,dx=cosf(a),dy=sinf(a)-.45f,d=r*(.08f+age)*(1+j*.12f);
            mote(x+dx*d,y+dy*d+r*age*age,r*.24f*f,1.3f,2,atan2f(dy+age*2,dx),0,rgb,f);
        }
    }
    draw_scraps();
    if(reaction_test && !(frames%2))fprintf(stderr,"GL reaction frame=%d waves=%u wheels=%u heat=%u flying=%d flames=%d\n",
        frames,response.waves,response.wheels,response.ignitions,response.aloft,response.flames);
    if(remnant_test && frames>=90 && !(frames%2))
        fprintf(stderr,"GL scraps frame=%d births=%d air=%d bounce=%d rest=%d burn=%d smoke=%d sparks=%d anchor=%08x camera=%d\n",
            frames,litter.launches,litter.air,litter.bounces,litter.rest,litter.burn,litter.smoke,litter.sparks,litter.anchor,(int)engn_xc);
    if(limb_test && frames>=90 && !(frames%2))
        fprintf(stderr,"GL impact frame=%d zone=%d agents=%d contacts=%d metal=%d bank=%u\n",
            frames,trial_zone(),wear_draws,arc_count,metal_count,(unsigned)identities[1]>>27);
    if(wear_test && !(frames%4))fprintf(stderr,"GL wear frame=%d agents=%d stage=%d falls=%d arcs=%d\n",frames,wear_draws,damage[0]&3,fall_count,arc_count);
    if(combat_test && !(frames&1))fprintf(stderr,
        "GL brass frame=%d shots=%d air=%d bounce=%d rest=%d wisps=%d late=%d hit=%d\n",
        frames,spent.shots,spent.air,spent.bounce,spent.rest,spent.smoke,spent.late,spent.hit);
    if(ballistic_test && !(frames&1) && frames>=80){
        int lit=0,mask=0;
        for(int i=0;i<gun_count;i++){
            GunDraw *g=guns+i;
            if(spill[g->slot-1])lit++;
            if(brass_weapon(g->weapon) && ballistic_tick(g->slot)==0)mask|=1<<(g->slot-1);
        }
        fprintf(stderr,"GL ballistics frame=%d lights=%d cases=%d smoke=%d late=%d rest=%d\n",
            frames,lit,mask,spent.smoke,spent.late,spent.rest);
    }
    fire_lights=lights;
    fx_depth=0;
    if(wall_test){
        fx_at(GLASS_FX,hi_w*.18f,hi_h*.22f,scale,.32f,23);
    }
    if(fx_demo){
        float phase=(render_anim_turn%8192)/8192.f;
        fx_at(RUBBLE_FX,hi_w*.69f,hi_h*.48f,scale,.17f+phase*.6f,71);
        fx_at(BURST_FX,hi_w*.38f,hi_h*.53f,scale,.08f+phase*.45f,37);
        fx_at(STRIKE_FX,hi_w*.55f,hi_h*.55f,scale,.12f+phase*.48f,84);
        fx_at(FLASH_FX,hi_w*.28f,hi_h*.6f,scale,.15f+phase*.55f,64);
    }
    if(smoke_trails.count)lingering_smoke();
    prepare_fire_watch();
    finish_shadows();
    // Let the guide use only spare instances, after all physical effects.
    int start_guide=fx_count;
    draw_route_guide();
    guide_count=fx_count-start_guide;
}
static void draw_fx(int w,int h,int check){
    if(!fx_active || w!=hi_w || h!=hi_h)return;
    if(check && fire_probe.height){
        int aligned=0;
        for(int i=0;i<light_count;i++)
            if(lamp_ids[i]==-1 && sources[i][0]==fire_probe.x && sources[i][1]==fire_probe.y)aligned=1;
        fprintf(stderr,"GL vehicle fire frame=%d anchor=%d,%d height=%d aligned=%d\n",
                frames,fire_probe.x,fire_probe.y,fire_probe.height,aligned);
    }
    if(chain_test && frames>=70 && frames<120 && chain_growth>0 && chain_stage<2)
        fprintf(stderr,"GL failure frame=%d stage=%d growth=%.3f pieces=%u\n",
            frames,chain_stage,chain_growth,piece_cursor);
    if(pressure_test)fprintf(stderr,
        "GL pressure frame=%d active=%d arcs=%d hot=%d blocked=%d glass=%d signs=%d bend=%.4f peak=%.4f panels=%u panes=%u\n",
        frames,front_active,pressure_stats.arcs,pressure_stats.hot,pressure_stats.blocked,pressure_stats.glass,
        pressure_stats.signs,pressure_stats.bend,pressure_stats.peak,piece_cursor,pressure_panes);
    if(flash_test && frames%4==0)
        fprintf(stderr,"GL profile frame=%d style=%d active=%d motes=%d marks=%d\n",
            frames,flash_test-1,full_bursts,fx_count,optical_count[RESIDUE]);
    if((flash_test || demolition_test || optic_test) && frames%4==0)
        fprintf(stderr,"GL fireball frame=%d replaced=%d sources=%d volumes=%d wave=%d chips=%d bounces=%d\n",
            frames,swapped_flames,reserved_count,volume_count,optical_count[WAVE],dynamics.chips,dynamics.bounced);
    if((demolition_test || pressure_test) && frames%4==0)
        fprintf(stderr,"GL shock frame=%d vapor=%d low=%d high=%d hot=%d glass=%d scheduled=%d stopped=%d hits=%d damage=%d signature=%08x\n",
            frames,plume_stats.vapor,plume_stats.low,plume_stats.high,plume_stats.embers,plume_stats.glass,
            shock.scheduled,shock.stopped,shock.hits,shock.damage,shock.signature);
    if(demolition_test && frames%10==0)shell_report();
    if(demolition_test && frames%10==0)topple_report();
    if(wing_test && frames%10==0)wing_report();
    if(demolition_test && env_on && frames%10==0)
        fprintf(stderr,"GL collision frame=%d tick=%u groups=%d landed=%d blocks=%d agents=%d cars=%d links=%d solids=%d split=%d fled=%d exploded=%d collapses=%d\n",
            frames,env_tick,city_stats.groups,city_stats.landed,city_stats.blocks,
            city_stats.agents,city_stats.cars,city_stats.links,slab_stats.faces,ruin_stats.split,hazard.fled,hazard.exploded,hazard.failed);
    if(demolition_test && frames%10==0)
        fprintf(stderr,"GL ruin frame=%d heaps=%d levels=%d started=%d landed=%d flying=%d clouds=%d blocked=%d anchor=%08x\n",
            frames,heap_cursor,ruin_stats.levels,ruin_stats.started,ruin_stats.landed,ruin_stats.flying,ruin_stats.clouds,ruin_stats.blocked,ruin_stats.anchor);
    if((breach_fire_test || demolition_test) && frames%10==0)
        fprintf(stderr,"GL frameDamage frame=%d exposed=%d snapped=%d flakes=%d haze=%d dropped=%d\n",
            frames,fracture_stats.exposed,fracture_stats.torn,fracture_stats.flakes,fracture_stats.haze,fracture_stats.dropped);
    if(scar_test && frames%10==0)report_scars();
    if((frontage_test || demolition_test) && frames%10==0)frontage_report();
    if((frontage_test>=5 || demolition_test) && frames%10==0)
        fprintf(stderr,"GL fallout frame=%d tick=%u planned=%d contacts=%d glass=%d heavy=%d blocks=%d injury=%d shield=%d fled=%d lit=%d heat=%d cars=%d active=%d piles=%d weather=%d hash=%08x\n",
            frames,env_tick,fallout.planned,fallout.hits,fallout.glass,fallout.heavy,fallout.blocked,fallout.injury,
            fallout.shield,hazard.fled,fallout.lit,fallout.heated,hazard.exploded,visible_fires,visible_piles,env_weather,fallout.hash);
    if(breach_test && frames%10==0)report_partial();
    if(shot_test && frames>=60 && frames<240 && frames%2==0)
        fprintf(stderr,"GL shot frame=%d style=%d material=%d fragments=%d bounces=%d\n",
            frames,shot_stats.style,shot_stats.material,shot_stats.fragments,shot_stats.bounces);
    if((room_test || action_test) && frames%10==0)
        fprintf(stderr,"GL vents frame=%d jets=%d smoke=%d sparks=%d bursts=%d chips=%d bounced=%d smokeFromBurst=%d\n",
            frames,vent_stats.jets,vent_stats.smoke,vent_stats.sparks,vent_stats.bursts,secondary.chips,secondary.bounced,secondary.smoke);
    if(room_test && frames%10==0)
        fprintf(stderr,"GL aftermath frame=%d airborne=%d landed=%d fires=%d spread=%d anchor=%08x\n",
            frames,aftermath.airborne,aftermath.landed,aftermath.fires,aftermath.spread,aftermath.anchor);
    if(room_test && frames%10==0)
        fprintf(stderr,"GL girders frame=%d spans=%d breaks=%d falling=%d volumes=%d\n",
            frames,collapse_stats.spans,collapse_stats.failed,collapse_stats.falling,collapse_stats.volumes);
    if(room_test && frames%10==0)
        fprintf(stderr,"GL slabs frame=%d moving=%d rest=%d faces=%d dust=%d cast=%d anchor=%08x yaw=%d axis=%d\n",
            frames,slab_stats.moving,slab_stats.rest,slab_stats.faces,optical_count[DUST],
            slab_stats.shadows,slab_stats.fingerprint,slab_yaw,slab_stats.projected);
    if(check && frames%60==0){
        fprintf(stderr,"GL facades frame=%d faces=%d damaged=%d glass=%d near=%d far=%d\n",frames,wall_count,wall_hits,wall_glass,wall_near,wall_far);
        if(wall_test || fire_lights)
            fprintf(stderr,"GL debris frame=%d settled=%d lights=%d\n",frames,settled_count,fire_lights);
        if(room_test)fprintf(stderr,"GL rooms frame=%d bays=%d lit=%d fires=%d shards=%d lights=%d\n",
            frames,interiors.open,interiors.lit,interiors.flames,interiors.shards,interiors.count);
        if(chain_test)fprintf(stderr,"GL chain frame=%d stage=%d growth=%.3f wind=%.2f,%.2f contacts=%d\n",
            frames,chain_stage,chain_growth,wind_x,wind_y,panel_contacts);
        if(panel_test)fprintf(stderr,"GL panels frame=%d pieces=%u falling=%d settled=%d drawn=%d\n",
            frames,piece_cursor,panel_stats.falling,panel_stats.settled,panel_stats.drawn);
        if(env_test)fprintf(stderr,"GL street frame=%d fires=%d piles=%d blasts=%d wind=%d\n",
            frames,visible_fires,visible_piles,visible_blasts,env_gust);
        if(env_test)fprintf(stderr,"GL city frame=%d tick=%u live=%d spread=%u bursts=%u steps=%u slow=%u weather=%d\n",
            frames,env_tick,env_live,env_spread,env_bursts,env_steps,env_slow,env_weather);
        if(action_test)fprintf(stderr,"GL dynamics frame=%d chips=%d bounced=%d smoke=%d waiting=%d\n",
            frames,dynamics.chips-secondary.chips,dynamics.bounced-secondary.bounced,
            dynamics.smoke-secondary.smoke,dynamics.waiting);
        if(action_test || trace_count)fprintf(stderr,"GL action frame=%d trails=%d demo=%d\n",frames,trace_count,action_test);
        if(surface_test || impact_stats.seen)
            fprintf(stderr,"GL materials frame=%d mask=%02x particles=%d fires=%d arcs=%d lamps=%d test=%d\n",
                frames,impact_stats.seen,impact_stats.particles,impact_stats.burning,impact_stats.arcs,impact_stats.lamps,surface_test);
    }
    int optics=0;
    for(int k=0;k<OPTICAL_LAYERS;k++)optics+=optical_count[k];
    int vision=ocular_mode();
    if(!vision && !vga_program && !fx_count && !watch_view.count && !scar_test && !shot_test && !panel_test && !env_test && !flash_test && !optic_test && !optics)return;
    size_t bytes=(size_t)w*h*4;
    Uint8 *before=check?malloc(bytes):NULL;
    if(before)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,before);
    if(optics)optics_draw(w,h,check);
    glUseProgram(plume_program);
    sampler(plume_program,"maskedCases",actors_active && shape_count);
    glUniform2f(glGetUniformLocation(plume_program,"screenSize"),w,h);
    // A verification-only pair of invisible full-screen probes. Both use
    // the same HUD mask. Only the far probe is hidden by the facades.
    if(check && wall_test && frames==120){
        GLuint queries[2],samples[2];
        glGenQueries(2,queries);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        for(int i=0;i<2;i++){
            Billboard probe={{w*.5f,h*.5f,w*.5f,h*.5f},{1,1,1,1},{1,0,0,i?260:0}};
            glUniform4fv(glGetUniformLocation(plume_program,"data[0]"),3,probe.xywh);
            glBeginQuery(GL_SAMPLES_PASSED,queries[i]);
            glDrawArrays(GL_TRIANGLES,0,6);
            glEndQuery(GL_SAMPLES_PASSED);
            glGetQueryObjectuiv(queries[i],GL_QUERY_RESULT,&samples[i]);
        }
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDeleteQueries(2,queries);
        fprintf(stderr,"GL occlusion front=%u behind=%u hidden=%d\n",samples[0],samples[1],(int)samples[0]-(int)samples[1]);
    }
    glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
    int physical=fx_count-guide_count;
    for(int i=0;i<physical;i+=64){
        int n=SDL_min(physical-i,64);
        glUniform4fv(glGetUniformLocation(plume_program,"data[0]"),n*3,motes[i].xywh);
        glDrawArrays(GL_TRIANGLES,0,n*6);
    }
    draw_fire_watch_marks(w,h);
    if(guide_count){
        // Destinations are the final (at most four) guide billboards.
        // Adjust only this presentation. Reusing the terrain must not
        // advance a badge farther or retain an old panel position.
        int last=SDL_min(guide_count,4);
        Billboard *goals=motes+fx_count-last,anchors[4];
        memcpy(anchors,goals,last*sizeof *goals);
        guide_clear_panels(goals,last,mask,w,h);
        Uint8 *base=check && verify && getenv("SWFX_GUIDE_TEST")?malloc(bytes):NULL;
        if(base){
            report_guide();
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,base);
        }
        // One uniform upload holds 64 billboards. On overflow draw the
        // dots underneath, then reload the same array with active routes.
        // Leave the common single-upload path and depth masks intact.
        int split=guide_count>64;
        int first=split?guide_dots:guide_count;
        int data=glGetUniformLocation(plume_program,"data[0]");
        glUniform4fv(data,first*3,motes[physical].xywh);
        int test_dots=base?guide_dots:0;
        if(split || test_dots)glDrawArrays(GL_TRIANGLES,0,guide_dots*6);
        if(test_dots){
            Uint8 *dots=malloc(bytes);
            if(dots){
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,dots);
                int changed=0,invalid=0,amber=0,rings=0,discs=0;
                for(int i=0;i<test_dots;i++){
                    float slow=motes[physical+i].effect[2];
                    rings+=slow==1;discs+=slow==2;
                }
                for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                    int k=4*((h-1-y)*w+x),b=y*mask_width+x/8;
                    if(!memcmp(base+k,dots+k,3))continue;
                    changed++;
                    amber+=dots[k]>190 && dots[k+1]>90 && dots[k+1]<200 && dots[k+2]<80;
                    if((mask[b]|~visible[b])&(1<<(x%8)))invalid++;
                }
                fprintf(stderr,"GL sketch frame=%d dots=%d pixels=%d outside=%d\n",frames,test_dots,changed,invalid);
                fprintf(stderr,"GL sketch-road frame=%d rings=%d discs=%d amber=%d\n",frames,rings,discs,amber);
                free(dots);
            }
        }
        if(split){
            int active=guide_count-guide_dots;
            glUniform4fv(data,active*3,motes[physical+guide_dots].xywh);
            glDrawArrays(GL_TRIANGLES,0,active*6);
        }else glDrawArrays(GL_TRIANGLES,test_dots*6,(guide_count-test_dots)*6);
        if(base){
            fprintf(stderr,"GL guide uploads frame=%d first=%d second=%d active=%d dots=%d\n",
                    frames,first,guide_count-first,guide_count-guide_dots,guide_dots);
            Uint8 *after=malloc(bytes);
            if(after){
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
                int changed=0,hud=0;
                for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                    int k=4*((h-1-y)*w+x);
                    if(memcmp(base+k,after+k,3)){
                        changed++;
                        if(mask[y*mask_width+x/8]&(1<<(x%8)))hud++;
                    }
                }
                fprintf(stderr,"GL guide frame=%d marks=%d pixels=%d HUD mismatches=%d\n",frames,guide_count,changed,hud);
                // Read the actual badge centres before VGA quantisation.
                // Exclude the antialiased edge from the contrast check.
                int badges=0,inverted=0,light=0,dark=0;
                for(int i=physical;i<fx_count;i++){
                    Billboard *b=motes+i;
                    if(b->effect[0]!=43 || !b->effect[2])continue;
                    badges++;
                    if(frames==60 && getenv("SWFX_GUIDE_EDGES")){
                        int x=b->xywh[0],y=b->xywh[1],r=b->xywh[2],covered=0;
                        for(int v=y-r;v<y+r;v++)for(int u=x-r;u<x+r;u++)
                            covered+=v<0 || v>=h || u<0 || u>=w || (mask[v*mask_width+u/8]&(1<<(u%8)));
                        fprintf(stderr,"GL guide edge slot=%d centre=%d,%d radius=%d covered=%d\n",badges,x,y,r,covered);
                    }
                    if(!((int)b->effect[2]&0x8000))continue;
                    inverted++;
                    int cx=b->xywh[0],cy=b->xywh[1],radius=b->xywh[2];
                    for(int y=SDL_max(0,cy-radius);y<SDL_min(h,cy+radius);y++)
                        for(int x=SDL_max(0,cx-radius);x<SDL_min(w,cx+radius);x++){
                            float u=(x+.5f-cx)/radius,v=(y+.5f-cy)/radius;
                            if(u*u+v*v>.55f*.55f)continue;
                            const Uint8 *rgb=after+4*((h-1-y)*w+x);
                            light+=rgb[0]>220 && rgb[1]>220 && rgb[2]>175;
                            dark+=rgb[0]<32 && rgb[1]<40 && rgb[2]<55;
                        }
                }
                if(badges)fprintf(stderr,"GL guide badges frame=%d total=%d inverted=%d ivory=%d dark=%d\n",
                                  frames,badges,inverted,light,dark);
                free(after);
            }
            free(base);
        }
        memcpy(goals,anchors,last*sizeof *goals);
    }
    glDisable(GL_BLEND);glUseProgram(prog);
    if(before){
        Uint8 *after=malloc(bytes);
        if(after){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
            unsigned changed=0,invalid=0;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int k=4*((h-1-y)*w+x);
                if(!memcmp(before+k,after+k,3))continue;
                changed++;
                if(mask[y*mask_width+x/8]&(1<<(x%8)))invalid++;
            }
            fprintf(stderr,"GL FX frame=%d particles=%d changed=%u HUD mismatches=%u types=%02x events=%02x demo=%d\n",
                frames,fx_count,changed,invalid,fx_types,fx_real,fx_demo);
            if((frames==120 || ((panel_test || optic_test) && frames%60==0)) && getenv("SWFX_GL_CAPTURE")){
                SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
                if(snap){
                    for(int j=0;j<h;j++)memcpy((Uint8*)snap->pixels+j*snap->pitch,after+4*(h-1-j)*w,4*w);
                    char name[40]="effetti.bmp";
                    if(optic_test)snprintf(name,sizeof name,"ottica-%d.bmp",frames);
                    else if(panel_test)snprintf(name,sizeof name,"cedimento-%d.bmp",frames);
                    SDL_SaveBMP(snap,name);SDL_FreeSurface(snap);
                }
            }
            free(after);
        }
        free(before);
    }
    if(vision==3 && check && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_EYE_TEST"))
        probe_scope(w,h);
    else ocular_pass(w,h,vision);
    vga_present(w,h,check);
    if(env_test && getenv("SWFX_WATCH_TEST"))capture_fire_watch(w,h);
    if(env_test && getenv("SWFX_SMOKE_TEST")){
        // The simulation may advance between terrain preparation and swap.
        unsigned tick=smoke_trails.tick;
        static unsigned last;
        if(last!=tick && (tick==90 || tick==100 || tick==107 || tick==108 ||
            tick==116 || tick==124 || tick==130 || tick==151)){
            last=tick;
            fprintf(stderr,"GL smoke tick=%u fires=%d active=%d residual=%d wind=%d\n",
                tick,visible_fires,smoke_trails.active,smoke_trails.lingering,smoke_trails.wind);
            SDL_Surface *pic=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
            if(pic){
                char path[40];
                snprintf(path,sizeof path,"fumo-%03u.bmp",tick);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pic->pixels);
                SDL_SaveBMP(pic,path);SDL_FreeSurface(pic);
            }
        }
    }
    if(vision && check && verify && getenv("SWFX_EYE_TEST")){
        SDL_Surface *pic=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(pic){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pic->pixels);
            SDL_SaveBMP(pic,vision==1?"ir.bmp":vision==2?"night.bmp":"scope.bmp");
            SDL_FreeSurface(pic);
        }
    }
    if(weather_test && (frames==120 || frames==180)){
        SDL_Surface *pic=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(pic){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pic->pixels);
            SDL_SaveBMP(pic,frames==120?"meteo-pioggia.bmp":"meteo-neve.bmp");
            SDL_FreeSurface(pic);
        }
    }
    if(brace_test==1 && getenv("SWFX_TACTICAL_TEST"))stage_retreat();
    if(brace_test==3 && getenv("SWFX_NAV_TEST"))stage_navigation();
    if((brace_test || combat_test || limb_test || idle_test || wear_test) && frames>=42 && frames<234 && !(frames&1) && getenv("SWFX_PANEL_CLIP")){
        SDL_Surface *pic=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        Uint8 *buf=malloc(bytes);
        if(pic && buf){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,buf);
            for(int j=0;j<h;j++)memcpy((Uint8*)pic->pixels+j*pic->pitch,buf+4*w*(h-1-j),4*w);
            char name[32];snprintf(name,sizeof name,aim_test?(aim_test==4?"ricarica-%03d.bmp":aim_test==3?"raffica-%03d.bmp":aim_test==1?"mira-%03d.bmp":"traverso-%03d.bmp"):skid_test?"scivolata-%03d.bmp":brace_test?"riparo-%03d.bmp":ballistic_test?(getenv("SWFX_NO_SPILL")?"buio-%03d.bmp":"ballistica-%03d.bmp"):handling_test?"manovra-%03d.bmp":step_test?"falcata-%03d.bmp":idle_test?"attesa-%03d.bmp":reaction_test?"reazioni-%03d.bmp":remnant_test?"residui-%03d.bmp":limb_test?"arti-%03d.bmp":wear_test?"ferite-%03d.bmp":motion_test?"corsa-%03d.bmp":"tiro-%03d.bmp",(frames-42)/2);
            SDL_SaveBMP(pic,name);
        }
        free(buf);SDL_FreeSurface(pic);
    }
    if((flash_test || demolition_test || scar_test || shot_test || panel_test || env_test || optic_test) && frames>=60 && frames<=(wing_test?760:burn_clip?480:240) && frames%2==0 &&
       w==1280 && h==720 && getenv("SWFX_PANEL_CLIP")){
        // Crop the real framebuffer, including the occlusion and lighting passes.
        int cw=(flash_test||demolition_test||scar_test||action_test||env_test||optic_test||chain_test)?w:512,ch=(flash_test||demolition_test||scar_test||action_test||env_test||optic_test||chain_test)?h:288;
        SDL_Surface *shot=SDL_CreateRGBSurfaceWithFormat(0,cw,ch,32,SDL_PIXELFORMAT_RGBA32);
        if(shot){
            Uint8 *buf=malloc(cw*ch*4);
            if(buf){
                glReadPixels((flash_test||demolition_test||scar_test||action_test||env_test||optic_test||chain_test)?0:20,(flash_test||demolition_test||scar_test||action_test||env_test||optic_test||chain_test)?0:h-52-288,cw,ch,GL_RGBA,GL_UNSIGNED_BYTE,buf);
                for(int j=0;j<ch;j++)memcpy((Uint8*)shot->pixels+j*shot->pitch,buf+4*cw*(ch-1-j),4*cw);
                char name[48];snprintf(name,sizeof name,flash_test?"flash-%03d.bmp":demolition_test?"ruin-%03d.bmp":slab_camera?"slabs-%03d.bmp":room_test?"rooms-%03d.bmp":chain_test?"chain-%03d.bmp":optic_test?"optics-%03d.bmp":env_test?"city-%03d.bmp":breach_test?"breach-%03d.bmp":scar_test?"scar-%03d.bmp":shot_test?"shot-%03d.bmp":action_test?"action-%03d.bmp":"panel-%03d.bmp",(frames-60)/2);
                SDL_SaveBMP(shot,name);free(buf);
            }
            SDL_FreeSurface(shot);
        }
    }
}
