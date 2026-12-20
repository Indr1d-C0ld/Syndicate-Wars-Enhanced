// SPDX-License-Identifier: GPL-2.0-or-later
// Independent RGBA layers prevent mipmap bleeding across the DOS atlas.
#include <png.h>
#define MAX_MATERIALS 64
#define TILE_SIZE 256
typedef struct {int page,x,y,w,h,kind;} Material;
static Material materials[MAX_MATERIALS];
static GLuint layers;
static int attempted;
static void load_materials(void)
{
    attempted=1;
    const char *dir=getenv("SWFX_GL_PACK");
    if(!dir) return;
    char path[4096],line[512],file[128];
    if(snprintf(path,sizeof path,"%s/materiali.txt",dir)>=(int)sizeof path) return;
    FILE *f=fopen(path,"r");
    if(!f) return;
    const size_t bytes=TILE_SIZE*TILE_SIZE*4;
    Uint8 *buf=malloc(bytes*MAX_MATERIALS);
    if(!buf){fclose(f);return;}
    while(material_count<MAX_MATERIALS && fgets(line,sizeof line,f)){
        Material m={0};char tag[24]="";
        if(line[0]=='#' || line[0]=='\n') continue;
        if(sscanf(line,"%d%d%d%d%d%127s%23s",&m.page,&m.x,&m.y,&m.w,&m.h,file,tag)<6 ||
           m.page<0 || m.page>=6 || m.x<0 || m.y<0 || m.w<1 || m.h<1 ||
           m.w>256 || m.h>256 || m.x>256-m.w || m.y>256-m.h ||
           strchr(file,'/') || strchr(file,'\\') || strstr(file,"..") ||
           snprintf(path,sizeof path,"%s/%s",dir,file)>=(int)sizeof path){
            fprintf(stderr,"GL mod skipped invalid row: %s",line);continue;
        }
        static const char *names[]={"auto","vetro","cemento","metallo","neon","elettronica"};
        for(int k=1;k<=W_BOARD;k++)if(!strcmp(tag,names[k]))m.kind=k;
        png_image im={0};im.version=PNG_IMAGE_VERSION;
        int ok=png_image_begin_read_from_file(&im,path);
        im.format=PNG_FORMAT_RGBA;
        if(!ok || im.width!=TILE_SIZE || im.height!=TILE_SIZE ||
           !png_image_finish_read(&im,NULL,buf+bytes*material_count,0,NULL)){
            fprintf(stderr,"GL mod skipped %s (expected PNG 256x256)\n",file);
        }else materials[material_count++]=m;
        png_image_free(&im);
    }
    fclose(f);
    if(!material_count){free(buf);fprintf(stderr,"GL mod empty, using original textures\n");return;}
    glGenTextures(1,&layers);glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D_ARRAY,layers);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,TILE_SIZE,TILE_SIZE,material_count,
        0,GL_RGBA,GL_UNSIGNED_BYTE,buf);
    free(buf);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    GLfloat limit=1,actual=1;
    int requested=getenv("SWFX_GL_AF")?atoi(getenv("SWFX_GL_AF")):8;
    if(SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") ||
       SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic")){
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT,&limit);
        glTexParameterf(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_ANISOTROPY_EXT,SDL_clamp(requested,1,limit));
        glGetTexParameterfv(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_ANISOTROPY_EXT,&actual);
    }
    if(glGetError()!=GL_NO_ERROR){
        fprintf(stderr,"GL mod upload failed, using original textures\n");
        material_count=0;return;
    }
    fprintf(stderr,"GL mod layers=%d size=256 AF=%.0fx requested=%d max=%.0f pack=%s\n",
            material_count,actual,requested,limit,dir);
}

// All three vertices must fit a declared region. Allow one texel for the
// inclusive/exclusive upper bounds used by different generations of maps.
static int find_material(int page,struct PolyPoint **p)
{
    for(int k=0;k<material_count;k++){
        Material m=materials[k];
        if(m.page!=page)continue;
        int i=0;
        for(;i<3;i++){
            int u=p[i]->U>>16,v=p[i]->V>>16;
            if(u<m.x || v<m.y || u>m.x+m.w || v>m.y+m.h) break;
        }
        if(i==3) return k;
    }
    return -1;
}
