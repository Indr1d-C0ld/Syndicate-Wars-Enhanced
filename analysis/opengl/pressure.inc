// SPDX-License-Identifier: GPL-2.0-or-later
// One snapshot per observed explosion. Angular samples stop at static
// collision edges. Face reactions additionally check the exact ray.
enum { FRONT_RAYS=40, FRONT_LIMIT=16 };
typedef struct {
    PanelPoint site;
    Uint32 birth,seed;
    int profile,depth;
    float power,radius,speed,reach[FRONT_RAYS];
} Front;
static Front fronts[FRONT_LIMIT];
static unsigned front_cursor;
static int pressure_test,front_active;
static unsigned pressure_panes;
static struct {int arcs,hot,blocked,glass,signs,dust;float bend,peak;} pressure_stats;
static Front front_profile(Pulse e,float power){
    static const float radius[]={960,730,1110,840},speed[]={121,88,158,142};
    return (Front){.site={e.x,e.y,e.z},.birth=e.birth,.seed=e.seed,.profile=e.profile,
        .depth=e.depth,.power=power,.speed=speed[e.profile],.radius=radius[e.profile]*sqrtf(power)};
}
static float front_load(const Front *f,float distance){
    static const float force[]={1,.66f,1.22f,.43f};
    float u=SDL_max(0.f,1-distance/f->radius);
    return f->power*force[f->profile]*u*u;
}
#include "pressure_volume.inc"
static void launch_front(Pulse e,float power){
    Front *f=fronts+front_cursor++%FRONT_LIMIT;
    *f=front_profile(e,power);
    if(pressure_test && e.depth)fprintf(stderr,"GL secondary frame=%d depth=%d\n",frames,e.depth);
    trace_front(f,-1);
}
static void scan_fronts(void){
    pressure_stats=(typeof(pressure_stats)){0};
    front_active=0;
    for(int i=0;i<FRONT_LIMIT;i++){
        Front *f=fronts+i;
        if(!f->radius)continue;
        if(render_anim_turn-f->birth>40*256){f->radius=0;continue;}
        front_active++;
    }
}
static void draw_fronts(void){
    static const int tint[]={0xffd898,0xff842d,0x68fff4,0xca94ff};
    if(!front_active)return;
    for(int i=0;i<FRONT_LIMIT && fx_count<802;i++){
        Front *f=fronts+(front_cursor-1-i)%FRONT_LIMIT;
        if(!f->radius)continue;
        float age=(render_anim_turn-f->birth)/256.f,dist=age*f->speed;
        int rgb=tint[f->profile];
        pressure_volume(f,age,rgb,0);
        for(int k=0;k<FRONT_RAYS && fx_count<820;k++){
            float a=k*6.2831853f/FRONT_RAYS;
            float dx=cosf(a),dz=sinf(a);
            unsigned h=mix_citizen(f->seed+83*k);
            if(f->reach[k]<f->radius)pressure_stats.blocked++;
            // Never join the front across an occluded sector.
            if(dist>5 && dist<f->reach[k] && dist<f->reach[(k+1)%FRONT_RAYS]){
                float b=a+6.2831853f/FRONT_RAYS;
                PanelPoint p={f->site.x+dx*dist,f->site.y,f->site.z+dz*dist};
                PanelPoint q={f->site.x+cosf(b)*dist,f->site.y,f->site.z+sinf(b)*dist};
                struct ShEnginePoint u=project_piece(p),v=project_piece(q);
                float x=v.X-u.X,y=v.Y-u.Y,length=hypotf(x,y);
                float fade=1-dist/f->radius;
                fx_depth=SDL_clamp(128+u.Depth/48-1,2,254);
                int prior=fx_count;
                mote(.5f*(u.X+v.X),.5f*(u.Y+v.Y),.5f*length+1,overall_scale*.006f,12,atan2f(y,x),0,rgb,fade*.9f);
                pressure_stats.arcs+=fx_count>prior;
            }
            // A delayed skirt of dust trails the wave at street level.
            // Use the spherical arrival distance, including source elevation.
            if(!(k%2) && f->profile!=ELECTRIC && age<24 && fx_count<735){
                float reach=SDL_min(f->reach[k],f->radius*(.54f+.038f*(h>>29)));
                float x=f->site.x+dx*reach,z=f->site.z+dz*reach;
                float floor=ground_height(x,z);
                float distance=hypotf(reach,floor-f->site.y);
                float t=(age-distance/f->speed)/14.f;
                if(reach>65 && distance<f->radius && t>0 && t<1){
                    float r=overall_scale*(.034f+.083f*t)*sqrtf(f->power);
                    float r0=reach*(.8f+.2f*t);
                    struct ShEnginePoint v=project_piece((PanelPoint){
                        f->site.x+dx*r0,floor+8+55*t,f->site.z+dz*r0});
                    fx_depth=SDL_clamp(128+v.Depth/48-2,2,254);
                    int n=fx_count;
                    mote(v.X,v.Y,r,r*(.31f+.3f*t),22,0,h%51+t*2,
                         f->profile==INCENDIARY?0xc38f67:0xc2b6a4,
                         .54f*(1-t)*SDL_min(1.f,t*7));
                    pressure_stats.dust+=fx_count>n;
                }
            }
            if(k%2 || age<.5f || f->profile==ELECTRIC)continue;
            float t=(age-.5f)/(13+(h&15));
            if(t>=1)continue;
            float run=SDL_min(f->reach[k],f->radius*(.37f+.069f*(h>>29)));
            float x=f->site.x+dx*run*t,z=f->site.z+dz*run*t;
            float ground=ground_height(x,z);
            float y=f->site.y+(ground-f->site.y)*t*t+4*t*(1-t)*(72+(h>>24))*f->power;
            if(y<ground)continue;
            struct ShEnginePoint p=project_piece((PanelPoint){x,y,z});
            fx_depth=SDL_clamp(128+p.Depth/48-1,2,254);
            float size=overall_scale*(.0028f+.001f*(h>>30))*sqrtf(f->power);
            float hot=(1-t)*(1-t);
            int before=fx_count;
            mote(p.X,p.Y,size*3,size*3,1,0,0,rgb,.83f*hot);
            mote(p.X,p.Y,size,size*.6f,3,h%57+t*14,0,t<.36f?0xfff1bf:t<.73f?rgb:0x694039,1-t*t);
            pressure_stats.hot+=fx_count>before;
        }
    }
    fx_depth=0;
}

// Resolve the impulse once per actor and wave. Walking out of the radius
// or rotating the camera during recovery must not restart the gesture.
typedef struct {Uint32 stamp;int uid,side,strong;} Brace;
static Brace braces[THINGS_LIMIT];
static int brace_pose(const struct Thing *t,int civil,int angle,int weapon){
    int id=t->ThingOffset;
    if(!fx_active || !citizen_vga || id<=0 || id>=THINGS_LIMIT || angle>7 ||
       t->Health<=0 || (t->Flag&(TngF_InVehicle|TngF_Destroyed)))return -1;
    PanelPoint p={t->X>>8,(t->Y>>5)+70,t->Z>>8};
    if(brace_test==1+civil && (!civil || id==632) && frames>=96 && !brace_fixture){
        brace_fixture=1;
        launch_front((Pulse){.x=p.x-60,.y=p.y,.z=p.z-40,.birth=render_anim_turn,.seed=531},1);
    }
    Brace *b=braces+id;
    int uid=t->U.UPerson.UniqueID;
    if(b->uid!=uid)*b=(Brace){.uid=uid};
    for(int j=0;j<FRONT_LIMIT && (front_active || brace_test);j++){
        Front *f=fronts+j;
        if(!f->radius)continue;
        float x=p.x-f->site.x,z=p.z-f->site.z,y=p.y-f->site.y;
        float d=sqrtf(x*x+y*y+z*z),load=front_load(f,d);
        if(load<(civil?.072f:.13f))continue;
        Uint32 at=f->birth+lrintf(256*d/f->speed);
        if(render_anim_turn-at>=3*256 || (b->stamp && (Sint32)(at-b->stamp)<4*256))continue;
        if(sweep_piece(f->site,x,z,0,0,-1)<1)continue;
        float a=t->U.UPerson.Angle*.7853981634f;
        *b=(Brace){at,uid,x*cosf(a)-z*sinf(a)>0?1:-1,load>.29f};
    }
    if(!b->stamp)return -1;
    Uint32 dt=render_anim_turn-b->stamp;
    int pose=-1;
    if(civil && dt<16*256){
        // Stagger the start and release slightly by individual.
        int tick=(int)dt-32*(uid&7);
        if(tick>=0 && tick<14*256){
            float q=SDL_min(1.f,tick/768.f)*SDL_min(1.f,(14*256-tick)/2048.f);
            int bend=lrintf((b->strong?8:5)*q*q*(3-2*q));
            if(bend)pose=6+bend+8*(b->side>0);
        }
    }else if(!civil && dt<6*256){
        int model=held_model(weapon);
        if(step_on && !model && b->strong)
            pose=BRACE_FIRST+48*(b->side>0)+8*(dt/256)+angle;
        else if(step_on && model && b->strong)
            pose=handle_pose(model,20+6*(b->side>0)+dt/256,angle);
        else pose=reaction_pose(model,angle,dt/256,b->strong?10:3,2,b->side);
    }
    if(brace_test && pose>=0)fprintf(stderr,"GL brace frame=%d civil=%d id=%d age=%u pose=%d side=%d x=%d y=%d h=%d\n",
        frames,civil,id,dt,pose,b->side,bx,by,bh);
    return pose;
}
