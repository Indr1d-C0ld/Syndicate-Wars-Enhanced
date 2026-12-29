// SPDX-License-Identifier: GPL-2.0-or-later
// Draw localized passes on visible scenery before compositing the particles.
// A geometry tag of 255 denotes asphalt. 1 is other ground, 2..254 are faces.
enum OpticalLayer {RESIDUE,REFLECTION,SHAFT,THERMAL,WAVE,DUST,CONTACT,CAST_SHADOW,GLOW,PRECIPITATION,RIPPLE,OPTICAL_LAYERS};
enum { PROFILE_MARK=20 };
typedef struct {int x,y,z,kind;Uint32 seed;} Deposit;
static Deposit deposits[192];
static unsigned deposit_next;
static Billboard optical[OPTICAL_LAYERS][192];
static int optical_count[OPTICAL_LAYERS],optic_test,optic_map,optic_mission;
static GLuint optic_program,scene_copy;
static int copy_w,copy_h,action_test,weather_test;
#include "ocular.inc"
// Keep short contact shadows out of the particle and tactical guide pools.
// The CONTACT shader clips both axes to visible ground, behind the actors.
static Billboard shard_shadows[48];
static int shadow_pending,shadow_added;
static void shard_footprint(float x,float y,float radius,float height,float age){
    if(shadow_pending>=(int)SDL_arraysize(shard_shadows) || radius<=0)return;
    float lift=SDL_clamp(height/144.f,0.f,1.f);
    float fade=1-SDL_clamp(age/6.f,0.f,1.f);
    float opacity=.64f*(1-lift)*(1-lift)*fade;
    if(opacity<.01f)return;
    float a=SDL_max(1.7f,radius*1.48f)*(1+.75f*lift);
    float b=SDL_max(1.12f,.58f*a);
    if(x+a<0 || y+b<0 || x-a>=hi_w || y-b>=hi_h)return;
    shard_shadows[shadow_pending++]=(Billboard){{x,y,a,0},{.035f,.023f,.047f,opacity},{CONTACT,0,b,-1}};
}
static void shard_contact(PanelPoint p,float ground,float size,float settled){
    if(!optic_program || p.y-ground>=144 || settled>=6 ||
       shadow_pending>=(int)SDL_arraysize(shard_shadows))return;
    // The chip sits three units above the receiving surface at rest.
    float height=p.y-ground;
    p.y=ground-3;
    struct ShEnginePoint foot=project_piece(p);
    shard_footprint(foot.X,foot.Y,size,height,settled);
}
static void finish_shadows(void){
    // Larger objects and structural rubble have first claim on this layer.
    int n=optical_count[CONTACT];
    shadow_added=SDL_min(shadow_pending,(int)SDL_arraysize(optical[CONTACT])-n);
    if(shadow_added)memcpy(optical[CONTACT]+n,shard_shadows,shadow_added*sizeof *shard_shadows);
    optical_count[CONTACT]+=shadow_added;
}
static const char *optic_fragment=
"#version 330 core\n"
"uniform usampler2D overlay,geometry,visibility,people,outlines;"
"uniform sampler2D image;uniform bool dressed,shaped;uniform vec2 screenSize;uniform vec4 drift[3];uniform vec4 weatherMotion;uniform vec4 weatherLayers;"
"in vec2 uv;flat in vec4 paint,params;out vec4 color;"
"float hash(vec2 p){vec3 a=fract(p.xyx*vec3(.103,.111,.097));a+=dot(a,a.yzx+17.33);return fract((a.x+a.y)*a.z);}"
"float gridNoise(vec2 p,bool periodic){vec2 f=smoothstep(vec2(0),vec2(1),fract(p));"
"vec4 b=floor(p).xyxy+vec4(0.,0.,1.,1.);"
// Wrap the neighbour as well as the current cell, before hashing either one.
"if(periodic)b=mod(b,256.);"
"return mix(mix(hash(b.xy),hash(b.zy),f.x),mix(hash(b.xw),hash(b.zw),f.x),f.y);}"
"float noise2(vec2 p){return gridNoise(p,false);}"
"float flowing(vec2 p,vec2 offset){return gridNoise(p+offset,true);}"
"bool clearPixel(ivec2 p){"
"if(any(lessThan(p,ivec2(0)))||any(greaterThanEqual(p,ivec2(screenSize))))return false;"
"ivec2 q=ivec2(p.x/8,p.y);uint b=1u<<uint(p.x&7);"
"if((texelFetch(overlay,q,0).r&b)!=0u || (texelFetch(visibility,q,0).r&b)==0u)return false;"
"if(dressed && texelFetch(people,p,0).a!=0u)return false;"
"return !shaped || texelFetch(outlines,p,0).b==0u;}"
"void main(){ivec2 p=ivec2(gl_FragCoord.xy);p.y=int(screenSize.y)-1-p.y;"
"if(!clearPixel(p))discard;"
"uint d=texelFetch(geometry,2*p,0).g;bool floorTile=(d==1u || d==255u);"
"if(d==0u || (!floorTile && params.w>float(d)+2.))discard;"
"float r=length(uv),alpha=paint.a;vec3 c=paint.rgb;float seed=params.z;"
"int kind=int(params.x);"
"if(kind==9){"
"vec2 st=vec2(p)*540./screenSize.y;"
"bool snow=paint.r>.8;float amount=0.;"
"for(int i=0;i<2;i++){"
"float layer=float(i);float scale=1.+layer*.55;"
"vec2 q=st/scale;"
"if(snow)q.x+=2.*sin(q.y*.026+weatherMotion.y+layer);"
"q-=(i==0?weatherLayers.xy:weatherLayers.zw);"
"vec2 cell=snow?vec2(23.,23.):vec2(18.,39.);"
"vec2 id=mod(floor(q/cell),256.);vec2 offset=vec2(hash(id),hash(id+17.));"
"vec2 delta=mod(q,cell)-cell*(snow?.23+.54*offset:.25+.50*offset);"
// Integer harmonics keep individual flakes continuous across the sway wrap.
"if(snow){float phase=6.2831853*hash(id+41.)+weatherMotion.y*(1.+step(.65,offset.y));"
"delta-=vec2(weatherMotion.z*sin(phase),weatherMotion.w*cos(phase));}"
"else{delta.x-=delta.y*weatherMotion.x;delta.y*=i==0?weatherMotion.z:weatherMotion.w;}"
"amount+=max(0.,1.-length(delta)*.79)*(.45+.55*offset.x);}"
"alpha*=amount;}"
"else if(kind==10){if(!floorTile)discard;"
"alpha*=1.-smoothstep(.04,.25,abs(r-.78));}"
"else if(kind>=5){if(!floorTile)discard;"
"if(kind==8){float fade=1.-smoothstep(.0,1.,r);"
"c=vec3(1.,.32,.052);alpha*=fade*fade*(.7+.3*noise2(uv*43.));}"
"else if(kind==5){float n=noise2(uv*12.);float grain=noise2(uv*78.);"
"alpha*=(1.-smoothstep(.19,.96,r+.34*(n-.5)))*(.4+.56*grain);"
"c=vec3(.56,.49,.40)*(.71+.55*grain);}"
"else if(kind==6)alpha*=1.-smoothstep(.42,1.,r);"
"else{float pen=.10+.24*(uv.x+1.);"
"alpha*=(1.-smoothstep(1.-pen,1.,abs(uv.y)))*(1.-smoothstep(.54,1.,abs(uv.x)));}}"
"else if(kind==0){"
"if((params.w<0.)!=floorTile || (!floorTile && abs(float(d)-params.w)>5.))discard;"
"float grit=noise2(uv*67.+seed),n=noise2(uv*8.+seed);"
"float a=atan(uv.y,uv.x);float edge=r+.28*(n-.5)+.19*(grit-.5)+.04*sin(17.*a+seed);"
"float ring=1.-smoothstep(.0,.11,abs(edge-.57));"
"c+=vec3(.15,.125,.095)*ring*grit+.035*n;"
"alpha*=(1.-smoothstep(.15,.93,edge))*(.63+.37*grit);"
"if(paint.b>.45){float branch=abs(sin(7.*a+5.*n+2.*sin(18.*r)));"
"float aa=clamp(fwidth(branch)*.83,.12,.58);"
"c=paint.rgb*(.30+.42*grit);alpha=max(alpha*.13,(1.-smoothstep(.03,.16+aa,branch))*(1.-smoothstep(.37,.86,r)));}"
"else if(paint.g>.45){c=vec3(.025,.055,.07)+paint.rgb*ring*.53;alpha=max(alpha*.69,ring*.72);}"
"else if(paint.r>.7){c=vec3(.08,.017,.007)+vec3(.64,.13,.01)*smoothstep(.64,.98,grit)*ring;"
"alpha=1.-smoothstep(.24,.95,edge);}"
"else if(paint.r>.07){float crack=abs(sin(a*6.+n+.4*sin(21.*r)));"
"alpha=max(alpha,(1.-smoothstep(.0,.17,crack))*(1.-smoothstep(.2,.87,r)));"
"c=mix(vec3(.015,.011,.014),vec3(.61,.53,.42),ring*.67);}"
"}else if(kind==1){"
"if(d!=255u)discard;"
"float y=uv.y*.5+.5;float ripple=noise2(vec2(uv.x*3.,uv.y*77.)+seed);"
"float u=uv.x+.28*(ripple-.5)+.09*(noise2(uv*19.)-.5);"
"float rough=.25+.75*noise2(vec2(uv.x*12.,uv.y*206.)+seed);"
"float glint=exp(-abs(u)*19.)*.9+exp(-u*u*5.)*.41;"
"alpha*=glint*rough*(1.-smoothstep(.0,1.,y))*smoothstep(0.,.08,y);"
"}else if(kind==2){"
"float y=uv.y*.5+.5;float width=.17+.83*y;"
"float density=0.;"
"for(int i=0;i<5;i++){float z=float(i)*.21;"
"vec2 q=vec2((uv.x+.12*sin(uv.y*3.+seed+z))/width,y);"
"float fog=flowing(q*vec2(2.7,4.7)+seed+z*2.7,drift[0].xy);"
"density+=exp(-q.x*q.x*2.9)*(.19+.81*fog);}"
"alpha*=density*.2*smoothstep(0.,.23,y)*(1.-smoothstep(.6,1.,y));"
"}else{"
"if(r>=1.)discard;if(kind==3){"
"vec2 q=uv*vec2(4.,6.)+seed;"
"q.x+=.74*sin(uv.y*4.+drift[2].z+seed)+.5*flowing(q*.67,drift[1].xy);"
"vec2 shift=vec2(flowing(q,drift[0].zw)-.5,flowing(q*.77+9.,drift[1].zw)-.5);"
"shift+=.32*(flowing(q*2.7,drift[2].xy)-.5);"
"vec2 delta=shift*vec2(9.,4.)*(screenSize.y/720.)*(1.-smoothstep(.12,1.,r));"
"ivec2 dst=p+ivec2(round(delta));"
"if(!clearPixel(dst) || texelFetch(geometry,2*dst,0).g!=d)discard;"
"c=texelFetch(image,ivec2(dst.x,int(screenSize.y)-1-dst.y),0).rgb;"
"}if(kind==4){"
"float edge=r-.81+.033*(noise2(uv*8.+seed)-.5);"
"float band=exp(-edge*edge*173.);float wake=exp(-pow(abs(edge+.128)*14.,2.));"
"float response=band-.52*wake;if(max(band,wake)<.008)discard;"
"vec2 v=uv*vec2(1.,.56);"
"ivec2 src=p+ivec2(round(v*response*(screenSize.y/720.)*16.*alpha));"
"if(!clearPixel(src)||texelFetch(geometry,2*src,0).g!=d)discard;"
"c=texelFetch(image,ivec2(src.x,int(screenSize.y)-1-src.y),0).rgb;"
"float aa=max(.012,.8*fwidth(edge));"
"c+=(paint.r>0.?paint.rgb*.75:vec3(.41,.32,.22))*(1.-smoothstep(.007,.03+aa,abs(edge)));"
"c*=1.-.33*wake;alpha*=max(band,.69*wake);"
"}else alpha*=1.-smoothstep(.42,.99,r);}"
"color=vec4(c,clamp(alpha,0.,1.));}";
static void reset_deposits(void){
    memset(deposits,0,sizeof deposits);deposit_next=0;
    optic_map=current_map;optic_mission=ingame.CurrentMission;
}
static void init_optics(void){
    reset_deposits();copy_w=copy_h=0;
    weather_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_WEATHER_TEST");
    optic_test=verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_OPTICS_TEST");
    eye_program=0;
    optic_program=program(plume_vertex,optic_fragment,0);
    if(!optic_program)return;
    eye_program=program(vert,eye_shader,0);
    glGenTextures(1,&scene_copy);
    glUseProgram(optic_program);
    sampler(optic_program,"image",2);sampler(optic_program,"overlay",3);
    sampler(optic_program,"geometry",4);sampler(optic_program,"visibility",5);
    sampler(optic_program,"people",13);sampler(optic_program,"outlines",14);
    glUseProgram(prog);
}
static void leave_mark(int x,int y,int z,int kind){
    if(!optic_program || x<0 || z<0 || x>=32768 || z>=32768)return;
    // Small impact pits stay on the wall at their observed height. Large
    // residues land on the terrain, even when a fire started above ground.
    int ground=ground_height(x,z);
    if(kind!=STRIKE_FX || abs(y-ground)<65)y=ground;
    int side=kind==STRIKE_FX?24:95;
    for(int i=0;i<192;i++){
        Deposit *e=deposits+i;
        if(e->kind==kind && abs(x-e->x)<side && abs(z-e->z)<side && abs(y-e->y)<side)return;
    }
    deposits[deposit_next++%192]=(Deposit){x,y,z,kind,mix_citizen(31u*x+z+kind)};
}
static void optic(int layer,float x,float y,float a,float b,float rot,float seed,int rgb,float opacity,int depth){
    if(optical_count[layer]>=192 || opacity<=.002f || x+a+b<0 || y+a+b<0 || x-a-b>hi_w || y-a-b>hi_h)return;
    optical[layer][optical_count[layer]++]=(Billboard){{x,y,a,b},
        {(rgb>>16)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,opacity},{layer,rot,seed,depth}};
}
static int visual_weather(void){
    if(weather_test)return frames<150?MWeathr_Rainy:MWeathr_Snowy;
    int m=ingame.CurrentMission;
    if(m<0 || m>=MISSIONS_MAX_COUNT || (mission_list[m].Atmosphere&15)!=MAtmsph_Earth)return MWeathr_None;
    return mission_list[m].Atmosphere>>4;
}
typedef struct {double x,y,fall,sway;float slope,rain_rate;int weather;} WeatherFlow;
static WeatherFlow weather_flow;
// The oscillation and flake radius must fit the 23% snow cell margin.
static const float snow_swing=3.f,snow_bob=.85f;
// Integrate displacement rather than multiplying a changing wind by mission time.
static void advance_weather(WeatherFlow *flow,int weather,Uint32 elapsed,float wx,float wy,int reset){
    if(reset || flow->weather!=weather){
        *flow=(WeatherFlow){.weather=weather};
        elapsed=0;
    }
    if(weather!=MWeathr_Rainy && weather!=MWeathr_Snowy)return;
    float speed=weather==MWeathr_Rainy?108.f:34.f;
    double dt=elapsed/4096.;
    flow->fall+=(weather==MWeathr_Rainy?238.:26.)*dt;
    flow->sway=fmod(flow->sway+1.6*dt,6.283185307179586);
    flow->x+=wx*speed*dt;
    flow->y+=wy*speed*dt;
    flow->rain_rate=SDL_max(1.f,238.f+wy*speed);
    flow->slope=SDL_clamp(wx*speed/flow->rain_rate,-.32f,.32f);
}
// A 30 ms exposure in layer space. Leave room for the tilted ends inside
// the 18 x 39 rain cell, even at the maximum projected slope.
static float rain_stretch(const WeatherFlow *flow,int layer){
    float radius=SDL_clamp(flow->rain_rate*(layer?1.33f:1.f)*.030f,4.f,9.4f);
    return 1.f/(.79f*radius);
}
// Wrap each layer at the shader's 256-cell repeat, before rounding to float.
static void weather_offsets(const WeatherFlow *flow,float out[4]){
    int snow=flow->weather==MWeathr_Snowy;
    for(int i=0;i<2;i++){
        double rate=i?1.33:1.;
        out[2*i]=fmod(flow->x*rate,256*(snow?23.:18.));
        out[2*i+1]=fmod((flow->y+flow->fall)*rate,256*(snow?23.:39.));
    }
}
static void precipitation(void){
    int weather=visual_weather();
    if(!optic_program || (weather!=MWeathr_Rainy && weather!=MWeathr_Snowy))return;
    float x=hi_w*.5f,y=hi_h*.5f;
    // Layers 5..10 use two screen vectors in plume_vertex.
    optic(PRECIPITATION,x,y,x,0,0,y,weather==MWeathr_Rainy?0x9acfff:0xe4f4ff,
          weather==MWeathr_Rainy?.54f:.86f,0);
}
static int wet_street(void){
    int m=ingame.CurrentMission;
    return m>=0 && m<MISSIONS_MAX_COUNT && (mission_list[m].Atmosphere>>4)==MWeathr_Rainy;
}
static int street_shafts;
static void reflect_lamps(void){
    if(!fx_active || !optic_program)return;
    int weather=visual_weather(),wet=weather==MWeathr_Rainy;
    int transient=optical_count[SHAFT];
    for(int i=0;i<light_count;i++){
        if(lamp_ids[i]<0)continue; // transient sources already use radiant()
        int rgb=0;
        for(int c=0;c<3;c++)rgb=rgb*256+(int)(255*tints[i][c]);
        float radius=sources[i][2],length=radius*(wet?.81f:.48f);
        if((wet || weather==MWeathr_Snowy) && sources[i][3]>.3f)
            optic(SHAFT,sources[i][0],sources[i][1]+radius*.31f,radius*.61f,radius*.79f,
                wet?.18f:0,lamp_ids[i]%137,rgb,sources[i][3]*(wet?.29f:.42f),0);
        optic(REFLECTION,sources[i][0],sources[i][1]+length*.86f,radius*.34f,length,
            0,lamp_ids[i]%137,rgb,sources[i][3]*(wet?.56f:.21f),0);
    }
    street_shafts=optical_count[SHAFT]-transient;
}
static void radiant(float x,float y,float radius,int depth,int rgb,float strength,float seed,int heat){
    vga_lamp(x,y,radius,rgb,strength);
    if(!optic_program || strength<.03f)return;
    int wet=wet_street();
    float length=radius*(wet?1.32f:.89f);
    optic(REFLECTION,x,y+length*.86f,radius*.61f,length,0,seed,rgb,strength*(wet?1.32f:.76f),depth);
    optic(SHAFT,x-radius*.09f,y-radius*.48f,radius*.74f,radius*.91f,-.12f,seed,rgb,.39f*strength,depth);
    if(heat)optic(THERMAL,x,y-radius*.57f,radius*.49f,radius*.84f,0,seed,0,strength,depth);
}
static void project_deposits(void){
    for(int i=0;i<192;i++){
        Deposit e=deposits[i];
        if(!e.kind || abs(e.x-engn_xc)>9500 || abs(e.z-engn_zc)>9500)continue;
        int ground=abs(e.y-ground_height(e.x,e.z))<65;
        struct ShEnginePoint p=project_piece((PanelPoint){e.x,e.y,e.z});
        float size=overall_scale*(e.kind==STRIKE_FX?.034f:e.kind==FIRE_FX?.135f:.205f);
        int profile=e.kind-PROFILE_MARK;
        int tint=profile==INCENDIARY?0xff3300:profile==PLASMA?0x21ea70:
                 profile==ELECTRIC?0xac79ff:e.kind==STRIKE_FX?0x271c19:0x100b0b;
        float width=profile==INCENDIARY?1.52f:profile==ELECTRIC?1.27f:1;
        optic(RESIDUE,p.X,p.Y,size*width,size*(ground?.53f:.92f),0,e.seed%173,
            tint,.95f,ground?-1:SDL_clamp(128+p.Depth/48,2,254));
    }
}
// The verification camera follows the ambulance. Find the nearest ground
// point to a screen anchor once, then keep the site fixed in map space.
static void emit_pulse(int,int,int,int,int,int,int);
static void optics_fixture(void){
    static int x,y,z;
    if(frames<68)return;
    if(!deposit_next){
        int best=0x7fffffff;
        for(int dx=-960;dx<=960;dx+=16)for(int dz=-960;dz<=960;dz+=16){
            int xx=engn_xc+dx,zz=engn_zc+dz,yy=ground_height(xx,zz);
            struct ShEnginePoint p=project_piece((PanelPoint){xx,yy,zz});
            int u=p.X-hi_w*.245f,v=p.Y-hi_h*.39f;
            int err=u*u+v*v;
            if(err<best){best=err;x=xx;y=yy;z=zz;}
        }
        emit_pulse(BURST_FX,-4000,x,y,z,21,30);
        for(int i=1;i<=5;i++)leave_mark(x+i*51,y,z+157+i*22,STRIKE_FX);
    }
    if(frames<162)emit_pulse(FIRE_FX,-4001,x,y,z,9,2);
}
// One full 32-bit clock spans 2^20 seconds. Round each speed to the
// nearest whole number of 256-cell traversals over that interval. Unsigned
// multiplication keeps the fractional position even across clock rollover.
static float optical_phase(Uint32 tick,double speed){
    Uint32 cycles=(Uint32)(speed*4096.+.5);
    return (Uint32)(tick*cycles)*(1.f/16777216.f);
}
static void optical_time(Uint32 tick){
    // Scale each octave's velocity before wrapping, never the wrapped offset.
    const double tau=6.283185307179586;
    float offsets[12]={
        optical_phase(tick,.13),optical_phase(tick,.29),
        optical_phase(tick,.29),optical_phase(tick,1.66),
        optical_phase(tick,.29*.67),optical_phase(tick,1.66*.67),
        optical_phase(tick,.29*.77),optical_phase(tick,1.66*.77),
        optical_phase(tick,.29*2.7+1),optical_phase(tick,1.66*2.7+1),
        optical_phase(tick,2.*256./tau)*(tau/256.),0
    };
    glUniform4fv(glGetUniformLocation(optic_program,"drift[0]"),3,offsets);
}
static void optics_draw(int w,int h,int check){
    if(!optic_program)return;
    // A presentation can reuse the previous world draw and its lamp list.
    if(optic_test && (frames==120 || frames==240))
        fprintf(stderr,"GL shafts frame=%d transient=%d street=%d\n",
                frames,optical_count[SHAFT]-street_shafts,street_shafts);
    glUseProgram(optic_program);
    glUniform2f(glGetUniformLocation(optic_program,"screenSize"),w,h);
    if(optical_count[SHAFT] || optical_count[THERMAL])optical_time(render_anim_turn);
    if(optical_count[PRECIPITATION]){
        float offsets[4];weather_offsets(&weather_flow,offsets);
        glUniform4fv(glGetUniformLocation(optic_program,"weatherLayers"),1,offsets);
        glUniform4f(glGetUniformLocation(optic_program,"weatherMotion"),weather_flow.slope,weather_flow.sway,
                    weather_flow.weather==MWeathr_Snowy?snow_swing:rain_stretch(&weather_flow,0),
                    weather_flow.weather==MWeathr_Snowy?snow_bob:rain_stretch(&weather_flow,1));
    }
    sampler(optic_program,"dressed",actors_active);
    sampler(optic_program,"shaped",actors_active && shape_on && (shape_count || civil_count || car_count));
    glEnable(GL_BLEND);
    size_t bytes=(size_t)w*h*4;
    int sample=scar_test && !breach_test && frames%10==0 && shadow_added &&
               optical_count[CONTACT]==shadow_added;
    int inspect=check && (weather_test || flash_test || optic_test || action_test || room_test);
    Uint8 *old=(inspect || sample)?malloc(bytes):NULL,*now=old?malloc(bytes):NULL;
    if(now && inspect)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,old);
    for(int k=0;k<OPTICAL_LAYERS;k++){
        if(!optical_count[k])continue;
        if(k==THERMAL || (k==WAVE && !optical_count[THERMAL])){
            bind2(2,scene_copy);
            if(copy_w!=w || copy_h!=h){
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
                copy_w=w;copy_h=h;
            }
            glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
        }
        glBlendFuncSeparate(GL_SRC_ALPHA,(k==REFLECTION || k==SHAFT || k==GLOW)?GL_ONE:GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
        if(now && sample && !inspect && k==CONTACT)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,old);
        for(int i=0;i<optical_count[k];i+=64){
            int n=SDL_min(64,optical_count[k]-i);
            glUniform4fv(glGetUniformLocation(optic_program,"data[0]"),n*3,optical[k][i].xywh);
            glDrawArrays(GL_TRIANGLES,0,n*6);
        }
        if(now && (inspect || (sample && k==CONTACT))){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,now);
            unsigned changed=0,invalid=0;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int j=4*((h-1-y)*w+x),b=y*mask_width+x/8;
                if(!memcmp(old+j,now+j,3))continue;
                changed++;
                if(((mask[b]|~visible[b])&(1<<(x%8))) ||
                   (actors_active && actors[y*w+x].layer) ||
                   (actors_active && shape_on && (shape_count || civil_count || car_count) && shapes[y*w+x].pose))invalid++;
            }
            if(sample && k==CONTACT)
                fprintf(stderr,"GL shard shadows frame=%d count=%d pixels=%u outside=%u\n",frames,shadow_added,changed,invalid);
            if(inspect)fprintf(stderr,"GL optics frame=%d layer=%d count=%d changed=%u outside=%u\n",frames,k,optical_count[k],changed,invalid);
            Uint8 *tmp=old;old=now;now=tmp;
        }
    }
    free(old);free(now);
    if(optical_count[THERMAL] || optical_count[WAVE])bind2(2,tex[2]);
    glDisable(GL_BLEND);glUseProgram(prog);
}
