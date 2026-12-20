// SPDX-License-Identifier: GPL-2.0-or-later
// Store trimmed RGBA + region blocks in RAM. Only poses used by the current
// scene need a full GPU slice. Slots are pinned until the draw list finishes.
enum { STEP_BASE=1680, STEP_SLOTS=128, STEP_LAYERS=STEP_BASE+2*STEP_SLOTS };
typedef struct {int x,y,w,h; Uint8 *pixels;} StepImage;
static StepImage step_images[STEP_COUNT];
// The extension is decoded on demand. Uploaded GL tiles own their data.
// Retain at most 128 additional CPU sheets, even across a long mission.
static char aim_dir[4096];
static int aim_sheets[128];
static unsigned aim_cursor;
static void release_sheet(int sheet){
    for(int j=0;j<4;j++){
        StepImage *s=step_images+sheet*4+j;
        free(s->pixels);s->pixels=NULL;
    }
}
static struct {unsigned tick;int key;} step_slots[STEP_SLOTS];
static void free_steps(void){
    for(int i=0;i<STEP_COUNT;i++){free(step_images[i].pixels);step_images[i].pixels=NULL;}
    memset(step_slots,0,sizeof step_slots);
    memset(aim_sheets,0,sizeof aim_sheets);aim_cursor=0;
}
static int read_step_sheet(const char *dir,int sheet,Uint8 *buf){
    for(int map=0;map<2;map++){
        char path[4096];
        snprintf(path,sizeof path,"%s/impermeabile-vga/%sandatura-%03d.png",dir,map?"zone-":"",sheet);
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        int ok=png_image_begin_read_from_file(&im,path);
        im.format=map?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
        ok=ok && im.width==384 && im.height==384 &&
            png_image_finish_read(&im,NULL,buf+map*384*384*4,0,NULL);
        png_image_free(&im);
        if(!ok)return 0;
    }
    for(int j=0;j<4;j++){
        int k=4*sheet+j,p=STEP_FIRST+k,offset=(j%2)*192+(j/2)*192*384;
        Uint8 *rgba=buf+4*offset,*zones=buf+384*384*4+offset;
        int l=192,r=-1,t=192,b=-1;
        for(int y=0;y<192;y++)for(int x=0;x<192;x++){
            int xy=y*384+x;
            if(x%3==1 && y%3==1)body_zones[56+p][y/3][x/3]=zones[xy]&135;
            if(!rgba[4*xy+3])continue;
            l=SDL_min(l,x);r=SDL_max(r,x);t=SDL_min(t,y);b=SDL_max(b,y);
            coverage[p][y/3][x/3]|=2;
        }
        if(l<1 || t<1 || r>=191 || b>=191 || r<l)return 0;
        for(int y=0;y<64;y++)for(int x=0;x<64;x++)if(coverage[p][y][x]&2)
            for(int v=SDL_max(0,y-1);v<=SDL_min(63,y+1);v++)
                for(int u=SDL_max(0,x-1);u<=SDL_min(63,x+1);u++)coverage[p][v][u]|=1;
        int w=r-l+1,h=b-t+1;
        Uint8 *data=malloc(5*w*h);
        if(!data)return 0;
        step_images[k]=(StepImage){l,t,w,h,data};
        for(int y=0;y<h;y++){
            int start=(t+y)*384+l;
            memcpy(data+4*y*w,rgba+4*start,4*w);
            memcpy(data+4*w*h+y*w,zones+start,w);
        }
    }
    return 1;
}
static int load_steps(const char *dir){
    free_steps();
    if(strlen(dir)>=sizeof aim_dir-80)return 0;
    strcpy(aim_dir,dir);
    for(int batch=0;batch<=LAST_BATCH;batch++){
        char path[4096];
        snprintf(path,sizeof path,"%s/impermeabile-vga/andatura-%d.txt",dir,batch);
        FILE *f=fopen(path,"r");
        if(!f)return 0;
        int first=batch>=34?STRAFE_BASE+(batch-34)*576:batch>=25?SPRINT_BASE+(batch-25)*384:
            batch==24?SERVICE_BASE:batch==23?ROTOR_BASE:batch>=14?CROSS_BASE+(batch-14)*576:batch==13?5832:batch==12?5760:batch<3?batch*320:batch==3?960:2112+(batch-4)*384;
        int count=batch>=34?576:batch>=25?384:batch==24?864:batch==23?512:batch>=14?576:batch==13?96:batch==12?72:batch==11?960:batch<3?320:batch==3?1152:384;
        for(int k=first;k<first+count;k++){
            int id;
            Barrel *b=tips+STEP_FIRST+k;
            if(fscanf(f,"%d%f%f%f%f%f",&id,&b->x,&b->y,&b->angle,&b->portx,&b->porty)!=6 ||
               id!=k || !(b->x>0 && b->x<1 && b->y>0 && b->y<1 && fabsf(b->angle)<3.15f &&
                          b->portx>0 && b->portx<1 && b->porty>0 && b->porty<1)){
                fclose(f);return 0;
            }
        }
        fclose(f);
    }
    Uint8 *buf=malloc(384*384*5);
    if(!buf)return 0;
    int ok=1;
    for(int k=0;k<CROSS_BASE/4 && ok;k++)ok=read_step_sheet(dir,k,buf);
    free(buf);
    if(!ok)free_steps();
    return ok;
}
static int cache_step(int key){
    int slot=-1;
    for(int i=0;i<STEP_SLOTS;i++){
        if(step_slots[i].key==key+1){step_slots[i].tick=crowd_tick;return i;}
        if(step_slots[i].tick!=crowd_tick && (slot<0 || step_slots[i].tick<step_slots[slot].tick))slot=i;
    }
    if(slot<0)return -1;
    if(key>=CROSS_BASE && !step_images[key].pixels){
        static Uint8 scratch[384*384*5];
        int sheet=key/4;
        if(!read_step_sheet(aim_dir,sheet,scratch)){release_sheet(sheet);return -1;}
        int *old=&aim_sheets[aim_cursor++%128];
        if(*old)release_sheet(*old);
        *old=sheet;
    }
    StepImage s=step_images[key];
    static Uint8 data[192*192*4],zone[192*192];
    memset(data,0,sizeof data);memset(zone,0,sizeof zone);
    for(int y=0;y<s.h;y++){
        int at=(y+s.y)*192+s.x;
        memcpy(data+4*at,s.pixels+4*y*s.w,4*s.w);
        memcpy(zone+at,s.pixels+4*s.w*s.h+y*s.w,s.w);
    }
    glActiveTexture(GL_TEXTURE15);glBindTexture(GL_TEXTURE_2D_ARRAY,shape_art);
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,STEP_BASE+STEP_SLOTS+slot,192,192,1,GL_RED,GL_UNSIGNED_BYTE,zone);
    for(int level=0,n=192;level<=4;level++,n/=2){
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,level,0,0,STEP_BASE+slot,n,n,1,GL_RGBA,GL_UNSIGNED_BYTE,data);
        if(level==4)break;
        for(int y=0;y<n/2;y++)for(int x=0;x<n/2;x++)for(int c=0;c<4;c++){
            int q=4*(2*y*n+2*x)+c;
            data[4*(y*(n/2)+x)+c]=(data[q]+data[q+4]+data[q+4*n]+data[q+4*n+4]+2)/4;
        }
    }
    step_slots[slot].key=key+1;step_slots[slot].tick=crowd_tick;
    return slot;
}
