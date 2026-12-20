// SPDX-License-Identifier: GPL-2.0-or-later
// Encode exact RGB triplets as pal8 for the GIF muxer. Each frame carries
// its own 1024-byte BGRA table, with stable indices across the clip.
#include <stdio.h>
#include <stdint.h>
#ifndef PIXELS
#define PIXELS (576*392)
#endif
static uint8_t rgb[PIXELS*3],indices[PIXELS],palette[256][4];
static uint16_t tags[1<<24];
int main(void){
    int used=0;
    for(int k=0;k<255;k++)palette[k][3]=255;
    for(;;){
        size_t count=fread(rgb,1,sizeof rgb,stdin);
        if(!count && feof(stdin))return 0;
        if(count!=sizeof rgb)return 1;
        for(int i=0;i<PIXELS;i++){
            int r=rgb[i*3],g=rgb[i*3+1],b=rgb[i*3+2],key=r<<16|g<<8|b;
            if(!tags[key]){
                if(used==256){fprintf(stderr,"More than 256 colours in clip\n");return 2;}
                palette[used][0]=b;palette[used][1]=g;palette[used][2]=r;palette[used][3]=255;
                tags[key]=++used;
            }
            indices[i]=tags[key]-1;
        }
        if(!fwrite(indices,sizeof indices,1,stdout) || !fwrite(palette,sizeof palette,1,stdout))return 1;
    }
}
