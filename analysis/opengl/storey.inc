// SPDX-License-Identifier: GPL-2.0-or-later
#include <limits.h>
// One slab shared by two rooms. Reconstruct from the ignition dates, so
// off-screen intervals, pauses and repeated submissions need no integration.
static void floor_ages(const Partial *s,int kind,Uint32 now,float age[3]){
    int delay=kind==W_METAL?43:kind==W_STONE?38:32;
    int due[3];
    for(int i=0;i<3;i++){
        unsigned pair=9u<<i;
        due[i]=INT_MAX;
        if((s->burnt&pair)!=pair)continue;
        int a=(Sint32)(s->ignited[i]-now),b=(Sint32)(s->ignited[i+3]-now);
        // Both faces of the slab must have burned together for eight turns.
        if(llabs((long long)a-b)>(CELL_LIFE-8)*256)continue;
        due[i]=SDL_max(a,b)+(delay+4*i)*256;
    }
    // A failed neighbour takes a share of the bearing away. Never advance
    // the next break before at least nine turns of load redistribution.
    for(int i=0;i<3;i++){
        int at=due[i];
        age[i]=0;
        if(at==INT_MAX)continue;
        for(int j=0;j<3;j++)if(abs(j-i)==1 && due[j]<due[i])
            at=SDL_min(at,SDL_max(due[i]-10*256,due[j]+9*256));
        if(at<=0)age[i]=1+SDL_min(160.f,-at/256.f);
    }
}
