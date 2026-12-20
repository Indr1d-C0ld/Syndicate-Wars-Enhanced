// SPDX-License-Identifier: GPL-2.0-or-later
// 16 keyframes per direction. Each full-resolution map has its own mip chain.
enum { IDLE_FIRST=LIMB_LAYERS, IDLE_COUNT=128, IDLE_LAYERS=IDLE_FIRST+4*IDLE_COUNT };
static int idle_on,idle_test;
static int load_idle(const char *dir,Uint8 *buf){
    const char *names[]={"corpo","leggera","pesante","zone"};
    for(int m=0;m<4;m++)for(int k=0;k<IDLE_COUNT;k++){
        char path[4096];
        snprintf(path,sizeof path,"%s/impermeabile-vga/attesa-%s-%03d.png",dir,names[m],k);
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        int ok=png_image_begin_read_from_file(&im,path);
        im.format=m==3?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
        ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,buf,0,NULL);
        png_image_free(&im);
        if(!ok)return 0;
        if(m==3)save_zones(IDLE_ZONE+k,buf,4);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,IDLE_FIRST+m*IDLE_COUNT+k,
                        256,256,1,m==3?GL_RED:GL_RGBA,GL_UNSIGNED_BYTE,buf);
    }
    return 1;
}
static int idle_frame(const struct Thing *t,int angle){
    unsigned key=mix_citizen(t->U.UPerson.UniqueID*37u+t->ThingOffset);
    Uint32 time=idle_test?(Uint32)frames*128:render_anim_turn;
    return 8*((time/(448u+32*(key%4))+(key>>16))%16)+angle;
}
