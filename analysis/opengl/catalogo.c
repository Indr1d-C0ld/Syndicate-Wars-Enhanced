// SPDX-License-Identifier: GPL-2.0-or-later
// Left-hand inspection view. Decode premultiplied sheets over a dark matte.
#include <stdio.h>
#include <stdint.h>
#include <png.h>
#include "mira.h"
enum { W=160,H=192 };
static uint8_t frame[3*H][3*W][3],sheet[384][384][4];
int main(void){
    for(int tick=0;tick<24;tick++){
        for(int p=0;p<9;p++){
            int t=tick%12;
            int k=(tick<12?SPRINT_BASE+384*p:SERVICE_BASE+96*p)+8*t+5;
            char name[128];
            snprintf(name,sizeof name,"../mods/metro/impermeabile-vga/andatura-%03d.png",k/4);
            png_image im={0};im.version=PNG_IMAGE_VERSION;
            if(!png_image_begin_read_from_file(&im,name) || im.width!=384 || im.height!=384)return 1;
            im.format=PNG_FORMAT_RGBA;
            if(!png_image_finish_read(&im,NULL,sheet,0,NULL))return 1;
            png_image_free(&im);
            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                uint8_t *in=sheet[y+192*(k/2%2)][x+10+192*(k%2)];
                for(int c=0;c<3;c++){
                    int bg=(x<2 || y<2)?7:14+c*7+y/18;
                    int col=in[c]+((255-in[3])*bg+127)/255;
                    frame[H*(p/3)+y][W*(p%3)+x][c]=col>255?255:col;
                }
            }
        }
        if(fwrite(frame,sizeof frame,1,stdout)!=1)return 1;
    }
}
