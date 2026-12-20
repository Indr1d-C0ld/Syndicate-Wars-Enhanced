// SPDX-License-Identifier: GPL-2.0-or-later
// Sample at fixed quarter-turn intervals once per discharge. The last
// sample stays in map space until the bounded cache reuses the slot.
enum { SCRAPS=256, FLIGHT=96 };
typedef struct {
    PanelPoint path[FLIGHT+1],wind,soot;
    int kicked,heated,stained;
    Uint32 heat_time;
    Uint32 birth,seed;
    int end,first,metal,hot,colour;
    float size;
} Scrap;
static Scrap scraps[SCRAPS];
static unsigned scrap_cursor;
static struct {int uid;Uint32 stamp;int valid;} released[THINGS_LIMIT];
static struct {int launches,air,bounces,rest,burn,smoke,sparks;unsigned anchor;} litter;
static Uint32 scrap_clock(void){
    return reaction_test?(Uint32)frames*192:limb_test?(Uint32)frames*64:render_anim_turn;
}
static void reset_response(void);
static void reset_scraps(void){
    reset_response();
    scrap_cursor=0;
    memset(scraps,0,sizeof scraps);
    memset(released,0,sizeof released);
}
static void scrap_flight(Scrap *s,PanelPoint v,float floor,int owner){
    PanelPoint p=s->path[0];
    float g=s->size*(s->metal?.024f:.013f);
    int contacts=0;
    s->first=0;
    for(int i=1;i<=FLIGHT;i++){
        float drag=s->metal?.989f:.926f;
        float drift=s->metal?0:s->size*.0019f;
        v.x=v.x*drag+drift*s->wind.x;
        v.z=v.z*drag+drift*s->wind.z;
        float dx=v.x*.25f,dz=v.z*.25f;
        float clear=sweep_piece(p,dx,dz,0,0,owner);
        p.x+=dx*clear;p.z+=dz*clear;
        if(clear<1){v.x*=-.23f;v.z*=-.23f;}
        float ground=SDL_max(floor,ground_height(p.x,p.z));
        p.y+=(v.y-g*.125f)*.25f;v.y-=g*.25f;
        int stop=i==FLIGHT;
        if(p.y<=ground || stop){
            p.y=ground;
            if(!contacts)s->first=i;
            contacts++;
            v.y=fabsf(v.y)*.42f;v.x*=.57f;v.z*=.57f;
            stop|=!s->metal || contacts>=3 || v.y<g*.34f;
        }
        s->path[i]=p;
        if(stop){s->end=i;break;}
    }
}
static PanelPoint scrap_position(const Scrap *s,float tick){
    if(tick>=s->end)return s->path[s->end];
    int i=(int)tick;
    float t=tick-i;
    PanelPoint a=s->path[i],b=s->path[i+1];
    return (PanelPoint){a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z)};
}
static void release_scraps(const ImpactPoint *h){
    int id=h->id;
    if(!things || id<=0 || id>=THINGS_LIMIT || h->age>=12)return;
    struct Thing *t=things+id;
    if(t->Type!=TT_PERSON || t->U.UPerson.UniqueID!=h->uid)return;
    if(released[id].valid && released[id].uid==h->uid && released[id].stamp==h->stamp)return;
    released[id].valid=1;released[id].uid=h->uid;released[id].stamp=h->stamp;
    litter.launches++;
    PanelPoint base={t->X>>8,t->Y>>5,t->Z>>8},p=base;
    p.y+=256;
    float scale=SDL_clamp(h->size*256.f/SDL_max(1,project_piece(base).Y-project_piece(p).Y),96.f,600.f);
    p.y=base.y+scale*(h->zone==1?.17f:h->zone==2?.43f:.59f);
    int x=h->pixel%hi_w,y=h->pixel/hi_w;
    p=launch_point(p,x,y);
    PanelPoint aim=launch_point(p,x+h->dx*48,y+h->dy*48);
    float heading=atan2f(aim.z-p.z,aim.x-p.x);
    int heavy=h->type==DMG_RAP || h->type==DMG_LONGRANGE;
    int hot=h->type==DMG_LASER || h->type==DMG_BEAM;
    int count=heavy?13:h->type==DMG_MINIGUN?10:hot?6:8;
    float speed=h->type==DMG_LONGRANGE?.153f:heavy?.12f:hot?.071f:.089f;
    PanelPoint wind=wind_heading(env_on && env_tick?env_tick:render_anim_turn/256);
    for(int j=0;j<count;j++){
        unsigned q=mix_citizen(h->seed+j);
        Scrap *s=&scraps[scrap_cursor++%SCRAPS];
        s->kicked=s->heated=s->stained=0;
        s->path[0]=p;s->size=scale;s->wind=wind;s->seed=q;
        s->birth=h->stamp;s->hot=hot;s->metal=h->metal && !(j%2);
        s->colour=hot?0x301c19:j%3?0x273650:0xa69b84;
        float a=heading+(h->type==DMG_LONGRANGE?.45f:heavy?1.55f:1.22f)*((int)(q&255)-128)/128.f;
        float v=scale*speed*(.56f+((q>>8)&255)/256.f);
        PanelPoint velocity={cosf(a)*v,scale*(.016f+(q>>24)*.00026f),sinf(a)*v};
        scrap_flight(s,velocity,base.y,id);
    }
}
#include "scrap_reactions.inc"
static void draw_scraps(void){
    Uint32 now=scrap_clock();
    response.flames=response.aloft=0;
    if(scraps[0].end)disturb_scraps(now);
    reaction_fixture();
    // Scorch the ground first. Keep embers and drifting smoke above
    // overlapping deposits, with a reserved budget for the newest hits.
    for(int pass=0;pass<2;pass++)for(int n=0;n<SCRAPS && fx_count<(pass?800:480);n++){
        Scrap *s=&scraps[(scrap_cursor-1u-n)%SCRAPS];
        if(!s->end)break;
        float tick=(now-s->birth)/64.f;
        if(!pass && !s->stained && (s->kicked || !s->hot || tick<s->end || s->seed%3==1))continue;
        PanelPoint p=!pass && s->stained?s->soot:scrap_position(s,tick);
        if(fabsf(p.x-engn_xc)>9500 || fabsf(p.z-engn_zc)>9500)continue;
        struct ShEnginePoint at=project_piece(p);
        if(at.X < -128 || at.Y < -128 || at.X>hi_w+128 || at.Y>hi_h+128)continue;
        PanelPoint above=p;above.y+=256;
        float size=SDL_max(12.f,(at.Y-project_piece(above).Y)*s->size/256.f);
        float angle=s->seed%71+SDL_min(tick,s->end)*(s->metal?.59f:.29f);
        float r=SDL_max(1.65f,size*(s->metal?.031f:.038f));
        float age=(tick-s->end)*.25f;
        int rest=age>=0;
        fx_depth=SDL_clamp(128+at.Depth/48-1,2,254);
        if(!pass){
            litter.burn++;
            mote(at.X,at.Y,r*3.65f,r*2.15f,33,0,s->seed%83,0x342329,.77f);
            continue;
        }
        if(s->kicked && !rest)response.aloft++;
        scrap_flame(s,now,at,size);
        if(rest){
            litter.rest++;
            litter.anchor^=mix_citizen(s->seed+37u*lrintf(p.x)+13u*lrintf(p.z));
            mote(at.X,at.Y+1,r*1.35f,r*.67f,29,angle,0,0x15121b,.75f);
            if(s->hot && s->seed%3!=1 && (!s->kicked || s->heated)){
                if(s->heated)age=(now-s->heat_time)/256.f;
                if(age<12){
                    float warmth=1-age/12;
                    mote(at.X,at.Y,r*2.45f,r*1.62f,34,angle,0,0xff5214,warmth);
                    mote(at.X+r*cosf(angle),at.Y+r*sinf(angle),r*.9f,r*.45f,34,angle,0,0xffcd48,warmth);
                }
                if(age<24){
                    float t=age/24.f;
                    PanelPoint smoke=p;
                    smoke.y+=size*t*.68f;
                    smoke.x+=size*t*(s->wind.x*.44f+.075f*sinf(t*8+s->seed%37));
                    smoke.z+=size*t*s->wind.z*.44f;
                    struct ShEnginePoint a=project_piece(smoke);
                    float radius=size*(.075f+.24f*t);
                    mote(a.X,a.Y,radius,1.36f*radius,31,t,s->seed%71+t*2,0xb5b0aa,.83f*(1-t));
                    litter.smoke++;
                }
            }
        }else if(tick>=s->first){
            litter.bounces++;
            if(tick-s->first<3)mote(at.X,at.Y,r*2,r,2,angle,0,0xffbc62,.85f);
        }else litter.air++;
        if(s->metal){
            float tilt=.54f+.46f*fabsf(cosf(angle));
            mote(at.X,at.Y,r*1.52f,r*.76f*tilt,rest?35:37,angle,s->seed%41,0x85a4ba,1);
            if(tick<15)mote(at.X,at.Y,r*2,1.25f,2,angle,0,0xffb358,1-tick/15);
        }else{
            mote(at.X,at.Y,r,r*(rest?.56f:.63f+.31f*cosf(angle)),rest?36:32,angle,s->seed%53,s->colour,1);
        }
    }
    fx_depth=0;
}
static void residual_arc(const ImpactPoint *h){
    if(!h->metal || h->age>=72)return;
    unsigned q=mix_citizen(h->seed+h->age/6);
    int phase=h->age%6;
    if(phase>2 || (q%3==0 && h->age>20))return;
    int x=h->pixel%hi_w,y=h->pixel/hi_w;
    float r=hi_h*.028f,f=(1-h->age/72.f)*(1-phase*.26f);
    int colour=h->type==DMG_ELSTRAND?0xb49aff:0x7fefff;
    radiant(x,y,r,0,colour,.56f*f,h->seed%71,0);
    mote(x,y,r*.23f,r*.23f,27,0,1,colour,f);
    for(int j=0;j<3;j++){
        float a=q%71+j*2.4f,d=r*(.19f+phase*.28f);
        mote(x+d*cosf(a),y+d*sinf(a),r*.28f,1.3f,2,a,0,colour,f);
    }
    litter.sparks++;
}
