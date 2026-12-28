// SPDX-License-Identifier: GPL-2.0-or-later
// Compare the same completed scene with and without native heat markers.
// Repeat in normal colour to catch any interference with clothing or lighting.
static void probe_native_heat(int w,int h,int bodies){
    size_t bytes=(size_t)w*h*4;
    ActorPixel *cold=malloc(bytes);
    Uint8 *before=malloc(bytes),*after=malloc(bytes);
    if(!cold || !before || !after){free(cold);free(before);free(after);return;}
    memcpy(cold,actors,bytes);
    for(int i=0;i<w*h;i++)if(!cold[i].layer)cold[i].u=0;
    GLint active;
    glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
    bind2(13,actor_tex);
    unsigned normal=0,outside=0,missed=0,hud=0,visible_heat=0,merc=0,police=0;
    for(int thermal=0;thermal<=1;thermal++){
        sampler(prog,"thermal",thermal);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,cold);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,before);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,actors);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int i=y*w+x,k=4*((h-1-y)*w+x);
            int changed=memcmp(before+k,after+k,3)!=0;
            if(!thermal){normal+=changed;continue;}
            if(mask[y*mask_width+x/8]&(1<<(x%8))){hud+=changed;continue;}
            const ActorPixel *p=actors+i;
            if(p->layer || !p->u || p->index!=scene[i] || (bodies && shapes[i].pose)){
                outside+=changed;continue;
            }
            visible_heat++;
            merc+=p->u==SubTT_PERS_MERCENARY;
            police+=p->u==SubTT_PERS_POLICE;
            missed+=!changed || after[k]<250;
        }
    }
    sampler(prog,"thermal",0);
    glActiveTexture(active);
    fprintf(stderr,"GL thermal frame=%d native=%u mercenary=%u police=%u missed=%u outside=%u hud=%u normal=%u\n",
        frames,visible_heat,merc,police,missed,outside,hud,normal);
    free(cold);free(before);free(after);
}
