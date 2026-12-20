// SPDX-License-Identifier: GPL-2.0-or-later
#include "citizen.h"
// 4 poses per array layer. Never evict a pose referenced by this draw list.
enum { CIV_FIRST=112, CIV_SLOTS=128 };
typedef struct {
    uint32_t key,used;
    int type,angle,phase;
} CivilEntry;
static CivilEntry crowd_cache[CIV_SLOTS];
static uint32_t crowd_tick;
static int crowd_drawn,crowd_hits;
static unsigned crowd_angles,crowd_phases;

static void start_crowd(void){
    if(!++crowd_tick){memset(crowd_cache,0,sizeof crowd_cache);crowd_tick=1;}
    crowd_drawn=crowd_hits=0;
}

static int citizen_phase(int type,struct SortSprite s){
    if(s.Angle>7)return -1;
    int sequence=people_frames[type][ANIM_PERS_IDLE]+s.Angle;
    // The later civilian banks place the standing pose after two sequences.
    int idle=sequence+(type>=13?16:48);
    if(s.Frame && s.Frame==nstart_ani[idle])return 6;
    int f=nstart_ani[sequence];
    for(int i=0;i<6 && f;i++){
        if(s.Frame==f)return i;
        f=frame[f].Next;
    }
    return -1;
}
static void cache_citizen(int slot,Citizen person,int angle,int phase){
    static Uint8 image[128][128][4];
    citizen_render(person,angle,phase,image);
    glActiveTexture(GL_TEXTURE15);
    glBindTexture(GL_TEXTURE_2D_ARRAY,shape_art);
    // Downsample only this tile. Pixels already have premultiplied alpha.
    Uint8 *p=&image[0][0][0];
    for(int level=0,n=128;n>=8;level++,n/=2){
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,level,n*(slot&1),n*((slot>>1)&1),
            CIV_FIRST+slot/4,n,n,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
        for(int y=0;y<n/2;y++)for(int x=0;x<n/2;x++)for(int c=0;c<4;c++){
            int i=4*(2*y*n+2*x)+c;
            p[4*(y*(n/2)+x)+c]=(p[i]+p[i+4]+p[i+4*n]+p[i+4*n+4]+2)/4;
        }
    }
}
static int crowd_pose(uint32_t key,int type,int angle,int phase){
    int slot=-1;
    for(int i=0;i<CIV_SLOTS;i++){
        CivilEntry *e=&crowd_cache[i];
        if(e->used && e->key==key && e->type==type && e->angle==angle && e->phase==phase){
            e->used=crowd_tick;crowd_hits++;return i;
        }
        if(e->used!=crowd_tick && (slot<0 || e->used<crowd_cache[slot].used))slot=i;
    }
    if(slot>=0){
        cache_citizen(slot,citizen_traits(key,type),angle,phase);
        crowd_cache[slot]=(CivilEntry){key,crowd_tick,type,angle,phase};
    }
    return slot;
}
