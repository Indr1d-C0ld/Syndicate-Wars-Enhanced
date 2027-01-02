// SPDX-License-Identifier: GPL-2.0-or-later
// Hidden street capture, mission 3. Place a fire on the existing pavement.
// No people are created, repositioned or given orders by this fixture.
static void civil_fixture(void){
    if(!getenv("SWFX_CIVIL_TEST") || !getenv("SWFX_DRY_TEST") || env_mission!=3)return;
    if(env_tick==64){
        int k=city_index(15488,2688);
        light_street(k,0);
        fprintf(stderr,"GL evacuation fire tick=%u cell=%d lit=%d\n",env_tick,k,street_burning(k));
    }
    if(env_tick==54)traffic_camera=2;
    if(env_tick==105)traffic_camera=1;
}
static void civil_report(void){
    static struct { NavPoint start; int moved; } track[THINGS_LIMIT];
    static int moved;
    if(!getenv("SWFX_CIVIL_TEST"))return;
    if(env_tick==1)moved=0;
    for(int id=1;id<THINGS_LIMIT;id++){
        CivilFlight *f=civil_flights+id;
        if(!f->running)continue;
        NavPoint p=nav_pos(things+id);
        if(env_tick==f->born){
            track[id].start=p;track[id].moved=0;
            fprintf(stderr,"GL runner tick=%u id=%d cause=%d x=%d z=%d\n",env_tick,id,f->cause,(int)p.x,(int)p.z);
        }
        if(!track[id].moved && nav_dist(track[id].start,p)>=64){
            moved++;track[id].moved=1;
            fprintf(stderr,"GL moved tick=%u id=%d x=%d z=%d\n",env_tick,id,(int)p.x,(int)p.z);
        }
    }
    if((env_tick>=64 && env_tick<=70) || !(env_tick%20))
        fprintf(stderr,"GL evacuation tick=%u impact=%d fire=%d shot=%d witness=%d cover=%d turns=%d held=%d running=%d finished=%d moved=%d\n",
            env_tick,civil_stats.starts[0],civil_stats.starts[1],civil_stats.starts[2],civil_stats.starts[3],
            civil_stats.cover,civil_stats.turns,civil_stats.held,civil_running,civil_stats.finished,moved);
}
