// SPDX-License-Identifier: GPL-2.0-or-later
// Relative face numbers remain stable when object slots change across levels.
enum {PAINT=1,GLASS,HEADLIGHT,TAIL,TYRE,BEACON,DECAL,GRILLE};
typedef struct {Uint8 kind,wear,view,side;} Finish;
static Finish trim3[65536],trim4[65536],current_trim;
static int coachwork,car_count,preview_damage=-1;
static unsigned car_stats[9],car_damaged;
static void effect_vehicle(struct Thing *,int);
static int vehicle_wear(struct Thing *t){
    int max=t->U.UVehicle.MaxHealth;
    if(preview_damage>=0 && getenv("SWFX_SPRITE_VIEW") &&
        t->ThingOffset==atoi(getenv("SWFX_SPRITE_VIEW")))return preview_damage;
    if(t->Flag&TngF_Destroyed)return 255;
    return max?255-255*SDL_clamp((int)t->Health,0,max)/max:0;
}
static void car_finish(struct SingleObject *o,struct Thing *t){
    if(!coachwork || t->SubType!=40)return;
    const int damage=vehicle_wear(t);
    if(trace_actors)fprintf(stderr,"car id=%d health=%d max=%d wear=%d mesh=%u/%u/%d\n",
        t->ThingOffset,t->Health,t->U.UVehicle.MaxHealth,damage,o->NumbFaces,o->NumbFaces4,o->EndPoint-o->StartPoint);
    effect_vehicle(t,damage);
    int tri=o->NumbFaces,quad=o->NumbFaces4,span=o->EndPoint-o->StartPoint;
    int ambulance=tri==14 && quad==40 && span==52;
    int coupe=tri==38 && quad==27 && span==48;
    int van=tri==10 && quad==37 && span==44;
    int rescue=tri==14 && quad==41 && span==70;
    int cab=tri==8 && quad==40 && span==54;
    int view=((engn_cam_yaw>>8)+(t->U.UVehicle.AngleY>>3)+(t->X>>13)+(t->Z>>14))&255;
    for(int n=3;n<=4;n++){
        int base=n==3?o->StartFace:o->StartFace4, count=n==3?tri:quad;
        if(base+count>65536)continue;
        for(int k=0;k<count;k++){
            int i=base+k,kind=PAINT,side=0;
            if(n==4){
                if(ambulance){
                    if(k==4 || k==6 || k==8 || k==14 || k==16 || k==18 || k==26 || k==27)kind=GLASS;
                    if(k==1 || k==20 || k==28 || k==35)kind=BEACON;
                    if(k>=29 && k<=34)kind=HEADLIGHT;
                    if(k==15 || k==21)kind=DECAL;
                }else if(coupe){
                    if(k<=2 || k==14)kind=GLASS;
                    if(k==7)kind=HEADLIGHT;
                    if(k==15)kind=TAIL;
                    if(k==6)kind=GRILLE;
                }else if(van){
                    if(k==13 || k==14 || k==17)kind=GLASS;
                    if(k==2 || k==26)kind=DECAL;
                    if(k==11)kind=HEADLIGHT;
                }else if(rescue){
                    if(k==14)kind=GLASS;
                    if(k>=33)kind=BEACON;
                    if(k==3 || k==10 || k==11 || k==12){kind=TYRE;side=k==3 || k==11?2:1;}
                }else if(cab){
                    if(k==1 || k==4 || k==7 || k==14 || k==15 || k==20 || k==22 || k==25)kind=GLASS;
                    if(k==26 || k==27)kind=HEADLIGHT;
                    if(k==28 || k==29)kind=TAIL;
                    if(k==3 || k==9 || k==18)kind=DECAL;
                }
            }else{
                if(ambulance && (k==1 || k==4))kind=GLASS;
                if(coupe && (k==1 || k==3))kind=GLASS;
                if(rescue && k>=6)kind=BEACON;
            }
            Finish f={kind+16*((k+3*t->ThingOffset)&15),damage,2+view*253/255,side};
            (n==3?trim3:trim4)[i]=f;
        }
    }
}
static const char *car_shader=
"float vhash(vec2 p){vec3 z=fract(p.xyx*vec3(.1031,.103,.0973));z+=dot(z,z.yzx+33.33);return fract((z.x+z.y)*z.z);}"
"float patina(vec2 p){vec2 b=floor(p),f=smoothstep(vec2(0),vec2(1),fract(p));"
"return mix(mix(vhash(b),vhash(b+vec2(1,0)),f.x),mix(vhash(b+vec2(0,1)),vhash(b+1.),f.x),f.y);}"
"vec3 carPaint(vec3 src,vec2 uv,uvec4 m,vec3 pal){"
"int kind=int(m.r&15u);float seed=float(m.r>>4u),wear=float(m.g)/255.;"
"vec2 st=uv-.5;float rim=.5-max(abs(st.x),abs(st.y));"
"float line=smoothstep(.0,.037,rim);float v=float(m.a-2u)*.024835;"
"float sweep=st.x*.81+st.y*.46+.4*sin(v);"
"float streak=exp(-pow(abs(12.*sweep),2.));"
"vec3 cool=vec3(.44,.77,1.);vec3 c=src;"
"if(kind==2){"
"float pane=smoothstep(.022,.05,rim);"
"vec3 window=mix(vec3(.033,.077,.124),vec3(.19,.36,.46),uv.y);"
"float horizon=smoothstep(.1,.14,st.y+sin(st.x*14.+v)*.04);"
"window+=cool*(.21*streak+.1*horizon+.11*exp(-abs(sweep+.12)*75.));"
"c=mix(vec3(.038,.05,.066)*pal,window*pal+src*.27,pane);"
"c+=cool*.30*exp(-abs(rim-.04)*105.)*pal;"
"}else if(kind==3 || kind==4 || kind==6){"
"vec3 hue=kind==4?vec3(1.,.092,.018):kind==6?vec3(.33,.56,1.):vec3(.78,.93,1.);"
"float ribs=.82+.18*cos(uv.x*38.);float lens=line*smoothstep(.0,.15,rim);"
"c=mix(src*.42,hue*pal*(ribs+.54*exp(-st.y*st.y*30.)),lens);"
"if(kind==3)c=mix(c,src,.24);"
"}else if(kind==5){"
"float r=length(st)*2.;float a=atan(st.y,st.x);"
"float spokes=smoothstep(.3,.67,cos(7.*a));"
"vec3 rubber=vec3(.045,.054,.072)+.018*cos(a*32.)+vec3(.14)*exp(-abs(r-.78)*39.);"
"vec3 hub=mix(vec3(.09),vec3(.43,.5,.56),spokes)+.26*exp(-abs(r-.5)*35.);"
"if(r<.18)hub=vec3(.75,.79,.81);"
"c=mix(src,mix(hub,rubber,smoothstep(.51,.57,r))*pal,1.-smoothstep(.93,1.,r));"
"}else if(kind!=7){"
"c=src*(.72+.31*line)+cool*pal*(.044+.117*streak+.13*exp(-abs(rim-.042)*95.));"
"if(kind==8 && abs(st.x)<.22 && abs(st.y)<.29)c*=.53+.32*cos(uv.y*60.);"
"}"
"if(wear>.001){"
"vec2 p=uv+vec2(seed,seed*.39);float grit=patina(p*33.);"
"float heat=patina(p*3.1)*.68+patina(p*9.)*.22+grit*.10;"
"float scar=smoothstep(.9-wear*.7,.95-wear*.7,heat);"
"vec2 d=st+.24*sin(seed*vec2(41.,73.));"
"float radius=length(d);float dent=exp(-radius*radius*22.);"
"c*=1.-wear*dent*(.44+.36*sin(radius*27.+d.y*12.));"
"if(kind==2){float a=atan(d.y,d.x);float crack=abs(sin(a*5.+.6*grit+.4*sin(radius*43.)));"
"c=mix(c,vec3(.67,.84,.91)*pal,.78*(1.-smoothstep(.025,.15,crack))*smoothstep(radius,radius+.12,wear*.87));}"
"else{float scratch=abs(fract(p.y*11.+p.x*4.+.08*grit)-.5);"
"c=mix(c,vec3(.64,.62,.56)*pal,scar*(1.-smoothstep(.005,.042,scratch))*.8);}"
"c=mix(c,vec3(.075,.055,.05)*pal,scar*wear*.86);"
"if(kind==3 || kind==4 || kind==6)c*=1.-smoothstep(.32,.85,wear)*step(.36,fract(seed*.37));"
"}return clamp(c,0.,1.);}";
