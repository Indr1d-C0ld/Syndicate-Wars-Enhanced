// SPDX-License-Identifier: GPL-2.0-or-later
// A second map keeps the original draw intact for selection and diagnostics.
// pose's top bit records whether the old sprite covered this pixel.
typedef struct {Uint8 u,v,pose,bg;} Shape;
static Shape *shapes;
static Uint8 *after_shape;
static GLuint shape_map,shape_art;
// Low seven bits of pose select this draw, not a shared animation frame.
// Each entry carries the frame plus the agent's own installed UMod bits.
static int shape_count,civil_count,car_count;
static GLint identities[128];
static const struct Thing *coat_owner[128];
#include "weapon.h"
#include "crowd.inc"
enum { GUN_FIRST=CIV_FIRST+CIV_SLOTS/4 };
static int held_model(int weapon){
    switch(weapon){
    case WEP_UZI:return 1;
    case WEP_MINIGUN:case WEP_RAP:case WEP_FLAMER:case WEP_LONGRANGE:return 2;
    case WEP_LASER:return 3;
    case WEP_BEAM:case WEP_ELLASER:return 4;
    case WEP_QDEVASTATOR:return 5;
    default:return 0;
    }
}
static int brace_test,brace_fixture;
static int brace_pose(const struct Thing *,int,int,int);
#include "combat.inc"
#include "idle.inc"
static unsigned citizen_style(const struct Thing *t){
    unsigned k=((unsigned)t->U.UPerson.UniqueID<<16)|(Uint16)t->ThingOffset;
    return mix_citizen(k);
}
// A later shadow changes indices without occluding the body.
static void shape_shadow(int i,Uint8 before,Uint8 after){
    if(actors_active && native_heat && !actors[i].layer && actors[i].u && actors[i].index==before)
        actors[i].index=after;
    if(actors_active && shape_count && shapes[i].pose && after_shape[i]==before)
        after_shape[i]=after;
}
static void load_shapes(const char *dir){
    if(!getenv("SWFX_GL_SHAPES") || !skin_count)return;
    const char *folder=citizen_vga?"impermeabile-vga":"impermeabile";
    const size_t bytes=256*256*4;
    Uint8 *image=malloc(bytes);
    if(!image)return;
    glGenTextures(1,&shape_map);glGenTextures(1,&shape_art);
    glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_2D_ARRAY,shape_art);
    GLint limit=0;
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&limit);
    int extended=citizen_vga && limit>=COMBAT_FIRST+2*COMBAT_COUNT;
    int layers=extended && limit>=STEP_LAYERS?STEP_LAYERS:extended && limit>=IDLE_LAYERS?IDLE_LAYERS:extended && limit>=LIMB_LAYERS?LIMB_LAYERS:extended && limit>=FALL_LAYERS?FALL_LAYERS:extended && limit>=RUN_LAYERS?RUN_LAYERS:extended?COMBAT_FIRST+2*COMBAT_COUNT:citizen_vga?COMBAT_FIRST:GUN_FIRST;
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,256,256,layers,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    for(int k=0;k<56;k++){
        char file[4096];
        int n=snprintf(file,sizeof file,"%s/%s/sagoma-%d.png",dir,folder,k<48?k+1:273+k-48);
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        int ok=n>0 && n<(int)sizeof file && png_image_begin_read_from_file(&im,file);
        im.format=PNG_FORMAT_RGBA;
        ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,image,0,NULL);
        png_image_free(&im);
        if(!ok){fprintf(stderr,"GL sagome: PNG 256x256 richiesto, %s\n",file);free(image);return;}
        for(size_t i=0;i<bytes;i+=4)for(int c=0;c<3;c++)
            image[i+c]=(image[i+c]*image[i+3]+127)/255;
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,k,256,256,1,GL_RGBA,GL_UNSIGNED_BYTE,image);
        for(int m=0;citizen_vga && m<2;m++){
            n=snprintf(file,sizeof file,"%s/%s/arma%d-%d.png",dir,folder,m,k<48?k+1:273+k-48);
            im=(png_image){0};im.version=PNG_IMAGE_VERSION;
            ok=n>0 && n<(int)sizeof file && png_image_begin_read_from_file(&im,file);
            im.format=PNG_FORMAT_RGBA;
            ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,image,0,NULL);
            png_image_free(&im);
            if(!ok){fprintf(stderr,"GL arma mancante %s\n",file);free(image);return;}
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,GUN_FIRST+56*m+k,256,256,1,GL_RGBA,GL_UNSIGNED_BYTE,image);
        }
        // Second half contains unfiltered body-region IDs, one per texel.
        n=snprintf(file,sizeof file,"%s/%s/zone-%d.png",dir,folder,k<48?k+1:273+k-48);
        im=(png_image){0};im.version=PNG_IMAGE_VERSION;
        ok=n>0 && n<(int)sizeof file && png_image_begin_read_from_file(&im,file);
        im.format=PNG_FORMAT_GRAY;
        ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,image,0,NULL);
        png_image_free(&im);
        if(!ok){fprintf(stderr,"GL sagome: mappa mancante %s\n",file);free(image);return;}
        save_zones(k,image,4);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,k+56,256,256,1,GL_RED,GL_UNSIGNED_BYTE,image);
    }
    combat_on=extended && load_combat(dir,image);
    combat_test=combat_on && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_COMBAT_TEST");
    reset_motion();
    memset(mechanisms,0,sizeof mechanisms);
    motion_on=combat_on && layers>=RUN_LAYERS && load_motion(dir,image,0);
    memset(worn,0,sizeof worn);
    fall_on=motion_on && layers>=FALL_LAYERS && load_motion(dir,image,1);
    limb_on=fall_on && layers>=LIMB_LAYERS && load_motion(dir,image,2);
    limb_test=limb_on && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_LIMB_TEST");
    remnant_test=limb_test && getenv("SWFX_REMNANT_TEST");
    reaction_test=remnant_test && getenv("SWFX_REACTION_TEST");
    idle_on=limb_on && layers>=IDLE_LAYERS && load_idle(dir,image);
    step_on=idle_on && layers>=STEP_LAYERS && load_steps(dir);
    step_test=step_on && combat_test && getenv("SWFX_STEP_TEST");
    ballistic_test=step_test && getenv("SWFX_BALLISTIC_TEST");
    aim_test=step_test && getenv("SWFX_AIM_TEST")?SDL_clamp(atoi(getenv("SWFX_AIM_TEST")),1,4):0;
    handling_test=step_test && getenv("SWFX_HANDLE_TEST");
    if(step_on)fprintf(stderr,"GL stride poses=%d slots=%d test=%d\n",STEP_COUNT,STEP_SLOTS,step_test);
    idle_test=idle_on && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_IDLE_TEST");
    if(idle_on)fprintf(stderr,"GL idle poses=128 test=%d\n",idle_test);
    if(limb_on)fprintf(stderr,"GL limbs poses=384 test=%d\n",limb_test);
    wear_test=fall_on && verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_WEAR_TEST");
    skid_test=wear_test && getenv("SWFX_SKID_TEST");
    if(fall_on)fprintf(stderr,"GL falls poses=384 test=%d\n",wear_test);
    motion_test=combat_test && motion_on && getenv("SWFX_RUN_TEST");
    if(motion_on)fprintf(stderr,"GL motion running=576 impact=96\n");
    if(citizen_vga)fprintf(stderr,"GL combat poses=%d layers=%d\n",combat_on?COMBAT_COUNT:0,layers);
    free(image);glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    memset(crowd_cache,0,sizeof crowd_cache);
    shapes=calloc(2560*1440,sizeof *shapes);after_shape=malloc(2560*1440);
    shape_on=shapes && after_shape && glGetError()==GL_NO_ERROR;
    fprintf(stderr,"GL sagome layers=%d size=256\n",shape_on?56:0);
}
static int service_frame(const struct Thing *,int);
static int mark_shape(struct SortSprite s,const struct Thing *t,int civil,unsigned key){
    int pose=0,phase=-1,weapon=t->U.UPerson.CurrentWeapon;
    int firing=civil?-1:combat_pose(t,s.Angle,&weapon);
    if(civil){
        phase=citizen_phase(t->SubType,s);
        if(phase<0 || shape_count>=119)return 0;
        int guard=brace_pose(t,1,s.Angle,0);
        if(guard>=0)phase=guard+16*phase;
    }else{
        if(s.Frame>=1 && s.Frame<=48 && s.Angle==(s.Frame-1)/6)pose=s.Frame;
        if(s.Frame>=273 && s.Frame<=280 && s.Angle==s.Frame-273)pose=49+s.Angle;
        if(!pose && firing<0)return 0;
    }
    int changed=0;
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++)
        changed+=backdrop[y*hi_w+x]!=vec_screen[y*vec_screen_width+x];
    if(!changed || shape_count>=127)return 0;
    int idle=-1;
    if(idle_on && !civil && firing<0 && s.Angle<8 && !(t->Flag&(TngF_Destroyed|TngF_InVehicle))
       && pose>=49)
        idle=idle_frame(t,s.Angle);
    if(!civil && step_on && t->Health>0 && s.Angle<8 && t->ThingOffset>0 && t->ThingOffset<THINGS_LIMIT &&
       gait[t->ThingOffset].stage<0 && (firing<768 || firing>=STEP_FIRST)){
        int phase=service_frame(t,weapon);
        if(phase>=0)firing=service_pose(weapon,phase,s.Angle);
    }
    int metal=civil?0:weapon_surface(t,weapon,&firing);
    start_wear(t,idle>=0?IDLE_ZONE+idle:firing>=0?56+firing:pose-1,civil,s.Angle);
    damage[shape_count]|=metal;
    if(idle>=0){
        damage[shape_count]|=(idle+1)<<4;
        if(idle_test && !(frames&1))fprintf(stderr,"GL breathe frame=%d slot=%d pose=%d size=%d x=%d y=%d scale=%d\n",
            frames,shape_count,idle,bh,s.X,s.Y,overall_scale);
    }
    Wear *w=civil?NULL:agent_wear(t);
    if(w && (firing<768 || firing>=STEP_FIRST))w->height=SDL_max(1,(bh*5+2)/4);
    coat_owner[shape_count]=civil?NULL:t;
    if(firing>=0)return mark_combat(s,t,firing,weapon);
    if(civil){
        int slot=crowd_pose(key,t->SubType,s.Angle,phase);
        if(slot<0)return 0;
        identities[shape_count]=CIV_FIRST+1+slot;
        crowd_drawn++;
        crowd_angles|=1u<<s.Angle;crowd_phases|=1u<<(phase<7?phase:7+(phase-7)%16);
        if(trace_actors)fprintf(stderr,"model id=%d key=%08x type=%d angle=%d phase=%d\n",t->ThingOffset,key,t->SubType,s.Angle,phase);
    }else{
        unsigned mods=costume_mods(t);
        int weapon=citizen_vga?held_model(t->U.UPerson.CurrentWeapon):0;
        identities[shape_count]=pose|(mods<<8)|(weapon<<23);
        if(trace_actors)fprintf(stderr,"coat id=%d pose=%d mods=%04x\n",t->ThingOffset,pose,mods);
    }
    shape_count++;
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
        int i=y*hi_w+x;
        Uint8 col=vec_screen[y*vec_screen_width+x],bg=backdrop[i];
        if(col==bg && (actors[i].layer || shapes[i].pose))continue;
        after_shape[i]=col;
        shapes[i]=(Shape){(2*(x-bx)+1)*128/bw,(2*(y-by)+1)*128/bh,shape_count|(bg!=col?128:0),bg};
    }
    return 1;
}
static void upload_shapes(void){
    if(!shape_on || !(shape_count || civil_count || car_count))return;
    SpriteSpan current[SPRITE_BANDS]={0};
    for(int y=0;y<hi_h;y++)for(int x=0;x<hi_w;x++){
        int i=y*hi_w+x;
        if(shapes[i].pose && after_shape[i]!=vec_screen[y*vec_screen_width+x])shapes[i]=(Shape){0};
        else if(shapes[i].pose)arc_point(i);
        else if(!shapes[i].pose && shapes[i].bg && !actors[i].layer)shapes[i]=(Shape){0};
        if(shapes[i].pose || shapes[i].bg || shapes[i].u || shapes[i].v)
            include_sprite_pixel(&current[y/SPRITE_ROWS],x);
    }
    bind2(14,shape_map);
    upload_sprite_map(&pose_upload,current,shapes,hi_w,hi_h);
}
