// SPDX-License-Identifier: GPL-2.0-or-later
// Reuse the same world-space trajectories for secondary impacts. Only the
// rendering cache changes. Simulation objects, fire cells and RNG are read-only.
typedef struct {PanelPoint pos; Uint32 time;int uid,valid;} VehicleSample;
typedef struct {PanelPoint a,b;float width;} Passage;
static VehicleSample last_vehicle[THINGS_LIMIT];
static Passage passages[THINGS_LIMIT];
static int passage_count;
static struct {unsigned waves,wheels,ignitions;int flames,aloft;} response;
static PanelPoint fixture_origin;
static Uint32 last_response;
static int response_valid;
static void reset_response(void){
    memset(last_vehicle,0,sizeof last_vehicle);
    memset(&response,0,sizeof response);
    fixture_origin=(PanelPoint){0};
    response_valid=passage_count=0;
}
static void track_passages(Uint32 now){
    passage_count=0;
    if(!things || reaction_test)return;
    for(int id=1;id<THINGS_LIMIT;id++){
        struct Thing *t=things+id;
        VehicleSample *last=last_vehicle+id;
        if(t->Type!=TT_VEHICLE || (t->Flag&TngF_Destroyed)){last->valid=0;continue;}
        PanelPoint pos={t->X>>8,t->Y>>5,t->Z>>8};
        if(last->valid && last->uid==t->U.UVehicle.UniqueID && now-last->time<=1024){
            float d=hypotf(pos.x-last->pos.x,pos.z-last->pos.z);
            if(d>=2 && d<=512)
                passages[passage_count++]=(Passage){last->pos,pos,SDL_clamp((float)t->Radius,74.f,172.f)};
        }
        *last=(VehicleSample){pos,now,t->U.UVehicle.UniqueID,1};
    }
}
// Test the swept footprint, including the space crossed between two draws.
static int passage_force(Passage car,PanelPoint p,PanelPoint *v,int metal){
    float x=car.b.x-car.a.x,z=car.b.z-car.a.z,d2=x*x+z*z;
    if(d2<4 || d2>512*512)return 0;
    float u=SDL_clamp(((p.x-car.a.x)*x+(p.z-car.a.z)*z)/d2,0.f,1.f);
    float dx=p.x-car.a.x-u*x,dz=p.z-car.a.z-u*z;
    if(fabsf(p.y-car.a.y-u*(car.b.y-car.a.y))>90)return 0;
    float d=hypotf(dx,dz),reach=car.width*(metal?1.f:1.55f);
    if(d>=reach)return 0;
    float side=dz*x-dx*z>=0?1:-1,length=sqrtf(d2);
    float f=(1-d/reach)*SDL_min(1.f,length/38);
    if(f<.06f)return 0;
    float push=(metal?24:37)*f;
    *v=(PanelPoint){(.48f*x-side*z)*push/length,(metal?12:24)*f,(.48f*z+side*x)*push/length};
    return 1;
}
static int wave_force(FlashSite wave,PanelPoint p,float settled,int metal,PanelPoint *v){
    float x=p.x-wave.pos.x,z=p.z-wave.pos.z,d=hypotf(x,z);
    float distance=hypotf(d,(p.y-wave.pos.y)*.65f);
    float age=wave.turns-distance/118.f;
    if(d<1 || distance>=780 || age<0 || age>3 || age>settled)return 0;
    float strength=(1-distance/780)*(metal?.71f:1.f);
    *v=(PanelPoint){54*strength*x/d,42*strength,54*strength*z/d};
    return 1;
}
static int touches_fire(PanelPoint p){
    if(reaction_test)return frames>=175 && frames<189 &&
        hypotf(p.x-fixture_origin.x,p.z-fixture_origin.z)<550;
    int k=city_index(p.x,p.z);
    if(env_on && k && street[k].fire && env_tick-street[k].fire<(unsigned)burn_time() &&
        fabsf(p.y-ground_height(p.x,p.z))<92)return 1;
    for(int i=0;i<floor_fire_count;i++){
        PanelPoint a=floor_fires[i].pos;
        if(fabsf(a.y-p.y)<120 && hypotf(a.x-p.x,a.z-p.z)<170)return 1;
    }
    for(int i=0;i<64;i++){
        Pulse *e=pulses+i;
        if(e->life && e->kind==FIRE_FX && fabsf(e->y-p.y)<180 && hypotf(e->x-p.x,e->z-p.z)<136)return 1;
    }
    return 0;
}
static void disturb_scraps(Uint32 now){
    if(response_valid && last_response==now)return;
    last_response=now;response_valid=1;
    track_passages(now);
    if(!scraps[0].end)return;
    if(reaction_test && frames>=114 && frames<176){
        if(!fixture_origin.x){
            fixture_origin=scraps[0].path[scraps[0].end];
            fixture_origin.x+=115;
        }
        if(frames>=154 && frames<169){
            PanelPoint a=fixture_origin,b=a;
            a.x+=(frames-162)*72;b.x=a.x+72;
            passages[passage_count++]=(Passage){a,b,171};
        }
    }
    for(int i=0;i<SCRAPS;i++){
        Scrap *s=scraps+i;
        if(!s->end)break;
        float age=(now-s->birth)/256.f-s->end*.25f;
        if(age<0)continue;
        PanelPoint p=s->path[s->end],v={0};
        if(!s->heated && touches_fire(p)){
            s->heated=1;s->heat_time=now;s->hot=1;
            response.ignitions++;
            if(!s->metal)s->colour=0x291e1d;
        }
        int wave=0,car=0;
        if(reaction_test){
            if(frames>=116 && frames<130)
                wave=wave_force((FlashSite){fixture_origin,1,(frames-116)*.75f},p,age,s->metal,&v);
        }else for(int j=0;j<blast_count && !wave;j++)
            wave=wave_force(blast_sites[j],p,age,s->metal,&v);
        if(!wave && (!s->kicked || now-s->birth>2048))
            for(int j=0;j<passage_count && !car;j++)car=passage_force(passages[j],p,&v,s->metal);
        if(!wave && !car)continue;
        if(!s->kicked && s->hot && s->seed%3!=1){s->soot=p;s->stained=1;}
        s->kicked=1;s->birth=now;s->path[0]=p;
        response.waves+=wave;response.wheels+=car;
        scrap_flight(s,v,p.y,-1);
    }
}
static void reaction_fixture(void){
    if(!reaction_test || !fixture_origin.x)return;
    struct ShEnginePoint a=project_piece(fixture_origin);
    float r=hi_h*.107f;
    if(frames>=116 && frames<130){
        float t=(frames-116)/14.f;
        fx_at(BURST_FX,a.X,a.Y,r,t,61);
        mote(a.X,a.Y,r*t*1.6f,r*t*.81f,26,0,0,0xe5bb8b,.85f*(1-t));
    }
    if(passage_count){
        struct ShEnginePoint b=project_piece(passages[0].b);
        mote(b.X,b.Y,r*.42f,r*.18f,0,0,frames*.1f,0x927c68,.48f);
    }
}
static void scrap_flame(Scrap *s,Uint32 now,struct ShEnginePoint at,float size){
    if(!s->heated)return;
    float t=(now-s->heat_time)/(256.f*(wet_street()?10.f:21.f));
    if(t>=1)return;
    float q=s->seed%77+12*t;
    float f=(1-t)*SDL_min(1.f,t*12+.12f),r=size*(.065f+.025f*sinf(q));
    if(s->metal){
        mote(at.X,at.Y,r,r*.49f,34,q,0,0xff7034,f);
        return;
    }
    response.flames++;
    float h=r*(1.9f+.7f*sinf(2*q));
    mote(at.X+r*.35f*cosf(q),at.Y-h*.58f,r,h,1,.28f*sinf(q),q,0xff6214,f);
    mote(at.X,at.Y-r*.3f,r*.52f,r*.74f,34,0,q,0xffdb65,f);
    float rise=fmodf(q*.31f,1.f);
    mote(at.X+r*sinf(q),at.Y-4*r*rise,r*.26f,r*.36f,2,q,0,0xffb042,f*(1-rise));
}
