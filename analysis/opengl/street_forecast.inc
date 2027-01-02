// SPDX-License-Identifier: GPL-2.0-or-later
// A new fire first spreads at age 12. None of the fires predicted here
// can spread or burn out again within this window.
enum { FIRE_HORIZON=12, FIRE_FORECAST_MAX=64 };
typedef struct {int cell,from,delay,charged;} FireForecast;
static int street_gust(unsigned tick){
    return (mix_citizen(env_map*13u+tick/36)>>28)&3;
}
// A zero delay reads the real state as it stands in street_fires_step.
// In the forecast, honour that loop's map order: on its exact expiry
// turn a scorch mark above the source index has yet to be cleared.
static int street_occupied(int k,int n,int delay,const FireForecast *plan,int count){
    if(street[n].fire){
        unsigned age=env_tick+delay-street[n].fire,expiry=burn_time()+STREET_SCORCH;
        if(!delay || age<expiry || (age==expiry && n>k))return 1;
    }
    for(int i=0;i<count;i++)if(plan[i].cell==n)return 1;
    return 0;
}
// Every direction here visits a different cell. A rejected neighbour
// leaves one more chance to spread downwind or around a closed wall.
static int street_targets(int k,int gust,int delay,const FireForecast *plan,int count,int next[2]){
    static const int step[]={1,128,-1,-128};
    if(street[k].depth>=2)return 0;
    int sent=0,limit=env_weather==MWeathr_Rainy?1:2;
    for(int j=0;j<4 && sent<limit;j++){
        int n=k+step[(j+gust)&3];
        if(street_occupied(k,n,delay,plan,count) || !street_neighbour(k,n) ||
           !street_fire_path_at(k,n,env_tick+delay))continue;
        next[sent++]=n;
    }
    return sent;
}
// Retain the current map and already scheduled breach openings. Future
// impacts, new building fires and other external ignitions are unknown.
// Only the live sources need a timetable. Existing scorch marks and
// projected ignitions are checked on demand without copying the map.
static int forecast_fires(FireForecast out[FIRE_FORECAST_MAX]){
    if(!env_live || !game_my_big_map)return 0;
    int cells[STREET_FIRE_LIMIT],used=0,live=env_live,count=0;
    for(int k=129;k<127*128 && used<STREET_FIRE_LIMIT;k++)
        if(street_burning(k))cells[used++]=k;
    for(int delay=1;delay<=FIRE_HORIZON;delay++){
        unsigned tick=env_tick+delay;
        int gust=street_gust(tick);
        for(int i=0;i<used;i++){
            int k=cells[i],age=tick-street[k].fire;
            if(age==burn_time())live--;
            if(age!=FIRE_HORIZON || live>=STREET_FIRE_LIMIT)continue;
            int next[2],sent=street_targets(k,gust,delay,out,count,next);
            for(int j=0;j<sent && live<STREET_FIRE_LIMIT;j++){
                int n=next[j];
                out[count++]=(FireForecast){n,k,delay,!!street[n].charge};
                live++;
            }
        }
    }
    return count;
}
