// SPDX-License-Identifier: GPL-2.0-or-later
// Actor and pose maps are cleared on the CPU for every world draw. Track
// occupied spans while resolving occlusion, without scanning the maps again.
enum { SPRITE_ROWS=32, SPRITE_BANDS=(1440+SPRITE_ROWS-1)/SPRITE_ROWS };
typedef struct {int first,end;} SpriteSpan;
typedef struct {
    int w,h;
    SpriteSpan previous[SPRITE_BANDS];
    unsigned draws,errors,allocations;
    Uint64 sent,full;
} SpriteUpload;
static SpriteUpload clothing_upload,pose_upload;
static int check_uploads;

static void include_sprite_pixel(SpriteSpan *span,int x){
    if(!span->end || x<span->first)span->first=x;
    if(x>=span->end)span->end=x+1;
}

static void upload_sprite_map(SpriteUpload *map,const SpriteSpan *current,
                              const void *pixels,int w,int h){
    unsigned sent=0;
    if(map->w!=w || map->h!=h){
        // Initialise empty pixels too, including after a resolution change.
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,w,h,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,pixels);
        map->w=w;map->h=h;
        map->allocations++;
        sent=w*h;
    }else{
        glPixelStorei(GL_UNPACK_ROW_LENGTH,w);
        for(int y=0;y<h;y+=SPRITE_ROWS){
            SpriteSpan span=current[y/SPRITE_ROWS],old=map->previous[y/SPRITE_ROWS];
            // Cover the last uploaded position even if a sprite vanished,
            // moved to another band or was hidden behind a building.
            if(old.end){
                include_sprite_pixel(&span,old.first);
                include_sprite_pixel(&span,old.end-1);
            }
            if(!span.end)continue;
            int width=span.end-span.first,rows=SDL_min(SPRITE_ROWS,h-y);
            const Uint8 *src=(const Uint8 *)pixels+4*(y*w+span.first);
            glTexSubImage2D(GL_TEXTURE_2D,0,span.first,y,width,rows,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,src);
            sent+=width*rows;
        }
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    }
    memcpy(map->previous,current,sizeof map->previous);
    if(check_uploads){
        size_t bytes=(size_t)w*h*4;
        Uint8 *out=malloc(bytes);
        if(out)glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,out);
        map->errors+=!out || memcmp(out,pixels,bytes)!=0;
        free(out);
        map->draws++;
        map->sent+=4*sent;
        map->full+=bytes;
    }
}

static void report_sprite_upload(const char *name,const SpriteUpload *map){
    fprintf(stderr,"GL sprite map=%s draws=%u allocations=%u bytes=%llu full=%llu mismatches=%u\n",
            name,map->draws,map->allocations,(unsigned long long)map->sent,
            (unsigned long long)map->full,map->errors);
}
