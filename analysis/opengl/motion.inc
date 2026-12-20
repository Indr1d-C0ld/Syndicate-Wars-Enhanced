// SPDX-License-Identifier: GPL-2.0-or-later
// Seven extra pose banks. Each quartet occupies one 256x256 array slice.
enum { RUN_FIRST=448, RUN_TILES=168, RUN_LAYERS=RUN_FIRST+2*RUN_TILES, FALL_TILES=96, FALL_LAYERS=RUN_LAYERS+2*FALL_TILES, LIMB_LAYERS=FALL_LAYERS+192 };
static float drop_y[384];
static int fall_on,limb_on,limb_test;
static int motion_on,motion_test;
typedef struct {
    int uid,x,z,valid,facing,turn,running,active,stopping,stage;
    Uint32 stamp,moved,start,stop,pivot;
    float travel,velocity;
    int cross,level,aimWeapon;
    Uint32 aimTime;
} Gait;
typedef struct {int uid,loss;Uint32 stamp;} Flinch;
typedef struct {
    int valid,uid,weapon,raising,raised,lowering,service;
    Uint32 seen,start;
} Handling;
static Handling hands[THINGS_LIMIT];
static Gait gait[THINGS_LIMIT];
static Flinch flinch[THINGS_LIMIT];
static void reset_motion(void){
    memset(hands,0,sizeof hands);
    memset(gait,0,sizeof gait);
    memset(flinch,0,sizeof flinch);
}
static int load_motion(const char *dir,Uint8 *buf,int kind){
    int falls=kind==1,limbs=kind==2;
    int first=limbs?1152:falls?768:96;
    int base=limbs?FALL_LAYERS:falls?RUN_LAYERS:RUN_FIRST;
    int tiles=kind?FALL_TILES:RUN_TILES;
    const char *name=limbs?"arti":falls?"caduta":"moto";
    char path[4096];
    snprintf(path,sizeof path,"%s/impermeabile-vga/%s.txt",dir,name);
    FILE *f=fopen(path,"r");
    if(!f)return 0;
    int ok=1;
    for(int k=0;k<tiles*4 && ok;k++){
        int id;
        if(falls){
            ok=fscanf(f,"%d%f",&id,drop_y+k)==2 && id==k && fabsf(drop_y[k])<1;
            continue;
        }
        Barrel *b=tips+first+k;
        ok=fscanf(f,"%d%f%f%f%f%f",&id,&b->x,&b->y,&b->angle,&b->portx,&b->porty)==6 &&
            id==k && b->x>0 && b->x<1 && b->y>0 && b->y<1 && fabsf(b->angle)<3.15f &&
            b->portx>0 && b->portx<1 && b->porty>0 && b->porty<1;
    }
    fclose(f);
    for(int k=0;k<tiles && ok;k++)for(int map=0;map<2 && ok;map++){
        snprintf(path,sizeof path,"%s/impermeabile-vga/%s%s-%03d.png",dir,map?"zone-":"",name,k);
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        ok=png_image_begin_read_from_file(&im,path);
        im.format=map?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
        ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,buf,0,NULL);
        png_image_free(&im);
        if(!ok)return 0;
        if(!map)for(int y=0;y<256;y++)for(int x=0;x<256;x++)if(buf[4*(y*256+x)+3]){
            int p=first+4*k+(x>>7)+2*(y>>7),u=(x&127)/2,v=(y&127)/2;
            for(int j=SDL_max(0,v-1);j<=SDL_min(63,v+1);j++)
                for(int i=SDL_max(0,u-1);i<=SDL_min(63,u+1);i++)coverage[p][j][i]|=1;
            coverage[p][v][u]|=2;
        }
        if(map)for(int j=0;j<4;j++)save_zones(56+first+4*k+j,buf+128*(j%2)+32768*(j/2),2);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,base+k+map*tiles,256,256,1,
                        map?GL_RED:GL_RGBA,GL_UNSIGNED_BYTE,buf);
    }
    return ok;
}
static int hurt_pose(int model,int angle,int age,int loss){
    if(age>=6 || !loss)return -1;
    int group=!model?3:model==1?0:model==2?1:2;
    int step=age==0?0:age<=2 && loss>=5?1:2;
    return 7*96+group*24+step*8+angle;
}
