// SPDX-License-Identifier: GPL-2.0-or-later
// Slots survive destruction of the source wing. A landing is consumed once,
// whether or not its trajectory is inside the current viewport.
typedef struct {
    PanelPoint from,to;
    unsigned born,seed;
    int duration,owner,kind,landed,side;
} Furniture;
typedef struct {PanelPoint pos;unsigned born,seed;} RoomFlash;
static RoomFlash room_flashes[64];
static Furniture flights[64];
static struct {int lit,spread,bursts,launched,hits,street,blocked,visible;unsigned anchor;} incident;
static void clear_decks(void);
static void clear_flights(void){
    clear_decks();
    memset(room_flashes,0,sizeof room_flashes);
    memset(flights,0,sizeof flights);
    memset(&incident,0,sizeof incident);
}
static unsigned fixture_seed(const Ruin *r,int i){
    return room_seed(r->seed,i/6,i%6/3,i%3);
}
#include "room_slabs.inc"
static int fixture_kind(const Ruin *r,int i){return (fixture_seed(r,i)>>12)%4;}
static PanelPoint fixture_location(const Ruin *r,int i){
    Envelope b=r->box;
    int j=r->solo-1,side=i%6/3;
    float a=(i%3+.5f)/3;
    float h=b.height/b.levels;
    float level=i/6+(fixture_kind(r,i)==3?.63f:.22f);
    float y=ground_height(b.x,b.z)+level*h-(1-a)*(1-a)*SDL_min(64.f,level*h*.055f);
    y-=h*deck_drop(r,i,.5f);
    return (PanelPoint){b.x+(j&1?1:-1)*(side?44:b.rx*a),y,
                        b.z+(j&2?1:-1)*(side?b.rz*a:44)};
}
static int launch_furniture(Ruin *r,int owner,int index){
    if(r->fire.ejected[index] || fixture_kind(r,index)==3)return 0;
    Furniture *f=NULL;
    for(int k=0;k<64;k++)if(!flights[k].born){f=flights+k;break;}
    if(!f)return 0;
    PanelPoint p=fixture_location(r,index);
    int side=index%6/3,j=r->solo-1;
    unsigned seed=fixture_seed(r,index);
    float drift=((int)(seed%175)-87),extra=220+(seed>>10)%280;
    float dx=(j&1?1:-1)*(side?r->box.rx+extra:drift);
    float dz=(j&2?1:-1)*(side?drift:r->box.rz+extra);
    float ratio=sweep_piece(p,dx,dz,side?0:42,side?42:0,owner);
    if(ratio<1)incident.blocked++;
    float x=SDL_clamp(p.x+ratio*dx,256.f,32510.f),z=SDL_clamp(p.z+ratio*dz,256.f,32510.f);
    float y=ground_height(x,z);
    int duration=10+(int)sqrtf(SDL_max(0.f,p.y-y)*.16f);
    *f=(Furniture){p,{x,y,z},env_tick,seed,duration,owner,fixture_kind(r,index),0,side};
    r->fire.ejected[index]=1;
    incident.launched++;
    return 1;
}
static void furniture_step(void){
    for(int i=0;i<64;i++){
        Furniture *f=flights+i;
        if(!f->born)continue;
        int age=env_tick-f->born;
        if(age<f->duration)continue;
        if(!f->landed){
            f->landed=1;
            incident.hits++;
            PanelPoint p=f->to;
            incident.anchor^=mix_citizen(f->seed+lrintf(p.x)*11u+lrintf(p.z)*17u+env_tick);
            fragment_contact((Landing){p.x,p.z,p.y,0},f->owner);
            flee_from(p.x,p.z,720,f->owner);
            int k=city_index(p.x,p.z);
            if(k && street_open(k)){
                street[k].rubble=env_tick;
                if(!street[k].fire && env_weather!=MWeathr_Rainy){
                    light_street(k,2);
                    incident.street+=street[k].fire!=0;
                }
            }
        }
        if(age>=f->duration+180)f->born=0;
    }
}
static void ignite_room(Ruin *r,int i,float age,int depth){
    if(r->fire.lit[i])return;
    r->fire.lit[i]=env_tick;r->fire.depth[i]=depth;
    if(!r->damage[i] || r->damage[i]>age)r->damage[i]=age;
    incident.lit++;incident.spread+=depth>0;
}
static void room_chain(Wing *w,int owner){
    Ruin *r=&w->body;
    if(!r->solo || !r->fire.born)return;
    float now=room_age(w);
    for(int i=0;i<6*r->box.levels;i++){
        if(r->fire.lit[i])continue;
        Fault f=room_fault(now,r->damage[i],fixture_seed(r,i));
        if(f.heat>.12f)ignite_room(r,i,now,0);
    }
    for(int i=0;i<6*r->box.levels;i++){
        if(!r->fire.lit[i])continue;
        unsigned age=env_tick-r->fire.lit[i];
        int col=i%3,kind=fixture_kind(r,i);
        if(age==16 && r->fire.depth[i]<2){
            // Shared wall first, then a vertical service duct. No wrapping
            // from the end of one facade into the other.
            int targets[]={col<2?i+1:-1,col>0?i-1:-1,i+6};
            for(int j=0;j<3;j++){
                int k=targets[j];
                if(k<0 || k>=r->box.levels*6 || r->fire.lit[k] ||
                   now<r->release[k/6][r->solo-1]+24)continue;
                ignite_room(r,k,now,r->fire.depth[i]+1);
                break;
            }
        }
        // Overheated power racks and pressurised pipes can fail once.
        if(age!=(kind==3?12:21) || kind<2 || r->fire.spent[i])continue;
        r->fire.spent[i]=1;
        room_flashes[incident.bursts++%64]=(RoomFlash){fixture_location(r,i),env_tick,fixture_seed(r,i)};
        if(!launch_furniture(r,owner,i)){
            if(col && launch_furniture(r,owner,i-1))continue;
            if(col<2)launch_furniture(r,owner,i+1);
        }
    }
}
static void room_city_step(void){
    for(int i=1;i<THINGS_LIMIT;i++)if(sites[i].type==TT_BUILDING && wings[i].body.solo)
        {room_chain(wings+i,i);deck_step(&wings[i].body);}
    furniture_step();
}
static PanelPoint flight_point(const Furniture *f,float t){
    t=SDL_clamp(t,0.f,1.f);
    return (PanelPoint){f->from.x+(f->to.x-f->from.x)*t,
        f->from.y+(f->to.y-f->from.y)*t*t+590*t*(1-t),
        f->from.z+(f->to.z-f->from.z)*t};
}
static void draw_flights(void){
    incident.visible=0;
    if(!city_allowed())return;
    for(int i=0;i<64;i++){
        Furniture *f=flights+i;
        if(!f->born)continue;
        float age=env_tick-f->born,t=SDL_min(1.f,age/f->duration);
        PanelPoint p=flight_point(f,t);
        if(fabsf(p.x-engn_xc)>9500 || fabsf(p.z-engn_zc)>9500)continue;
        float a=t*4.712389f,c=cosf(a),s=sinf(a);
        float yaw=(f->side?1.5708f:0)+t*(.53f+(f->seed%21)*.06f);
        float ux=cosf(yaw),uz=sinf(yaw);
        float h=f->kind==2?76:36,w=f->kind==2?52:78,d=26;
        float bounce=SDL_clamp((age-f->duration)/6,0.f,1.f);
        p.y+=fabsf(c)*h+fabsf(s)*d+130*bounce*(1-bounce);
        SkinPoint q[8];
        for(int k=0;k<8;k++){
            float x=(k&1?w:-w),y=(k&2?-h:h),z=(k&4?-d:d);
            float across=z*c-y*s;
            q[k]=(SkinPoint){p.x+ux*x-uz*across,p.y+y*c+z*s,p.z+uz*x+ux*across,0,0};
        }
        static const int face[6][4]={{0,1,2,3},{4,5,6,7},{0,1,4,5},{2,3,6,7},{0,2,4,6},{1,3,5,7}};
        int before=skin_stats.count;
        for(int j=0;j<6;j++){
            const int *m=face[j];
            int tile=!j?(f->kind==2?RACK:DESK):j==2?TOP:j==1?CHARRED:SIDE;
            room_quad(q[m[0]],q[m[1]],q[m[2]],q[m[3]],tile,j==0?39:25,f->to.y);
        }
        incident.visible+=skin_stats.count>before;
    }
}
static void flight_particles(void){
    if(!city_allowed())return;
    deck_particles();
    for(int i=0;i<64 && fx_count<834;i++){
        RoomFlash flash=room_flashes[i];
        unsigned age=env_tick-flash.born;
        if(!flash.born || age>=10 || fabsf(flash.pos.x-engn_xc)>9500 ||
           fabsf(flash.pos.z-engn_zc)>9500)continue;
        struct ShEnginePoint tip=project_piece(flash.pos);
        fx_depth=SDL_clamp(128+tip.Depth/48-2,2,254);
        fx_at(BURST_FX,tip.X,tip.Y,overall_scale*.176f,age/10.f,flash.seed);
    }
    for(int i=0;i<64 && fx_count<834;i++){
        Furniture *f=flights+i;
        if(!f->born)continue;
        int age=env_tick-f->born;
        if(age>f->duration+13)continue;
        PanelPoint p=flight_point(f,age/(float)f->duration);
        if(fabsf(p.x-engn_xc)>9500 || fabsf(p.z-engn_zc)>9500)continue;
        struct ShEnginePoint q=project_piece(p);
        fx_depth=SDL_clamp(128+q.Depth/48-2,2,254);
        float size=overall_scale*.11f;
        if(age>=f->duration){
            float u=(age-f->duration)/14.f;
            mote(q.X,q.Y-size*u*.35f,size*(.48f+u),size*(.32f+u*.44f),15,0,u*3,0xba9d85,.85f*(1-u));
        }else{
            mote(q.X,q.Y,size*.47f,size*.6f,16,.22f,age*.6f,0xff6824,.84f);
        }
    }
    fx_depth=0;
}
static void room_city_report(void){
    deck_report();
    fprintf(stderr,"GL evacuation frame=%d tick=%u lit=%d spread=%d bursts=%d launched=%d hits=%d street=%d blocked=%d drawn=%d anchor=%08x\n",
            frames,env_tick,incident.lit,incident.spread,incident.bursts,incident.launched,incident.hits,
            incident.street,incident.blocked,incident.visible,incident.anchor);
}
