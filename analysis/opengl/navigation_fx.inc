// SPDX-License-Identifier: GPL-2.0-or-later
// A paired sole and heel, loose grit and a brief puff at the outside edge.
// Positions and orientation stay fixed in the world while the camera turns.
typedef struct {PanelPoint p;float ux,uz;Uint32 stamp;unsigned seed;int weather;} Footfall;
static Footfall tracks[64];
static unsigned shoe_cursor;
static void route_foot(NavPoint pos,float ux,float uz,int y,int side,unsigned seed){
    if(!fx_active)return;
    PanelPoint p={pos.x-side*17*uz,y+3,pos.z+side*17*ux};
    tracks[shoe_cursor++%64]=(Footfall){p,ux,uz,render_anim_turn,seed,visual_weather()};
}
// Ground contacts on manual movement. Route-driven strides already emit tracks.
typedef struct {int uid,side;float travel;} WeatherStep;
static WeatherStep weather_steps[THINGS_LIMIT];
static void weather_stride(struct Thing *t,float x,float z){
    int id=t->ThingOffset;
    if(!fx_active || powered(career_slot(t),MOTOR,3) || id<=0 || id>=THINGS_LIMIT || stepped[id]==env_tick)return;
    WeatherStep *step=weather_steps+id;
    float dx=t->X/256.f-x,dz=t->Z/256.f-z,d=hypotf(dx,dz);
    if(step->uid!=t->U.UPerson.UniqueID || d>=192)
        *step=(WeatherStep){.uid=t->U.UPerson.UniqueID};
    if(d<=0 || d>=192)return;
    // Place contacts along the actual segment, including both steps of
    // a fast move. Keep the fractional distance for the next turn.
    float ux=dx/d,uz=dz/d;
    for(float offset=96.f-step->travel;offset<=d;offset+=96.f){
        step->side^=1;
        route_foot((NavPoint){x+ux*offset,z+uz*offset},ux,uz,t->Y>>5,
            step->side?1:-1,env_tick+id+step->side*97u);
    }
    step->travel=fmodf(step->travel+d,96.f);
}
static float track_strength(int weather,float age){
    float life=weather==MWeathr_Snowy?48.f:24.f;
    return SDL_max(0.f,1.f-age/life);
}
// Project a circular wave on the horizontal road plane. Rotate its local
// basis so the first vector is horizontal, independent of walking direction.
typedef struct {float width,shear,height;} RippleAxes;
static RippleAxes ripple_axes(float xx,float xy,float zx,float zy,float age){
    float span=hypotf(xx,zx);
    if(span<1.f)return (RippleAxes){0};
    float expansion=SDL_max(2.5f,span*(13.f/64.f))*(1+3*age);
    float ratio=expansion/(span*span);
    return (RippleAxes){expansion,(xx*xy+zx*zy)*ratio,
        SDL_max(1.f,fabsf(xx*zy-zx*xy)*ratio)};
}
static void draw_tracks(void){
    // The port can reuse a previous scene on a display frame. Seed the
    // short trail over a window, independently of the precise redraw turn.
    if(weather_test && ((frames>=116 && frames<=120) || (frames>=176 && frames<=180)) && arc_person(0)){
        struct Thing *agent=arc_person(0);
        NavPoint pos={agent->X/256.f,agent->Z/256.f};
        // Snow includes a compressed print older than the dry lifetime.
        for(int i=1;i<=3;i++){
            pos.x-=96;
            route_foot(pos,1,0,agent->Y>>5,i&1?1:-1,120+i);
            tracks[(shoe_cursor-1)%64].stamp-=(frames>=176 && i==3?28:i)*256;
        }
    }
    if(!shoe_cursor)return;
    int snow_prints=0,settled=0;
    for(int i=0;i<64 && fx_count<750;i++){
        Footfall f=tracks[i];
        if(!f.stamp)continue;
        float age=(render_anim_turn-f.stamp)/256.f;
        float fade=track_strength(f.weather,age);
        if(fade<=0 || fabsf(f.p.x-engn_xc)>7500 || fabsf(f.p.z-engn_zc)>7500)continue;
        struct ShEnginePoint p=project_piece(f.p);
        if(p.X<0 || p.Y<0 || p.X>=hi_w || p.Y>=hi_h)continue;
        PanelPoint toe={f.p.x+13*f.ux,f.p.y,f.p.z+13*f.uz};
        struct ShEnginePoint q=project_piece(toe);
        float angle=atan2f(q.Y-p.Y,q.X-p.X),scale=SDL_max(1.f,hypotf(q.X-p.X,q.Y-p.Y));

        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        if(f.weather==MWeathr_Snowy){
            // A raised lip catches light around the recessed heel and toe.
            float rim=SDL_max(.75f,scale*.26f);
            mote(p.X,p.Y,.48f*scale+rim,.42f*scale+rim,3,angle,0,0xc0d9ed,fade*.56f);
            mote(q.X,q.Y,.83f*scale+rim,.49f*scale+rim,3,angle,0,0xd4e7fa,fade*.62f);
            snow_prints++;settled+=age>=24;
        }
        mote(p.X,p.Y,.48f*scale,.42f*scale,3,angle,0,0x211d27,fade*.56f);
        mote(q.X,q.Y,.83f*scale,.49f*scale,3,angle,0,0x302933,fade*.48f);
        if(age>=7)continue;
        float u=age/7;
        int weather=f.weather,wet=weather==MWeathr_Rainy;
        if(wet){
            PanelPoint east=f.p,south=f.p;
            east.x+=64;south.z+=64;
            struct ShEnginePoint ex=project_piece(east),sz=project_piece(south);
            RippleAxes wave=ripple_axes(ex.X-p.X,ex.Y-p.Y,sz.X-p.X,sz.Y-p.Y,u);
            if(wave.width>0)
                optic(RIPPLE,p.X,p.Y,wave.width,0,wave.shear,wave.height,0xaccfec,.75f*(1-u),-1);
        }
        for(int j=0;j<4;j++){
            unsigned s=mix_citizen(f.seed+19*j);
            float drift=(((s>>8)&255)-127.f)*.23f;
            float d=-(18+(s&31))*u;
            PanelPoint g={f.p.x+f.ux*d-f.uz*drift*u,f.p.y+u*(1-u)*(24+(s>>27)),
                          f.p.z+f.uz*d+f.ux*drift*u};
            struct ShEnginePoint v=project_piece(g);
            float w=SDL_max(1.f,scale*.32f);
            mote(v.X,v.Y,w*1.3f,w,3,angle+6*u,s%11,wet?0x93c5e1:weather==MWeathr_Snowy?0xe1ecfc:j&1?0xc1aa83:0x564738,1-u);
        }
    }
    if(weather_test && frames>=176 && frames<=180)
        fprintf(stderr,"GL snow tracks=%d settled=%d frame=%d\n",snow_prints,settled,frames);
    fx_depth=0;
}
static void clear_tracks(void){memset(weather_steps,0,sizeof weather_steps);memset(tracks,0,sizeof tracks);shoe_cursor=0;}
