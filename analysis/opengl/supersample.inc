// SPDX-License-Identifier: GPL-2.0-or-later
// Second geometry pass. Rasterize the original projected triangles at twice
// the width and height. Never scale the finished screen or the HUD.
#include "materials.inc"
typedef struct { GLfloat x,y,u,v,light,page,s,t,layer,depth,wear,seed,pu,pv,stage,kind,hitU,hitV,growth,originCol,timing[4],levels[4],world[4],marks[2]; unsigned face; GLfloat partial[6],flames[6],floors[3]; } SampleVertex;
static SampleVertex *hi_vertices;
static GLuint hi_program,hi_fbo,hi_vao,hi_buffer;
#include "scars.inc"

// The engine passes palette indices and 16.16 UV/light coordinates. Interpolate
// UV and lighting first, then sample the indexed page and its fade table.
static const char *hi_v =
"#version 330 core\n"
"layout(location=14) in vec3 slabAge;flat out vec3 floorTime;"
"layout(location=10) in vec3 lowAge;layout(location=11) in vec3 highAge;"
"layout(location=12) in vec3 lowFire;layout(location=13) in vec3 highFire;flat out vec3 lowerBays,upperBays,lowerFire,upperFire;"
"layout(location=9) in vec2 marks;flat out vec2 markRange;"
"layout(location=8) in vec4 position;out vec3 worldPos;flat out int building;"
"layout(location=0) in vec2 xy; layout(location=1) in vec4 attrs;"
"layout(location=6) in vec4 ages;flat out vec4 timers;"
"layout(location=7) in vec4 rooms;flat out vec4 levels;"
"layout(location=5) in vec4 splitData;flat out vec4 splitInfo;"
"layout(location=4) in vec4 damage;out vec4 panel;"
"layout(location=3) in vec3 wall;flat out vec3 surface;"
"layout(location=2) in vec3 local;out vec3 detailUV;"
"uniform vec2 size; out vec3 uvLight; flat out int page;"
"void main(){floorTime=slabAge;lowerFire=lowFire;upperFire=highFire;lowerBays=lowAge;upperBays=highAge;markRange=marks;worldPos=position.xyz;building=int(position.w);gl_Position=vec4(2.*xy/size-1.,0.,1.);"
"timers=ages;levels=rooms;splitInfo=splitData;panel=damage;surface=wall;detailUV=local;uvLight=attrs.xyz;page=int(attrs.w);}";
static const char *hi_f =
"#version 330 core\n"
"uniform usampler2D pages,fade; in vec3 uvLight; flat in int page;"
"uniform sampler2DArray packTex;in vec3 detailUV;"
"flat in vec4 splitInfo;flat in vec3 surface;in vec4 panel;uniform float clockTime;"
"float grit(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}"
"float grain(vec2 p){vec2 b=floor(p),f=smoothstep(vec2(0),vec2(1),fract(p));"
"return mix(mix(grit(b),grit(b+vec2(1,0)),f.x),mix(grit(b+vec2(0,1)),grit(b+1.),f.x),f.y);}"
"layout(location=1) out vec4 paint;layout(location=0) out uvec2 result;"
"flat in vec4 timers,levels;"
#include "interior_shader.inc"
"in vec3 worldPos;flat in int building;"
"uniform int ventCount;uniform vec4 firePos[8];uniform int emitter[8];"
#include "frontage_shader.inc"
#include "scar_shader.inc"
#include "partial_shader.inc"
"bool nativeOpening=false;"
"void flexSign(){"
"vec2 st=panel.xy;"
"float span=4.*st.x*(1.-st.x);"
"float hinge=exp(-6.*abs(st.x-splitInfo.x));"
"float dy=span*(.55+.45*hinge)*splitInfo.y*.31;"
"float y=st.y+dy;"
"float aa=clamp(fwidth(y),.003,.045);"
"float plate=smoothstep(.15,.15+aa,y)*(1.-smoothstep(.85-aa,.85,y));"
"float edge=1.-smoothstep(.012,.012+aa,abs(abs(y-.5)-.32));"
"float flash=step(.001,splitInfo.w)*(1.-smoothstep(8.,22.,timers.w));"
"float light=1.-.86*flash*step(.63,grit(vec2(floor(st.x*9.),floor(min(timers.w,20.)*2.))));"
"float dead=step(.73,hinge)*smoothstep(3.,7.,timers.w)*splitInfo.w;"
"vec3 neon=vec3(1.,.04,.42)*light*(1.-dead);"
"if(splitInfo.z> -1.5)neon*=.32*splitInfo.w;"
"vec3 backing=vec3(.034,.042,.062)+.035*grain(st*36.);"
"vec3 c=backing+edge*vec3(.35,.38,.42);"
"float stripe=abs(abs(y-.5)-.235);"
"c+=neon*(.75*exp(-46.*stripe)+.3*exp(-12.*stripe));"
"if(detailUV.z>=0.)c+=texture(packTex,vec3(clamp(detailUV.xy-vec2(0,dy),0.,1.),detailUV.z)).rgb*(1.-dead)*light;"
"else c+=paint.rgb*light*(1.-dead);"
"if(splitInfo.z< -1.5){"
"float bars=step(.45,fract(st.x*23.+y*.67));"
"float mask=smoothstep(.03,.07,abs(st.x-.5))*(1.-smoothstep(.34,.38,abs(st.x-.5)));"
"c+=mask*bars*neon*.63*(1.-smoothstep(.065,.084,abs(y-.5)));"
"float diamond=abs(abs(st.x-.5)*2.1+abs(y-.5)-.115);"
"c+=vec3(.29,.91,1.)*exp(-49.*diamond)*light*(1.-dead);}"
"paint=vec4(mix(backing,c,plate),1.);}"
"void shadeSurface(){ivec2 uv=ivec2(floor(uvLight.xy))&255;uv.y+=256*page;"
"int idx=int(texelFetch(pages,uv,0).r);int l=clamp(int(uvLight.z),0,63);"
"result=uvec2(texelFetch(fade,ivec2(idx,l),0).r,uint(max(1.,surface.x)));"
"paint=vec4(0);if(detailUV.z>=0.){paint=texture(packTex,detailUV);"
"paint.rgb*=clamp(uvLight.z/32.,.05,1.9);}"
"float wear=abs(surface.y);if(wear<=0.)return;"
"vec2 st=detailUV.z>=0.?detailUV.xy:fract(uvLight.xy/64.);"
"float seed=surface.z;vec2 q=st-.5-.22*sin(seed*vec2(31.,87.));"
"float n=grain(st*36.+seed),h=grain(st*11.+seed);"
"float r=length(q)+.085*(n-.5)+.12*(h-.5);"
"float soot=1.-smoothstep(.04,.31,r-.36*wear);"
"float a=atan(q.y,q.x);float line=abs(sin(a*5.+h*1.7+n*.58));"
"float crack=(1.-smoothstep(.06,.21,line))*(1.-smoothstep(.28,.61,r-.25*wear));"
"float hole=1.-smoothstep(.015,.055,r-.24*wear);"
"vec3 c=mix(vec3(.13,.12,.12),paint.rgb,paint.a);"
"c=mix(c,vec3(.034,.024,.021)+n*.06,soot*wear);"
"c=mix(c,vec3(.018,.014,.013),max(hole,crack)*smoothstep(0.,.32,wear));"
"float ridge=(1.-smoothstep(.0,.13,abs(line-.27)))*(1.-smoothstep(.19,.62,r));"
"c+=vec3(.31,.28,.24)*ridge*wear*(.35+.65*n);"
"c+=vec3(.16,.14,.12)*(1.-smoothstep(.015,.05,abs(r-.24*wear-.04)))*wear;"
"int kind=int(panel.w+.5);"
"bool glazing=(kind==1 && splitInfo.x>0.);"
"if(glazing){"
"float strip=step(.93,fract(panel.x*10.))+step(.94,fract(panel.y*4.));"
"vec3 reflection=vec3(.025,.073,.12)+vec3(.07,.09,.13)*h+vec3(.11,.18,.23)*strip;"
"paint=mix(paint,vec4(reflection,1.),.78);}"
"if(kind==1 && !glazing){vec2 pane=fract(st*2.);"
"c=mix(c,vec3(.11,.29,.45)+.25*h,.65*wear);"
"c+=vec3(.49,.74,.96)*crack*wear;"
"if(pane.x>.16 && pane.x<.84 && pane.y>.16 && pane.y<.68){"
"float chip=grit(floor(st*26.));"
"c=mix(c,vec3(.58,.8,.93),crack*wear);"
"if(chip<wear*soot)c=vec3(.012,.017,.024)+.09*chip;}}"
"if(!glazing)paint=mix(paint,vec4(c,1.),min(1.,wear*4.)*max(ridge,max(soot,max(hole,crack))));"
"if(kind==2){float gritMask=smoothstep(.15,.55,wear)*soot;"
"paint=mix(paint,vec4(vec3(.43,.39,.33)*(.52+.92*n)*(1.-.91*crack)*(1.-.89*hole),1.),gritMask);}"
"if(kind==3){float scratch=1.-smoothstep(.0,.065,abs(fract(st.x*14.+st.y*3.+.16*n)-.5));"
"paint.rgb+=vec3(.36,.38,.42)*scratch*soot*wear;}"
// Build crooked primary fissures and connected forks in face coordinates.
"if(splitInfo.z>0.){"
"vec2 p=(panel.xy-splitInfo.xy)*vec2(1.45,1.);"
"float px=clamp(length(fwidth(p)),.001,.025);float dist=2.;"
"for(int i=0;i<9;i++){float k=float(i)+seed*13.;"
"float theta=.69813*float(i)+seed*2.+.34*sin(19.*k);"
"vec2 dir=vec2(cos(theta),sin(theta));"
"float t=dot(p,dir),side=dot(p,vec2(-dir.y,dir.x));"
"float endAt=splitInfo.z*(.44+.23*sin(k*43.));"
"if(glazing)endAt=min(endAt,.065*timers.w);"
"if(t<0. || t>endAt)continue;"
"float bend=.016*sin(t*49.+k)+.009*sin(t*107.-k)+.004*sin(t*267.+k);"
"float d=side-bend*smoothstep(0.,.07,t);"
"float width=(kind==1?.004:.008)*(1.-t/endAt);"
"dist=min(dist,abs(d)-width);"
"for(int j=0;j<2;j++){float b=t-.065-.105*float(j)-.025*sin(17.*k);"
"if(b>0. && b<.13)dist=min(dist,abs(d+(j==0?.64:-.76)*b+.008*sin(125.*b))-.46*width);}}"
"float cut=1.-smoothstep(-.4*px,1.25*px,dist);"
"float lip=1.-smoothstep(.0,1.35*px,abs(dist-1.6*px));"
"vec3 edgeColor=kind==1?vec3(.69,.93,1.):vec3(.73,.61,.49);"
"paint=mix(paint,vec4(edgeColor,1.),lip*.68);"
"paint=mix(paint,vec4(.013,.009,.019,1.),cut*.98);}"
"if(glazing && splitInfo.z>0.)fractureGlass(panel.xy,splitInfo.xy,timers.w,seed);"
"if(panel.z>.5){vec2 local=panel.xy;float y=local.y;"
"float flicker=step(.24,grit(vec2(floor(clockTime*1.6),seed)))*(1.-smoothstep(.77,.91,wear));"
"if(kind==4){float strip=abs(fract(y*5.)-.5);"
"float lit=step(.15,fract(local.x*8.+seed))*flicker*(1.-smoothstep(.68,.98,wear));"
"paint=mix(paint,vec4(.98,.04,.62,1.),exp(-strip*9.)*lit);}"
"if(kind==5){float seam=step(.92,fract(local.y*9.))*step(.55,fract(local.x*3.));"
"paint.rgb+=seam*vec3(.03,.44,.47)*flicker;}"
"float col=floor((local.x-.17)/.22);float f=fract((local.x-.17)/.22);"
"int bay=clamp(int(col),0,2);float elapsed=timers[bay];"
// Timers are indexed by physical bay. The last release starts the collapse.
"float rank=splitInfo.w==1.?(col==1.?0.:col==0.?1.:2.):abs(col-splitInfo.w);"
"float fall=panel.z>2.5 && kind<=3?min(timers.x,min(timers.y,timers.z))-8.-6.*rank:-50.;"
"float bend=smoothstep(-8.,3.,fall);float broken=smoothstep(0.,8.,fall);"
"float sag=bend*(.028+.104*sin(f*3.14159)+.033*(h-.5));"
// Delayed settlement at the lintel and a diagonal shear near the jambs.
"float settle=smoothstep(4.,31.,fall);float arch=sin(f*3.14159);"
"float lintel=settle*arch*(.047+.026*h);"
"y+=sag*(1.-smoothstep(.02,.42,abs(y-.5)))+lintel*smoothstep(.57,.81,y);"
"if(col>=0. && col<3. && settle>0.){"
"float fault=abs(min(f,1.-f)-.74*(y-.74)+.056*(n-.5));"
"float shear=(1.-smoothstep(.018,.056,fault))*smoothstep(.78,.84,y)*(1.-smoothstep(.84,.99,y));"
"paint.rgb*=1.-.86*shear*settle;}"
"float level=step(.5,y);float row=clamp((y-.18)/.32-level,0.,1.);"
"float delay=1.35*(step(.5,f)+2.*level);"
"if(splitInfo.x>.5)delay+=1.35*(1.-2.*step(.5,f));"
"if(splitInfo.y>.60)delay+=2.7*(1.-2.*level);"
"float tear=.022*(n-.5)+.044*(h-.5)+.035*(f-.5)*sin(seed*34.+col);"
"float rim=min(min(y-.18,.82-y),min(f,1.-f)*.38)+tear;"
"rim=min(rim,(elapsed-delay)*.12+.05*(n-.5));"
"if(col>=0. && col<3. && panel.z>(splitInfo.w==1.?(col==1.?.5:col==0.?1.5:2.5):abs(col-splitInfo.w)+.5) && rim>-.018){"
"int floorId=int(level);"
"vec3 bed=room(vec2(f,row),seed*31.+level*4.3+col*1.7,elapsed,levels[floorId],levels[2+floorId]);"
"if(kind==1 && rim<.035 && n>.34)bed+=vec3(.41,.78,.96)*n;"
"if(kind==2 && rim<.026)bed*=.46+.75*n;"
"if(kind==4){bed*=.36;bed+=vec3(1.,.04,.61)*exp(-abs(fract(y*5.)-.5)*8.)*flicker*step(.62,f);}"
"if(kind==5){vec2 pcb=fract(vec2(f*5.,y*16.));"
"bed=vec3(.02,.12,.1)*(.35+n)+vec3(.06,.32,.28)*step(.9,pcb.y);"
"if(all(lessThan(pcb,vec2(.65,.7))))bed=vec3(.026,.028,.034);"
"if(length(pcb-.8)<.12)bed=vec3(.14,.79,1.)*flicker;}"
"if(fall> -8.){"
"float gap=abs(f-.53+.22*(n-.5));float band=abs(y-.5);"
"if(band<.034 && gap>.32*broken)bed=vec3(.42,.37,.31)*(.4+n);"
"if(gap<broken*.31 && band<.09*broken)bed*=.13;"
"if(band<.132 && abs(f-.38-.19*(y-.5)-.08*sin(y*37.))<.013)bed=vec3(.33,.19,.11);"
"float ash=smoothstep(10.,34.,fall)*(1.-smoothstep(.13,.41,y+.17*n));"
"bed=mix(bed,vec3(.45,.396,.32)*(.35+n),ash*.8);}"
"if(rim<.014)bed=vec3(.38,.34,.29)*(.44+n);"
"paint=vec4(bed,1.);nativeOpening=true;}}}"
"void main(){shadeSurface();if(building==0)return;if(splitInfo.z<0.)flexSign();if(!nativeOpening){if(markRange.y>0.)scarSurface();exposeRoom();}if(ventCount==0)return;"
"vec3 normal=normalize(cross(dFdx(worldPos),dFdy(worldPos)));"
"float energy=0.,white=0.;vec3 tint=vec3(0.);"
"for(int i=0;i<ventCount;i++){if(building==emitter[i])continue;"
"vec3 ray=firePos[i].xyz-worldPos;"
"float reach=emitter[i]<=-2?2050.:emitter[i]<0?1060.:4200.;float f=max(0.,1.-dot(ray,ray)/(reach*reach));"
"float angle=abs(dot(normal,ray))*inversesqrt(max(1.,dot(ray,ray)));"
"float power=firePos[i].w*f*f*f*(.24+.76*angle);energy+=power;"
"tint+=power*(emitter[i]==-5?vec3(.57,.21,1.):emitter[i]==-4?vec3(.04,1.,.86):emitter[i]==-3?vec3(1.,.14,.02):vec3(1.,.32,.075));"
"if(emitter[i]==-2)white+=power*smoothstep(1.2,4.7,firePos[i].w);}"
"if(energy<=0.)return;"
"vec3 light=mix(tint/energy,vec3(1.,.79,.52),min(1.,white*.64));"
"if(paint.a>.01)paint.rgb+=light*min(.62,energy*.33)*(1.-paint.rgb);"
"else paint=vec4(light,min(.46,energy*.25));}";

static int render_hi(void)
{
    if(!hi_program){
        hi_program=program(hi_v,hi_f,0);
        if(!hi_program) return 0;
        glUseProgram(hi_program);
        sampler(hi_program,"packTex",8);sampler(hi_program,"pages",0);sampler(hi_program,"fade",1);
        glGenFramebuffers(1,&hi_fbo);
        glGenTextures(1,&hi_tex);glGenTextures(1,&paint_tex);
        glGenVertexArrays(1,&hi_vao);glBindVertexArray(hi_vao);
        glGenBuffers(1,&hi_buffer);glBindBuffer(GL_ARRAY_BUFFER,hi_buffer);
        glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);
        glEnableVertexAttribArray(4);
        glEnableVertexAttribArray(5);
        for(int i=0;i<2;i++){
            glEnableVertexAttribArray(10+i);
            glVertexAttribPointer(10+i,3,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),
                (void*)(offsetof(SampleVertex,partial)+3*i*sizeof(GLfloat)));
            glEnableVertexAttribArray(12+i);
            glVertexAttribPointer(12+i,3,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),
                (void*)(offsetof(SampleVertex,flames)+3*i*sizeof(GLfloat)));
        }
        glEnableVertexAttribArray(14);
        glVertexAttribPointer(14,3,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)offsetof(SampleVertex,floors));
        glEnableVertexAttribArray(9);
        glVertexAttribPointer(9,2,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)offsetof(SampleVertex,marks));
        glEnableVertexAttribArray(8);
        glVertexAttribPointer(8,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)offsetof(SampleVertex,world));
        glEnableVertexAttribArray(6);glEnableVertexAttribArray(7);
        glVertexAttribPointer(6,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)offsetof(SampleVertex,timing));
        glVertexAttribPointer(7,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)offsetof(SampleVertex,levels));
        glVertexAttribPointer(5,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)(16*sizeof(GLfloat)));
        glVertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)(12*sizeof(GLfloat)));
        glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)(9*sizeof(GLfloat)));
        glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)(6*sizeof(GLfloat)));
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),NULL);
        glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(SampleVertex),(void*)(2*sizeof(GLfloat)));
    }
    glBindFramebuffer(GL_FRAMEBUFFER,hi_fbo);
    if(hi_w!=tw || hi_h!=th){
        bind2(4,hi_tex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG8UI,2*tw,2*th,0,GL_RG_INTEGER,GL_UNSIGNED_BYTE,NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,hi_tex,0);
        if(material_count){
            bind2(9,paint_tex);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2*tw,2*th,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,paint_tex,0);
            const GLenum outputs[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2,outputs);
        }
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) return 0;
        hi_w=tw;hi_h=th;
        fprintf(stderr,"GL SSAA grid=2x2 geometry=%dx%d output=%dx%d\n",2*tw,2*th,tw,th);
    }
    glViewport(0,0,2*tw,2*th);
    const GLuint empty[4]={0};
    glClearBufferuiv(GL_COLOR,0,empty);
    if(material_count){const GLfloat blank[4]={0};glClearBufferfv(GL_COLOR,1,blank);}
    glUseProgram(hi_program);
    glUniform2f(glGetUniformLocation(hi_program,"size"),tw,th);
    glUniform1f(glGetUniformLocation(hi_program,"clockTime"),(render_anim_turn%65536)/256.f);
    glBindVertexArray(hi_vao);glBindBuffer(GL_ARRAY_BUFFER,hi_buffer);
    prepare_scars();
    glBufferData(GL_ARRAY_BUFFER,3*triangles*sizeof(SampleVertex),hi_vertices,GL_STREAM_DRAW);
    GLint countLoc=glGetUniformLocation(hi_program,"ventCount");
    // Controlled London fixture. Set the flash outside the selected wall,
    // midway along its lower floor, without editing a game object.
    if(flash_test && frames>=112 && frames<120 && !deposit_next){
        for(int i=0;i<triangles*3;i++){
            SampleVertex *sv=hi_vertices+i;
            if(sv->face!=65536+3125 || sv->world[3]!=75)continue;
            struct SingleObject *o=game_objects+game_object_faces4[3125].Object;
            PanelPoint mid={0};
            for(int j=0;j<4;j++){
                struct SinglePoint v=game_object_points[game_object_faces4[3125].PointNo[j]];
                mid.x+=(o->MapX+v.X)*.25f;mid.z+=(o->MapZ+v.Z)*.25f;
            }
            float dx=mid.x-(things[75].X>>8),dz=mid.z-(things[75].Z>>8);
            float scale=300.f/SDL_max(1.f,hypotf(dx,dz));
            int x=mid.x+dx*scale,z=mid.z+dz*scale;
            static const int weapon[]={WEP_EXPLMINE,WEP_FLAMER,WEP_QDEVASTATOR,WEP_ELEMINE};
            typed_pulse(BURST_FX,-6500,x,ground_height(x,z)+65,z,21,30,weapon_burst(weapon[flash_test-1]));
            break;
        }
    }
    // Q-Devastator calls bang_new4 with no owner. Match the actual beam
    // endpoint in the same animation turn, regardless of draw-list order.
    for(int i=0;i<64;i++){
        Pulse *e=pulses+i;
        if(!e->life || e->kind!=BURST_FX || e->profile || e->marked)continue;
        for(int j=0;j<32;j++){
            Trace *tr=trails+j;
            if(tr->style==ARC && tr->seen==e->birth && tr->to.x==e->x &&
               tr->to.z==e->z && tr->to.y==e->y){e->profile=PLASMA;break;}
        }
    }
    GLfloat positions[8][4];GLint owners[8];int count=0;
    for(int i=0;i<vent_count;i++){
        Vent v=vents[i];
        if(v.heat<=.002f)continue;
        float flash=v.blast>=0 && v.blast<1?(1-v.blast)*(1-v.blast):0;
        positions[count][0]=v.pos.x+v.nx*65;positions[count][1]=v.pos.y;
        positions[count][2]=v.pos.z+v.nz*65;
        positions[count][3]=v.heat*(.71f+.16f*sinf(v.age*.87f)+.09f*sinf(v.age*1.73f))+2.15f*flash;
        owners[count++]=v.owner;
    }
    // Short-range lights affect the source facade as well as nearby walls.
    // Evaluate at geometry time, before the particle pass for this frame.
    if(fx_active){
        for(int i=0;i<64 && count<8;i++){
            Pulse e=pulses[i];
            if((e.kind!=BURST_FX && e.kind!=DISCHARGE_FX) || !e.life || abs(e.x-engn_xc)>9500 || abs(e.z-engn_zc)>9500)continue;
            float age=(render_anim_turn-e.birth)/(float)e.life;
            if(age>=.83f)continue;
            positions[count][0]=e.x;positions[count][1]=e.y;positions[count][2]=e.z;
            positions[count][1]+=age*126.f;
            positions[count][3]=e.power*profile_energy(e.profile,age);
            owners[count++]=-2-e.profile;
        }
        if(env_on && env_tick && !in_network_game && pktrec_mode==PktR_NONE){
            int cx=engn_xc>>8,cz=engn_zc>>8;
            for(int z=SDL_max(1,cz-12);z<=SDL_min(126,cz+12) && count<8;z++)
            for(int x=SDL_max(1,cx-12);x<=SDL_min(126,cx+12) && count<8;x++){
                Uint32 birth=street[z*128+x].burst;
                if(!birth || env_tick-birth>=17)continue;
                int px=x*256+128,pz=z*256+128;
                positions[count][0]=px;positions[count][1]=ground_height(px,pz)+80;
                positions[count][2]=pz;positions[count][3]=blast_light((env_tick-birth)/20.f);
                owners[count++]=-2;
            }
        }
        find_floor_fires();
        for(int i=0;i<floor_fire_count && count<8;i++){
            FloorFire f=floor_fires[i];
            positions[count][0]=f.pos.x;positions[count][1]=f.pos.y+45;positions[count][2]=f.pos.z;
            positions[count][3]=f.heat*(.54f+.12f*sinf(f.age*1.7f));
            owners[count++]=-1;
        }
    }
    // Hidden test: compare the same material attachment with and without
    // energy on other buildings. The source building is excluded in GLSL.
    size_t bytes=(size_t)tw*th*16;
    // At 540p the simulation sometimes reuses a geometry pass across frames.
    static int sampled;
    int measure=flash_test?112:180;
    if(frames<measure)sampled=0;
    Uint8 *old=(room_test || flash_test) && count && frames>=measure && !sampled?malloc(bytes):NULL;
    Uint8 *now=old?malloc(bytes):NULL;
    if(now){
        glUniform1i(countLoc,0);
        glDrawArrays(GL_TRIANGLES,0,3*triangles);
        glReadBuffer(GL_COLOR_ATTACHMENT1);
        glReadPixels(0,0,2*tw,2*th,GL_RGBA,GL_UNSIGNED_BYTE,old);
    }
    glUniform1i(countLoc,count);
    if(count){
        glUniform4fv(glGetUniformLocation(hi_program,"firePos[0]"),count,positions[0]);
        glUniform1iv(glGetUniformLocation(hi_program,"emitter[0]"),count,owners);
    }
    glDrawArrays(GL_TRIANGLES,0,3*triangles);
    if(now){
        glReadPixels(0,0,2*tw,2*th,GL_RGBA,GL_UNSIGNED_BYTE,now);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        sampled=1;
        unsigned changed=0;
        for(size_t j=0;j<bytes;j+=4)changed+=memcmp(old+j,now+j,4)!=0;
        fprintf(stderr,"GL fire spill frame=%d lights=%d samples=%u\n",frames,count,changed);
    }
    free(old);free(now);
    return glGetError()==GL_NO_ERROR;
}

// Detect software overdraw before the optional CPU detail filter. A separate
// one-bit mask keeps the supersampled background behind sprites and effects.
static void mark_visible(void)
{
    if(!hi_ready || tw!=lbDisplay.PhysicalScreenWidth || th!=lbDisplay.PhysicalScreenHeight ||
       vec_screen!=lbDisplay.WScreen || vec_screen_width!=lbDisplay.GraphicsScreenWidth){
        hi_ready=0;return;
    }
    int stride=(tw+7)/8;
    memset(visible,0,stride*th);
    for(int y=0;y<th;y++){
        const Uint8 *src=vec_screen+y*vec_screen_width;
        const Uint8 *p=pixels+3*y*tw;
        Uint8 *row=visible+y*stride;
        for(int x=0;x<tw;x++,p+=3){
            if((p[1]|p[2]) && p[0]==src[x]) row[x/8]|=1u<<(x&7);
            int i=y*tw+x;
            if(lighting && shadow_mask[i]){
                if((p[1]|p[2]) && shadow_index[i]==src[x] && src[x]!=p[0]){
                    if(shadow_mask[i]==1){
                        row[x/8]|=1u<<(x&7);shadow_mask[i]=0;
                    }else shadow_pixels++;
                }
                else shadow_mask[i]=0;
            }
        }
    }
    bind2(5,visible_tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,stride,th,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,visible);
    bind2(6,target);
}
