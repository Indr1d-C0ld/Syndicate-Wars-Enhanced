// SPDX-License-Identifier: GPL-2.0-or-later
// Compare the visible scene immediately before and after the hidden 2x pass.
// The VGA pass that follows may dither the four copies of a pixel differently.
static int scope_hud(int x,int y,int h){
    return mask[(h-1-y)*mask_width+x/8]&(1u<<(x&7));
}
static void probe_scope(int w,int h){
    size_t bytes=(size_t)w*h*4;
    Uint8 *before=malloc(bytes),*after=malloc(bytes);
    if(before && after)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,before);
    ocular_pass(w,h,3);
    if(before && after){
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
        unsigned scene_pixels=0,reticle=0,hud=0,blocked=0,wrong=0;
        double radius=h*.19;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int k=4*(y*w+x);
            double dx=x+.5-w*.5,dy=y+.5-h*.5;
            double distance2=dx*dx+dy*dy;
            const Uint8 *expected=before+k;
            if(scope_hud(x,y,h))hud++;
            else if(distance2<=(radius+1)*(radius+1)){
                int sx=(int)(w*.5+dx*.5),sy=(int)(h*.5+dy*.5);
                if(scope_hud(sx,sy,h))blocked++;
                else if(distance2>(radius-1)*(radius-1) ||
                    ((fabs(dx)<1 || fabs(dy)<1) && distance2>(radius-14)*(radius-14))){
                    reticle++;
                    wrong+=abs(after[k]-92)>1 || after[k+1]!=255 || abs(after[k+2]-227)>1;
                    continue;
                }else{
                    scene_pixels++;
                    expected=before+4*(sy*w+sx);
                }
            }
            wrong+=memcmp(expected,after+k,3)!=0;
        }
        fprintf(stderr,"GL scope frame=%d scene=%u reticle=%u hud=%u blocked=%u mismatches=%u\n",
            frames,scene_pixels,reticle,hud,blocked,wrong);
    }
    free(after);free(before);
}
