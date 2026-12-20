// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <math.h>
#include <SDL2/SDL_stdinc.h>
#include "bigmap.h"
#include "tngcolisn.h"
typedef struct {float x,y,z;} PanelPoint;
static struct MyMapElement cells[128*128];
static struct ColVect edges[3];
static struct ColVectList links[3];
struct MyMapElement *game_my_big_map=cells;
struct ColVect *game_col_vects=edges;
struct ColVectList *game_col_vects_list=links;
ushort next_col_vect=3,next_vects_list=3;
static int ground_height(int x,int z){return x>=285 && z>=309?37:0;}
#include "debris.inc"
#include "slide.inc"
int main(void){
    // A trajectory crosses into the next tile. Only the right edge
    // touches the nearer boundary. A passable edge should not stop it.
    PanelPoint p={230,110,300};
    cells[129].ColHead=1;
    links[1]=(struct ColVectList){1,2,8};
    links[2]=(struct ColVectList){2,0,9};
    edges[1]=(struct ColVect){.X1=310,.X2=310,.Z1=250,.Z2=350};
    edges[2]=(struct ColVect){.X1=270,.X2=270,.Z1=309,.Z2=319};
    assert(fabsf(sweep_piece(p,100,0,0,12,7)-.375f)<.001f);
    links[2].NextColList=0x8000;
    assert(fabsf(sweep_piece(p,100,0,0,12,7)-.775f)<.001f);
    assert(sweep_piece(p,100,0,0,12,8)==1);
    assert(sweep_piece(p,0,100,0,12,7)==1);
    assert(support_height(280,300,6,0,0,10)==37);
    assert(support_height(270,300,6,0,0,10)==0);
    Slip a={0,0},b={3,0};
    Slider r={.radius=2,.velocity={1,0}},l={.radius=2,.velocity={-1,0}};
    assert(separate_sliders(&a,&b,&r,&l,1,1));
    assert(b.x-a.x==4 && r.velocity.x<0 && l.velocity.x>0);
    a=b;
    assert(separate_sliders(&a,&b,&r,&l,1,0) && b.x==3.5f && a.x==7.5f);
    Slider pieces[6]={0};
    for(int i=0;i<6;i++)pieces[i]=(Slider){.path={{1000+100*i,500}},.radius=12,
        .velocity={i?0:12,0},.drag=.8f,.landing=i?14:0};
    slide_course(pieces,7);
    assert(pieces[0].path[12].x>1050 && pieces[0].path[12].x<1060);
    assert(pieces[5].path[12].x==1500);
    pieces[0]=(Slider){.path={{1000,500}},.radius=12,.velocity={10,0},.drag=.7f};
    pieces[1]=(Slider){.path={{1030,500}},.radius=12,.drag=.7f};
    slide_course(pieces,7);
    assert(pieces[1].path[1].x>1030 && pieces[1].path[12].x>pieces[1].path[1].x);
    for(int n=1;n<=SLIDE_STEPS;n++)
        assert(pieces[1].path[n].x-pieces[0].path[n].x>=23.999f);
    pieces[0]=(Slider){.path={{303,300}},.radius=4,.velocity={12,0},.drag=.8f};
    slide_course(pieces,7);
    assert(pieces[0].path[1].x<310 && pieces[0].path[2].x<pieces[0].path[1].x);
    return 0;
}
