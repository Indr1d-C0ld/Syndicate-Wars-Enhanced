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
    // One near miss on the last turn of the car witness's native flight.
    // Deliver only the perception event. The regular weapon path owns damage.
    if(env_tick==127 && getenv("SWFX_MEMORY_TEST")){
        int y=ground_height(26060,20220)/8+8;
        civil_shot(26060,y,20100,26060,y,20480);
        fprintf(stderr,"GL memory shot tick=%u x=26060 z=20100..20480\n",env_tick);
    }
    if(env_tick==122){traffic_x=25970;traffic_z=20400;}
    if(getenv("SWFX_COMPANY_TEST") && env_tick>=124){
        // Follow an existing pair. The third walker can join naturally.
        traffic_camera=3;
        traffic_x=((things[215].X>>8)+(things[220].X>>8))/2;
        traffic_z=((things[215].Z>>8)+(things[220].Z>>8))/2;
        if(env_tick==152){
            int y=ground_height(13390,3600)/8+8;
            civil_shot(13330,y,3600,13450,y,3600);
            fprintf(stderr,"GL company shot tick=152 x=13330..13450 z=3600\n");
        }
    }
}
static void civil_report(void){
    static struct { NavPoint start; int moved; } track[THINGS_LIMIT];
    static int moved;
    if(!getenv("SWFX_CIVIL_TEST"))return;
    if(env_tick==1)moved=0;
    if(getenv("SWFX_COMPANY_TEST") && !(env_tick%4)){
        fprintf(stderr,"GL society tick=%u active=%d pairs=%d trios=%d alerts=%d turns=%d waits=%d splits=%d meetings=%d returns=%d losses=%d expired=%d\n",
            env_tick,social.active,social.pairs,social.trios,social.alerts,social.turns,social.waits,
            social.splits,social.reunions,social.returns,social.losses,social.expired);
        for(int i=1;i<=CIV_PARTIES;i++){
            CivilParty *g=civil_parties+i;
            if(!g->count || g->id[0]!=215)continue;
            NavPoint a=nav_pos(things+g->id[0]);
            for(int j=1;j<g->count;j++){
                int id=g->id[j];
                NavPoint b=nav_pos(things+id);
                fprintf(stderr,"GL company tick=%u party=%d size=%d a=%d b=%d ax=%d az=%d bx=%d bz=%d gap=%d apart=%u scattered=%d\n",
                    env_tick,i,g->count,g->id[0],id,(int)a.x,(int)a.z,(int)b.x,(int)b.z,(int)nav_dist(a,b),
                    civil_links[id].apart,civil_links[id].scattered);
            }
        }
    }
    if(env_tick==64){
        int count[CIV_PROFILES]={0};
        for(int id=1;id<THINGS_LIMIT;id++)
            if(civil_eligible(things+id))count[civil_profile(things+id)]++;
        fprintf(stderr,"GL profiles cautious=%d impulsive=%d hesitant=%d helpful=%d\n",
            count[0],count[1],count[2],count[3]);
    }
    if(!(env_tick%40))
        fprintf(stderr,"GL response tick=%u pauses=%d aids=%d paced=%d detours=%d\n",
            env_tick,civil_stats.pauses,civil_stats.aids,civil_stats.paced,civil_stats.detours);
    for(int id=1;id<THINGS_LIMIT;id++){
        CivilFlight *f=civil_flights+id;
        if(id==286 && f->born && (env_tick==127 || env_tick==135 || env_tick==136 || env_tick==152)){
            CivilMemory *m=civil_memories+id;
            fprintf(stderr,"GL walking tick=%u id=%d x=%d z=%d running=%d angle=%d recall=%u previous=%u detours=%d\n",
                env_tick,id,(int)(things[id].X>>8),(int)(things[id].Z>>8),f->running,
                things[id].U.UPerson.Angle,m->place[0].seen,m->place[1].seen,civil_stats.detours);
        }
        if(!f->running)continue;
        NavPoint p=nav_pos(things+id);
        if(env_tick==f->born){
            track[id].start=p;track[id].moved=0;
            static const char *profiles[]={"cautious","impulsive","hesitant","helpful"};
            fprintf(stderr,"GL runner tick=%u id=%d cause=%d x=%d z=%d profile=%s memory=%u\n",
                env_tick,id,f->cause,(int)p.x,(int)p.z,profiles[civil_profile(things+id)],civil_duration(things+id));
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
