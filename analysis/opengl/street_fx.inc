// SPDX-License-Identifier: GPL-2.0-or-later
// Draw the same cells that affect movement. Wind is projected from the map,
// not screen space, so rotating the camera rotates the plume.
static int visible_fires,visible_piles,visible_blasts;
// Each puff keeps its own birth time. The later wind can bend its path,
// but cannot move the whole plume to the other side of a street in one turn.
enum { SMOKE_GAP=3, SMOKE_LIFE=27, SMOKE_PUFFS=SMOKE_LIFE/SMOKE_GAP };
static struct {unsigned tick;int wind,count,cell[32],active,lingering;} smoke_trails;
typedef struct {PanelPoint pos;float t,opacity,spin,noise;} StreetPuff;
static int street_puff(int k,unsigned age,int slot,StreetPuff *p){
    unsigned phase=mix_citizen(71u*k)%SMOKE_GAP,duration=burn_time();
    if(age<phase || age>=duration+SMOKE_LIFE)return 0;
    unsigned elapsed=(age-phase)%SMOKE_GAP+slot*SMOKE_GAP;
    if(elapsed>age)return 0;
    unsigned born=age-elapsed;
    if(born>=duration)return 0;
    unsigned seed=mix_citizen(97u*k+born);
    float t=elapsed/(float)SMOKE_LIFE;
    // Integrate the same map-space breeze as dust and window smoke.
    // Successive squared distances give the original quadratic drift in
    // steady wind. A blocked neighbouring tile shelters that component.
    float x=0,z=0;
    for(unsigned i=0;i<elapsed;i++){
        PanelPoint wind=wind_heading(env_tick-elapsed+i);
        float step=(2*i+1)*(186.f/(SMOKE_LIFE*SMOKE_LIFE));
        x+=wind.x*step;z+=wind.z*step;
    }
    if(!street_open(k+(x<0?-1:1)))x*=.25f;
    if(!street_open(k+(z<0?-128:128)))z*=.25f;
    float angle=(seed%628)*.01f,eddy=12.f+15.f*sinf(angle+5*t);
    float lift=env_weather==MWeathr_Rainy?.68f:1.f;
    float source=SDL_min(1.f,(duration-born)/14.f);
    float fade=SDL_min(1.f,(elapsed+1)/3.f)*(1-t);
    *p=(StreetPuff){{x+cosf(angle)*eddy,62+265*t*lift,z+sinf(angle)*eddy},
        t,.72f*fade*source,angle+t,(seed>>10)%97+t};
    return 1;
}
static int street_smoke(int k,int x,int y,int z,unsigned age,float size){
    int start=fx_count;
    for(int j=SMOKE_PUFFS-1;j>=0;j--){
        StreetPuff puff;
        if(!street_puff(k,age,j,&puff))continue;
        struct ShEnginePoint p=project_piece((PanelPoint){
            x+puff.pos.x,y+puff.pos.y,z+puff.pos.z});
        fx_depth=SDL_clamp(128+p.Depth/48,2,255);
        float r=size*(.35f+.62f*puff.t);
        mote(p.X,p.Y,r,r*1.14f,0,puff.spin,puff.noise,
             env_weather==MWeathr_Rainy?0x686676:0x36333d,puff.opacity);
    }
    return fx_count-start;
}
// All flames, impacts and the full guide budget have precedence over haze.
static void lingering_smoke(void){
    for(int i=0;i<smoke_trails.count;i++){
        if(fx_count+SMOKE_PUFFS+64>(int)SDL_arraysize(motes))break;
        int k=smoke_trails.cell[i],x=(k%128)*256+128,z=(k/128)*256+128;
        smoke_trails.lingering+=street_smoke(k,x,ground_height(x,z),z,
            env_tick-street[k].fire,overall_scale*.135f);
    }
    fx_depth=0;
}
static void street_contacts_fx(void){
    for(int i=0;i<STREET_FALLS && fx_count<795;i++){
        StreetFall f=street_falls[i];
        if(!f.landed || env_tick-f.due>=9)continue;
        float age=(env_tick-f.due)/9.f;
        for(int j=0;j<5;j++){
            unsigned h=mix_citizen(43*i+7*j);
            float a=(h%628)*.01f,d=age*(22+(h>>12)%49);
            PanelPoint q={f.hit.x+cosf(a)*d,f.hit.y+4+age*(1-age)*(70+(h>>19)%110),f.hit.z+sinf(a)*d};
            struct ShEnginePoint pt=project_piece(q);
            fx_depth=SDL_clamp(128+pt.Depth/48-2,2,254);
            float r=SDL_max(1.f,overall_scale*.0024f);
            mote(pt.X,pt.Y,r*1.6f,r*.58f,3,a+age*7,0,
                 f.hot?0xffad48:f.type==SPL_GLASS?0xc1faff:0xc2ac95,1-age);
        }
    }
    for(int i=1;i<THINGS_LIMIT && fx_count<795;i++){
        if(!fuel[i].start || sites[i].type!=TT_VEHICLE)continue;
        struct Thing *t=things+i;
        if(t->Type!=TT_VEHICLE || t->U.UVehicle.UniqueID!=fuel[i].uid || (t->Flag&TngF_Destroyed))continue;
        PanelPoint pos={t->X>>8,(t->Y>>5)+63,t->Z>>8};
        if(fabsf(pos.x-engn_xc)>8000 || fabsf(pos.z-engn_zc)>8000)continue;
        struct ShEnginePoint pt=project_piece(pos);
        float age=env_tick-fuel[i].start,r=overall_scale*.054f;
        fx_depth=SDL_clamp(128+pt.Depth/48-3,2,254);
        for(int j=0;j<5;j++){
            float u=fmodf(age*.085f+j*.2f,1.f);
            if(age<10*u)continue;
            mote(pt.X+r*u*(wind_x+.32f*sinf(i+j)),pt.Y-r*(.35f+2*u),
                 r*(.33f+.52f*u),r*(.5f+.6f*u),15,u+j,age*.21f+j,0x443c44,.78f*(1-u));
        }
        float heat=SDL_clamp((age-4)/13,0.f,1.f);
        if(heat>0)mote(pt.X,pt.Y-r*.35f,r*.65f,r*(.82f+.15f*sinf(age)),16,0,age*.42f,0xff6824,heat);
    }
}
static void prepare_street(void){
    visible_fires=visible_piles=visible_blasts=0;
    memset(&smoke_trails,0,sizeof smoke_trails);
    if(!env_on || !env_tick || in_network_game || pktrec_mode!=PktR_NONE || !game_my_big_map)return;
    smoke_trails.tick=env_tick;smoke_trails.wind=env_gust;
    street_contacts_fx();
    float size=overall_scale*.135f;
    int cx=engn_xc>>8,cz=engn_zc>>8;
    for(int tz=SDL_max(1,cz-25);tz<=SDL_min(126,cz+25);tz++)
    for(int tx=SDL_max(1,cx-25);tx<=SDL_min(126,cx+25);tx++){
        int k=tx+128*tz;
        Street *s=street+k;
        if(!s->fire && !s->burst && !s->rubble)continue;
        int x=tx*256+128,z=tz*256+128,y=ground_height(x,z);
        struct ShEnginePoint p=project_piece((PanelPoint){x,y,z});
        if(p.X<-2*size || p.Y<-size || p.X>hi_w+2*size || p.Y>hi_h+3*size)continue;
        int depth=SDL_clamp(128+p.Depth/48,2,255);
        fx_depth=depth;
        float age=env_tick-s->fire;
        float burn=street_burning(k)?SDL_clamp((burn_time()-age)/14.f,0.f,1.f):0.f;
        mote(p.X,p.Y,size*.94f,size*.49f,0,0,k%81,0x231e21,.84f);
        if(s->burst || burn>0)leave_mark(x,y,z,FIRE_FX);
        if(s->rubble){
            visible_piles++;
            for(int j=0;j<13;j++){
                unsigned seed=mix_citizen(57u*k+j);
                int xx=x+(seed&255)-128,zz=z+((seed>>8)&255)-128;
                struct ShEnginePoint q=project_piece((PanelPoint){xx,ground_height(xx,zz),zz});
                float r=size*(.022f+.004f*(seed>>28));
                mote(q.X,q.Y,r,r*.75f,3,seed%17,0,j%3?0x534a40:0x998575,.97f);
            }
        }
        if(burn>0){
            visible_fires++;
            radiant(p.X,p.Y,size*1.43f,depth,0xff6524,burn,k%97,1);
            smoke_trails.active+=street_smoke(k,x,y,z,env_tick-s->fire,size);
            fx_depth=depth;
            float pulse=.86f+.12f*sinf(k+age*1.61f);
            for(int j=0;j<6;j++){
                float u=fmodf(age*.132f+j/6.f,1.f);
                mote(p.X+size*.14f*sinf(k+j*4+u),p.Y-size*(.08f+.61f*u)*pulse,
                    size*(.26f-.18f*u),size*(.32f-.17f*u),0,.22f*cosf(j+age),
                    j*3+u,u<.34f?0xffbe35:0xff470f,burn*(1-u)*.98f);
            }
            mote(p.X,p.Y-size*.16f,size*.89f,size*.51f,1,0,0,0xff6914,pulse*burn);
            if(surface_lamp_count<8)surface_lamps[surface_lamp_count++]=(SurfaceLamp){x,y+42,z,105*pulse*burn,-1};
        }else if(s->fire && age<burn_time()+SMOKE_LIFE &&
                 smoke_trails.count<(int)SDL_arraysize(smoke_trails.cell)){
            smoke_trails.cell[smoke_trails.count++]=k;
        }
        if(s->burst){
            visible_blasts++;
            float t=(env_tick-s->burst)/20.f;
            fx_at(BURST_FX,p.X,p.Y,size*1.55f,t,mix_citizen(k));
            if(surface_lamp_count<8)surface_lamps[surface_lamp_count++]=(SurfaceLamp){x,y+80,z,215*(1-t),-1};
        }
    }
}
