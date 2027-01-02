// SPDX-License-Identifier: GPL-2.0-or-later
// Pick a short, straight escape heading. The native runner keeps
// control of collision response, animation and duration of the flight.
typedef struct {int dx,dz,cover;} CivilExit;
static CivilExit civil_exit(struct Thing *t,int danger_x,int danger_z,const Uint8 *forecast){
    NavPoint here=nav_pos(t),danger={danger_x,danger_z};
    int from=city_index(here.x,here.z);
    if(!from || !game_my_big_map)return (CivilExit){0};
    int burning=street_burning(from);
    int check_cover=city_index(danger_x,danger_z) && game_col_vects && game_col_vects_list;
    float initial=nav_dist(here,danger),best=0;
    static const float cover_gain[CIV_PROFILES]={3.25f,1.08f,2.25f,2.25f};
    float shield=cover_gain[civil_profile(t)];
    int rank=-1;
    CivilExit exit={0};
    // At most eight headings at three distances, even when surrounded.
    // Start at a stable per-person heading to break symmetric ties.
    static const int axis[]={1,1,0,-1,-1,-1,0,1};
    for(int i=0;i<8;i++){
        int j=(i+t->U.UPerson.UniqueID)&7;
        int x=axis[j],z=axis[(j+6)&7];
        int away=(here.x-danger.x)*x+(here.z-danger.z)*z>=0;
        // A person caught in fire can use a rear exit as a last resort.
        if(!away && (!burning || rank>=2))continue;
        for(int span=384;span>=96;span/=2){
            int step=x && z?lrintf(span*.70710678f):span;
            NavPoint end={here.x+step*x,here.z+step*z};
            int via,to=city_index(end.x,end.z);
            if(!to)continue;
            float cost=nav_edge(t,here,end,&via);
            if(cost<0)continue;
            int risk=forecast && (forecast[to] || nav_scan(here,end,from,to,0,NULL,forecast));
            int priority=2*away+!risk;
            if(priority<rank)continue;
            // Check the line back to the threat without shoulder width.
            // A narrow open breach can let a shot through even when the
            // walker is too wide to fit. Never credit that as shelter.
            int cover=check_cover && wall_passage(danger,end,ground_height(end.x,end.z),0)<0;
            float distance=nav_dist(here,end);
            float gain=nav_dist(danger,end)-initial;
            float score=gain+distance*(cover?shield:1.f)-(cost-distance);
            score-=2.f*civil_risk(t,here,end);
            if(priority==rank && score<=best)continue;
            exit=(CivilExit){step*x,step*z,cover};
            best=score;rank=priority;
        }
    }
    return exit;
}
