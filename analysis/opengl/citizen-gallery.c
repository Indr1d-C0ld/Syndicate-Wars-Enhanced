// SPDX-License-Identifier: GPL-2.0-or-later
// Build the offline gallery and check every combination of view and phase.
#include <stdio.h>
#include <png.h>
#include "citizen.h"
static const struct {int type; uint32_t key;} samples[]={
    {3,0x12648721},{4,0x708d964a},{5,0xd9616793},{9,0x92145d45},{10,0x4ab1690e},
    {11,0xa27d951a},{13,0x6beb3158},{14,0xab16af0e},{15,0x65b32c88},
    {3,0x27ec1342},{4,0x6ac7ed52},{5,0xdb0d65d3},{9,0xe485124b},{10,0xe5f72c03},
    {11,0x40b596c3},{13,0xe6265151},{14,0x78287199},{15,0x98318714}
};
static uint8_t atlas[56][128][18][128][4];
int main(int argc,char **argv){
    citizen_vga=argc==3 && !strcmp(argv[2],"--vga");
    if(argc!=2 && !citizen_vga)return 1;
    unsigned builds=0,ages=0,faces=0,haircuts=0;
    for(int i=0;i<18;i++){
        Citizen c=citizen_traits(samples[i].key,samples[i].type);
        builds|=1u<<c.build;ages|=1u<<c.age;faces|=1u<<c.face;haircuts|=1u<<c.hair;
        for(int angle=0;angle<8;angle++)for(int phase=0;phase<7;phase++){
            uint8_t test[128][128][4],copy[128][128][4];
            citizen_render(c,angle,phase,test);
            int visible=0;
            for(int y=0;y<128;y++){
                memcpy(atlas[angle*7+phase][y][i],cv.pixel[y],128*4);
                for(int x=0;x<128;x++)if(test[y][x][3]){
                    if(x==0 || x==127 || y==0 || y==127)return 2;
                    visible++;
                }
            }
            if(visible<500)return 3;
            citizen_render(c,angle,phase,copy);
            if(memcmp(copy,test,sizeof test))return 4;
        }
    }
    printf("poses=1008 builds=%x ages=%x faces=%x hair=%x\n",builds,ages,faces,haircuts);
    png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=18*128;im.height=56*128;
    im.format=PNG_FORMAT_RGBA;
    return !png_image_write_to_file(&im,argv[1],0,atlas,0,NULL);
}
