// SPDX-License-Identifier: GPL-2.0-or-later
// A paired sole and heel, loose grit and a brief puff at the outside edge.
// Positions and orientation stay fixed in the world while the camera turns.
typedef struct {PanelPoint p,toe;float ux,uz;Uint32 stamp;unsigned seed;int weather;unsigned wind_tick;int rise_x,rise_z;} Footfall;
// Sample a 64-unit span around the heel once, not on every draw.
// Reject a discontinuity on either side rather than tilting across a ledge.
static int road_rise(PanelPoint p,int dx,int dz){
    int lo=ground_height(p.x-dx,p.z-dz),hi=ground_height(p.x+dx,p.z+dz);
    int centre=(int)p.y-3;
    return abs(lo-centre)<=32 && abs(hi-centre)<=32?hi-lo:0;
}
static Footfall tracks[64];
static unsigned shoe_cursor;
static void route_foot(NavPoint pos,float ux,float uz,int y,int side,unsigned seed){
    if(!fx_active)return;
    // Sample both contacts once. Do not stretch a sole across a ledge or
    // snap an elevated walker to the road underneath.
    PanelPoint p={pos.x-side*17*uz,y+3,pos.z+side*17*ux};
    PanelPoint toe={p.x+13*ux,p.y,p.z+13*uz};
    int heel_y=ground_height(p.x,p.z),toe_y=ground_height(toe.x,toe.z);
    if(abs(heel_y-y)<=52){
        p.y=heel_y+3;
        toe.y=abs(toe_y-heel_y)<=13?toe_y+3:p.y;
    }
    Footfall *f=&tracks[shoe_cursor++%64];
    *f=(Footfall){.p=p,.toe=toe,.ux=ux,.uz=uz,.stamp=render_anim_turn,.seed=seed,
        .weather=visual_weather(),.wind_tick=env_on && env_tick?env_tick:render_anim_turn/256};
    if(f->weather==MWeathr_Rainy && abs(heel_y-y)<=52){
        f->rise_x=road_rise(p,32,0);
        f->rise_z=road_rise(p,0,32);
    }
}
// Accumulate the displacement accepted by the collision solver for both control modes.
typedef struct {int uid,side;float travel;} WeatherStep;
static WeatherStep weather_steps[THINGS_LIMIT];
static void weather_stride(struct Thing *t,float x,float z){
    int id=t->ThingOffset;
    if(!fx_active || powered(career_slot(t),MOTOR,3) || id<=0 || id>=THINGS_LIMIT)return;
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
// Project a circular wave on the local road plane. Rotate its local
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
// The forefoot meets the water after the heel. Reuse the local road
// projection so zoom and camera tilt affect both rings identically.
static float toe_ripple(float age,RippleAxes heel,RippleAxes *toe){
    if(age<=1.5f || age>=7.f || heel.width<=0)return 0;
    float phase=(age-1.5f)/5.5f;
    float ratio=(.65f+2.35f*phase)/(1+3*age/7.f);
    *toe=(RippleAxes){heel.width*ratio,heel.shear*ratio,SDL_max(1.f,heel.height*ratio)};
    return .52f*SDL_min(1.f,phase*5)*(1-phase);
}
// The vertical arc is H*u*(1-u). Scale flight time with sqrt(H) so
// low and high droplets have the same downward acceleration.
static float splash_height(unsigned seed){return 24.f+(seed>>27);}
static float splash_duration(unsigned seed){return 7.f*sqrtf(splash_height(seed)/55.f);}
// Loose powder loses its initial momentum while the crosswind takes over.
static PanelPoint step_particle(Footfall f,unsigned seed,float u,PanelPoint wind){
    int snow=f.weather==MWeathr_Snowy;
    float travel=snow?u*(1-.5f*u):u;
    float drift=(((seed>>8)&255)-127.f)*.23f*travel;
    float d=-(18.f+(seed&31))*travel;
    float carry=snow?(32+((seed>>16)&31))*u*u:0;
    float rise=u*(1-u)*splash_height(seed)*(snow?1.6f:1.f);
    float dx=f.ux*d-f.uz*drift+wind.x*carry,dz=f.uz*d+f.ux*drift+wind.z*carry;
    // Keep the splash arc above the same local plane as the heel ripple.
    if(f.weather==MWeathr_Rainy)rise+=(dx*f.rise_x+dz*f.rise_z)/64.f;
    return (PanelPoint){f.p.x+dx,f.p.y+rise,f.p.z+dz};
}
static float splash_length(float width,float dx,float dy){
    return width+SDL_min(width*1.5f,.5f*hypotf(dx,dy));
}
// One landing ring per shoe keeps the three rings within 192 instances.
static unsigned highest_drop(unsigned seed){
    unsigned best=mix_citizen(seed);
    for(int j=1;j<4;j++){
        unsigned drop=mix_citizen(seed+19*j);
        if(splash_height(drop)>splash_height(best))best=drop;
    }
    return best;
}
static float landing_ripple(float elapsed,RippleAxes base,RippleAxes *out){
    if(elapsed<0 || elapsed>=4 || base.width<=0)return 0;
    float phase=elapsed*.25f,ratio=.4f+1.1f*phase;
    *out=(RippleAxes){base.width*ratio,base.shear*ratio,SDL_max(1.f,base.height*ratio)};
    return .44f*(1-phase);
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
            tracks[(shoe_cursor-1)%64].stamp-=(i==3?(frames>=176?28:8):i)*256;
        }
    }
    if(!shoe_cursor)return;
    int snow_prints=0,settled=0,landings=0;
    for(int i=0;i<64 && fx_count<750;i++){
        Footfall f=tracks[i];
        if(!f.stamp)continue;
        float age=(render_anim_turn-f.stamp)/256.f;
        float fade=track_strength(f.weather,age);
        if(fade<=0 || fabsf(f.p.x-engn_xc)>7500 || fabsf(f.p.z-engn_zc)>7500)continue;
        struct ShEnginePoint p=project_piece(f.p);
        if(p.X<0 || p.Y<0 || p.X>=hi_w || p.Y>=hi_h)continue;
        struct ShEnginePoint q=project_piece(f.toe);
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
        float duration=f.weather==MWeathr_Snowy?10.f:7.f;
        int weather=f.weather,wet=weather==MWeathr_Rainy;
        if(age>=duration+(wet?4.f:0.f))continue;
        float u=age/duration;
        if(wet){
            PanelPoint east=f.p,south=f.p;
            east.x+=64;east.y+=f.rise_x;
            south.z+=64;south.y+=f.rise_z;
            struct ShEnginePoint ex=project_piece(east),sz=project_piece(south);
            RippleAxes wave=ripple_axes(ex.X-p.X,ex.Y-p.Y,sz.X-p.X,sz.Y-p.Y,u);
            if(u<1 && wave.width>0)
                optic(RIPPLE,p.X,p.Y,wave.width,0,wave.shear,wave.height,0xaccfec,.75f*(1-u),-1);
            RippleAxes front;
            float opacity=toe_ripple(age,wave,&front);
            if(opacity>0)
                optic(RIPPLE,q.X,q.Y,front.width,0,front.shear,front.height,0xaccfec,opacity,-1);
            if(age>=4.5f){
                unsigned seed=highest_drop(f.seed);
                RippleAxes base=ripple_axes(ex.X-p.X,ex.Y-p.Y,sz.X-p.X,sz.Y-p.Y,0),ring;
                float alpha=landing_ripple(age-splash_duration(seed),base,&ring);
                if(alpha>0){
                    PanelPoint hit=step_particle(f,seed,1,(PanelPoint){0});
                    struct ShEnginePoint centre=project_piece(hit);
                    int before=optical_count[RIPPLE];
                    optic(RIPPLE,centre.X,centre.Y,ring.width,0,ring.shear,ring.height,0xaccfec,alpha,-1);
                    landings+=optical_count[RIPPLE]-before;
                }
            }
        }
        if(age>=duration)continue;
        PanelPoint wind=weather==MWeathr_Snowy?wind_heading(f.wind_tick):(PanelPoint){0};
        for(int j=0;j<4;j++){
            unsigned s=mix_citizen(f.seed+19*j);
            float flight=wet?splash_duration(s):duration;
            if(age>=flight)continue;
            float phase=age/flight;
            PanelPoint g=step_particle(f,s,phase,wind);
            struct ShEnginePoint v=project_piece(g);
            float w=SDL_max(1.f,scale*.32f);
            if(wet){
                // One simulation step of projected travel, independent of render cadence.
                float start=SDL_clamp(phase-.5f/flight,0.f,1.f-1.f/flight);
                struct ShEnginePoint from=project_piece(step_particle(f,s,start,wind));
                struct ShEnginePoint to=project_piece(step_particle(f,s,start+1.f/flight,wind));
                float dx=to.X-from.X,dy=to.Y-from.Y;
                mote(v.X,v.Y,splash_length(w,dx,dy),w,3,dx||dy?atan2f(dy,dx):0,s%11,0x93c5e1,1-phase);
            }else mote(v.X,v.Y,w*1.3f,w,3,angle+6*u,s%11,weather==MWeathr_Snowy?0xe1ecfc:j&1?0xc1aa83:0x564738,1-u);
        }
    }
    if(weather_test && frames>=116 && frames<=120)
        fprintf(stderr,"GL rain landings=%d frame=%d\n",landings,frames);
    if(weather_test && frames>=176 && frames<=180)
        fprintf(stderr,"GL snow tracks=%d settled=%d frame=%d\n",snow_prints,settled,frames);
    fx_depth=0;
}
static void clear_tracks(void){memset(weather_steps,0,sizeof weather_steps);memset(tracks,0,sizeof tracks);shoe_cursor=0;}
