// SPDX-License-Identifier: GPL-2.0-or-later
#include "enginpeff.h"
// Controlled single-player capture only. Use an existing parked car and
// the existing population. Neither the street nor the bystanders are moved.
static void traffic_fixture(void){
    static int car,uid;
    if(env_tick==1){
        car=traffic_camera=0;
        if(getenv("SWFX_DRY_TEST") && env_mission>=0 && env_mission<MISSIONS_MAX_COUNT){
            env_weather=MWeathr_Sunny;
            gamep_scene_effect_type=ScEff_NONE;
            mission_list[env_mission].Atmosphere=(mission_list[env_mission].Atmosphere&15)|(env_weather<<4);
        }
    }
    if(env_tick==8){
        int best=-1;
        for(int i=1;i<THINGS_LIMIT;i++){
            struct Thing *t=things+i;
            if(t->Type!=TT_VEHICLE || t->SubType!=SubTT_VEH_GROUND ||
                t->Health<10 || t->Speed || sites[i].type!=TT_VEHICLE ||
                !street_open(sites[i].site) || (t->Flag2&TgF2_ExistsOffMap))continue;
            int x=t->X>>8,z=t->Z>>8;
            if(abs((t->Y>>5)-ground_height(x,z))>100)continue;
            int score=0;
            for(int j=1;j<THINGS_LIMIT;j++){
                struct Thing *v=things+j;
                if(v->Type!=TT_PERSON || v->Health<=0 || !person_is_basic_civilian(v,1) ||
                   (v->Flag&(TngF_InVehicle|TngF_Persuaded|TngF_Destroyed)))continue;
                int dx=(v->X>>8)-x,dz=(v->Z>>8)-z;
                if(hypotf(dx,dz)<680)score++;
            }
            if(score<=best)continue;
            best=score;car=i;uid=t->U.UVehicle.UniqueID;
            traffic_x=x;traffic_z=z;traffic_camera=1;
        }
        fprintf(stderr,"GL traffic car=%d near=%d x=%d z=%d\n",car,best,traffic_x,traffic_z);
    }
    if(!car)return;
    if(env_tick%5==0)fprintf(stderr,"GL chassis tick=%u hp=%d heating=%d stamp=%u x=%d z=%d\n",
        env_tick,things[car].Health,fuel[car].start!=0,fuel[car].start,(int)(things[car].X>>8),(int)(things[car].Z>>8));
    if(env_tick<=65){
        traffic_x=things[car].X>>8;traffic_z=things[car].Z>>8;
    }
    if(env_tick!=65)return;
    struct Thing *t=things+car;
    if(t->Type!=TT_VEHICLE || t->U.UVehicle.UniqueID!=uid || t->Health<2)return;
    int x=t->X>>8,z=t->Z>>8;
    traffic_x=x;traffic_z=z;
    // The test starts with a damaged car. Subsequent heat and collisions
    // are handled by the same simulation as a normal pressure strike.
    t->Health=SDL_min(t->Health,SDL_max(2,sites[car].peak*49/100));
    int y=ground_height(x,z);
    Spill best={0};
    float dist=1e9f;
    for(int i=0;i<16;i++){
        float nx=cosf(i*.3926991f),nz=sinf(i*.3926991f);
        PanelPoint start={x-185*nx,y+230,z-185*nz};
        Spill s;
        spill_path(&s,car,start,nx,nz,SPL_RACK,26,render_anim_turn,128);
        PanelPoint p=spill_pose(&s,s.time[1]).pos;
        float d=hypotf(p.x-x,p.z-z)+(city_index(p.x,p.z)==sites[car].site?0:300);
        if(d<dist){dist=d;best=s;}
    }
    spills[spill_cursor++%SPILL_CAP]=best;
    schedule_fall(&best,car,env_tick,1);
    fprintf(stderr,"GL traffic start=%d hp=%d peak=%d distance=%d\n",car,t->Health,sites[car].peak,(int)dist);
}
