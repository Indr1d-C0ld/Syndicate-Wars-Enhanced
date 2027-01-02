// SPDX-License-Identifier: GPL-2.0-or-later
// Rejoining is optional. Leave the native walk alone unless a full
// 192-unit lookahead gains ground without crowding the other pedestrian.
static int civil_meet_angle(struct Thing *t,NavPoint goal,const Uint8 *forecast){
    NavPoint here=nav_pos(t),fire;
    float gap=nav_dist(here,goal);
    int facing=t->U.UPerson.Angle;
    if(facing>=8 || gap<=240 || gap>1280 || !nav_safe(here) || !nav_safe(goal))return -1;
    int from=city_index(here.x,here.z),target=city_index(goal.x,goal.z);
    if(street[target].rubble || (forecast && (forecast[from] || forecast[target])) ||
       (env_live && civil_fire_at(here,&fire)))return -1;
    int best=-1;
    float score=0;
    for(int dir=0;dir<8;dir++){
        NavPoint b=civil_ahead(here,dir);
        float left=nav_dist(b,goal),gain=gap-left;
        if(left<128 || gain<32 || civil_risk(t,here,b)>0)continue;
        int turn=abs(dir-facing);
        float value=gain-12*SDL_min(turn,8-turn);
        if(best>=0 && value<=score)continue;
        int to=city_index(b.x,b.z),via;
        if(!to || street[to].rubble || nav_inner_cell(here,b,from,to,1))continue;
        if(forecast && (forecast[to] || nav_scan(here,b,from,to,0,NULL,forecast)))continue;
        if(nav_edge(t,here,b,&via)<0 || (env_live && civil_fire_at(b,&fire)))continue;
        best=dir;score=value;
    }
    return best;
}
