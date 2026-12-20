// SPDX-License-Identifier: GPL-2.0-or-later
#include "tngcolisn.h"
static int panel_contacts;
// Sweep the projected centre and two sides against static map boundaries.
// Ignore the originating wall and openings marked passable by the game.
static float sweep_edge(float x,float z,float dx,float dz,struct ColVect v){
    float ex=v.X2-v.X1,ez=v.Z2-v.Z1,ax=v.X1-x,az=v.Z1-z;
    float det=dx*ez-dz*ex;
    if(fabsf(det)<.001f)return 1;
    float t=(ax*ez-az*ex)/det,u=(ax*dz-az*dx)/det;
    return t>.001f && t<1 && u>=0 && u<=1?SDL_max(0.f,t-.025f):1.f;
}
static float sweep_piece(PanelPoint pos,float dx,float dz,float ux,float uz,int owner){
    if(!game_my_big_map || !game_col_vects_list || !game_col_vects)return 1;
    float reach=1;
    for(int j=-1;j<=1;j++){
        float x=pos.x+j*ux,z=pos.z+j*uz;
        int x0=SDL_clamp((int)SDL_min(x,x+dx)/256,0,127);
        int x1=SDL_clamp((int)SDL_max(x,x+dx)/256,0,127);
        int z0=SDL_clamp((int)SDL_min(z,z+dz)/256,0,127);
        int z1=SDL_clamp((int)SDL_max(z,z+dz)/256,0,127);
        for(int a=x0;a<=x1;a++)for(int b=z0;b<=z1;b++){
            unsigned i=game_my_big_map[b*128+a].ColHead;
            for(int n=0;i && i<next_vects_list && n<128;n++){
                struct ColVectList link=game_col_vects_list[i];
                i=link.NextColList&0x7fff;
                if(link.Object==owner || (link.NextColList&0x8000) ||
                   !link.Vect || link.Vect>=next_col_vect)continue;
                float t=sweep_edge(x,z,dx,dz,game_col_vects[link.Vect]);
                if(t<reach)reach=t;
            }
        }
    }
    return reach;
}
// Support the lower edge at both ends, including when a panel lies flat.
static float support_height(float x,float z,float ax,float az,float bx,float bz){
    float h=ground_height(x,z);
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        float y=ground_height(x+i*ax+j*bx,z+i*az+j*bz);
        if(y>h)h=y;
    }
    return h;
}
