// SPDX-License-Identifier: GPL-2.0-or-later
// Native camera math, sloping test ground and a fire above the street.
#include "renderer.c"
#include <assert.h>

__typeof__(render_anim_turn) render_anim_turn;
s32 engn_xc,engn_yc,engn_zc;
ushort overall_scale;
ubyte game_perspective;
long vec_window_width,vec_window_height;
static int native_calls;
void __real_apply_super_quick_light(short x,short z,ushort power){
    assert(x==3056 && z==3184 && power==27);
    native_calls++;
}
int alt_at_point(short x,short z){
    return ((x-3000)/2+(z-3000)/4)*32;
}

int main(void){
    hi_w=vec_window_width=960;hi_h=vec_window_height=540;
    transf_scr_center_x=480;transf_scr_center_y=270;
    engn_xc=3000;engn_zc=3100;
    lighting=1;
    int samples=0,misses[2]={0},max_dx=0,max_dy=0;
    for(int view=0;view<2;view++)
    for(int step=1;step<=4;step++)
    for(int yaw=0;yaw<8;yaw++)
    for(int tilt=1;tilt<=3;tilt++)
    for(int height=-8;height<=32;height+=8){
        game_perspective=view?ProjM_Perspective:ProjM_Isometric;
        overall_scale=step*320;
        double rad=3.141592653589793/4;
        transf_vec_yaw_x=lrint(sin(yaw*rad)*65536);
        transf_vec_yaw_z=lrint(cos(yaw*rad)*65536);
        transf_vec_tlt_y=lrint(sin(tilt*rad/2)*65536);
        transf_vec_tlt_xz=lrint(cos(tilt*rad/2)*65536);
        light_count=0;
        engn_yc=0;
        __wrap_apply_super_quick_light(3056,3184,27);
        queue_flash(3128,240,3072,108);
        // Camera height can change between simulation and rendering.
        engn_yc=height;
        project_flashes();
        assert(flash_count==0 && light_count==2);
        const PanelPoint expected[]={{3056,74,3184},{3128,240,3072}};
        for(int i=0;i<2;i++){
            struct ShEnginePoint p=project_piece(expected[i]);
            int dx=abs((int)sources[i][0]-p.X),dy=abs((int)sources[i][1]-p.Y);
            if(dx>max_dx)max_dx=dx;
            if(dy>max_dy)max_dy=dy;
            misses[i]+=dx!=0 || dy!=0;
            assert(lamp_ids[i]==-1 && fabsf(sources[i][3]-(i?108:27)/150.f)<.00001f);
        }
        samples++;
    }
    assert(native_calls==samples);
    lighting=0;
    __wrap_apply_super_quick_light(3056,3184,27);
    assert(!flash_count && native_calls==samples+1);
    lighting=1;
    light_count=0;
    queue_flash(3000,0,3100,0);
    assert(!flash_count);
    for(unsigned i=0;i<SDL_arraysize(flashes);i++)
        queue_flash(3000,256,3100,65535);
    __wrap_apply_super_quick_light(3056,3184,27);
    assert(native_calls==samples+2 && flash_count==SDL_arraysize(flashes));
    project_flashes();
    assert(!flash_count && light_count==(int)SDL_arraysize(flashes));
    for(int i=0;i<light_count;i++){
        assert(sources[i][0]==480 && sources[i][1]==270);
        assert(fabsf(sources[i][2]-overall_scale*.445f)<.001f);
    }
    project_flashes();
    assert(light_count==(int)SDL_arraysize(flashes));
    printf("GL flash cameras=%d ground_misses=%d fire_misses=%d max_dx=%d max_dy=%d\n",
           samples,misses[0],misses[1],max_dx,max_dy);
    return misses[0] || misses[1];
}
