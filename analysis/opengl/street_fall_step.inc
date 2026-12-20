// SPDX-License-Identifier: GPL-2.0-or-later
static void step_falls(void){
    for(int i=0;i<STREET_FALLS;i++){
        StreetFall *f=street_falls+i;
        if(!f->born || (Sint32)(env_tick-f->due)<0)continue;
        if(env_tick-f->born>=FALL_LIFE){fallout.solid-=f->solid;*f=(StreetFall){0};continue;}
        if(!f->landed){
            f->landed=1;
            PanelPoint p=f->hit;
            int k=city_index(p.x,p.z);
            if(!street_open(k)){*f=(StreetFall){0};continue;}
            int heavy=f->type>=SPL_MONITOR;
            fallout.hits++;fallout.heavy+=heavy;fallout.glass+=f->type==SPL_GLASS;
            fallout.hash^=mix_citizen(37u*(unsigned)p.x+79u*(unsigned)p.z+f->type*191u+env_tick);
            debris_contact((Landing){p.x,p.z,p.y,0},f->owner,f->type);
            flee_from(p.x,p.z,heavy?720:420,f->owner);
            if(f->hot && heavy && env_weather!=MWeathr_Rainy && !street[k].fire){
                light_street(k,2);
                street[k].embers=!!street[k].fire;
                fallout.lit+=street[k].embers;
            }
        }
        if(!f->solid && env_tick>=f->rest && f->type>=SPL_MONITOR){
            int k=city_index(f->stop.x,f->stop.z);
            if(street_open(k)){f->solid=1;fallout.solid++;}
        }
    }
}
