// SPDX-License-Identifier: GPL-2.0-or-later
// Sixteen ramps, each with shadow, lower midtone, upper midtone and light.
// All entries are snapped to six bits per channel, as on a VGA DAC.
static const unsigned vga_ramps[16][4]={
    {0x000000,0x303030,0x787878,0xffffff},
    {0x040411,0x24243c,0x585874,0xc0c4e0},
    {0x040c14,0x202c38,0x4c647c,0xc4def0},
    {0x100c10,0x383038,0x746874,0xf4e4ec},
    {0x100800,0x382820,0x806454,0xf0c8a4},
    {0x100c08,0x343028,0x847c70,0xfff0d8},
    {0x0c1008,0x243020,0x60784c,0xbce888},
    {0x001008,0x0c4038,0x249878,0x88ffbc},
    {0x001018,0x045060,0x00b8c0,0x98ffff},
    {0x040820,0x143074,0x287ce0,0x90d4ff},
    {0x0c0420,0x382070,0x7844dc,0xc8acff},
    {0x180820,0x542458,0xa454bc,0xf4c0ff},
    {0x200814,0x742044,0xe03074,0xffaccc},
    {0x200404,0x78140c,0xe82414,0xffac80},
    {0x1c0800,0x882c08,0xff5c08,0xffdc74},
    {0x1c1400,0x704410,0xe88c1c,0xffffb0}
};
static GLuint vga_program,vga_tex[3];
static int vga_w,vga_h,vga_count,vga_sparks;
static GLfloat vga_source[8][4],vga_tint[8][3];
static Uint8 vga_palette[256][3],vga_index[64*64*64];
static int vga_key(const Uint8 *p){return (p[0]>>2)+64*(p[1]>>2)+4096*(p[2]>>2);}
static void vga_colors(void){
    memset(vga_index,0,sizeof vga_index);
    for(int i=0;i<256;i++){
        int j=SDL_min(2,(i%16)/5),f=i%16-j*5;
        const unsigned *r=vga_ramps[i/16]+j;
        for(int k=0;k<3;k++){
            int a=(r[0]>>(16-8*k))&255,b=(r[1]>>(16-8*k))&255;
            int value=((a*(5-f)+b*f)*63+637)/1275;
            vga_palette[i][k]=(value*255+31)/63;
        }
        vga_index[vga_key(vga_palette[i])]=i;
    }
}
// Four nearby palette candidates per colour. The fragment shader chooses
// a pair from those candidates at full RGB precision, not per LUT cell.
static void vga_candidates(Uint8 *lut){
    for(int i=0;i<64*64*64;i++){
        int r=(i&63)*4+2,g=((i>>6)&63)*4+2,b=(i>>12)*4+2;
        int best[]={1000000,1000000,1000000,1000000};
        Uint8 *ids=lut+i*4;
        for(int j=0;j<256;j++){
            int x=r-vga_palette[j][0],y=g-vga_palette[j][1],z=b-vga_palette[j][2];
            int d=3*x*x+5*y*y+2*z*z;
            if(d>=best[3])continue;
            int k=3;
            while(k>0 && d<best[k-1]){ids[k]=ids[k-1];best[k]=best[k-1];k--;}
            best[k]=d;ids[k]=j;
        }
    }
}
static const char *vga_shader=
"#version 330 core\n"
"uniform sampler2D frame,inks;uniform usampler2D picks,hud,actors,shapes;"
"uniform bool dressed,posed;uniform int count,phase;uniform vec4 lamps[8];uniform vec3 tint[8];"
"out vec4 color;"
"const int bayer[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);"
"bool sprite(ivec2 p){return (dressed && texelFetch(actors,p,0).a!=0u)||(posed && texelFetch(shapes,p,0).b!=0u);}"
"float norm2(vec3 v){return dot(v*v,vec3(.30,.50,.20));}"
"void main(){ivec2 p=ivec2(gl_FragCoord.xy),sz=textureSize(frame,0);"
"color=texelFetch(frame,p,0);p.y=sz.y-1-p.y;"
"if((texelFetch(hud,ivec2(p.x/8,p.y),0).r & (1u<<uint(p.x&7)))!=0u)return;"
"vec3 c=color.rgb;bool actor=sprite(p);float activity=0.;vec3 light=vec3(0.);"
"for(int i=0;i<count;i++){vec2 ray=lamps[i].xy-vec2(p);"
"float k=max(0.,1.-length(ray)/lamps[i].z);k=k*k*lamps[i].w;"
"activity=max(activity,k);"
"if(actor && k>.002){ivec2 stepTo=ivec2(round(ray*2./max(1.,length(ray))));"
"bool rim=!sprite(clamp(p+stepTo,ivec2(0),sz-1));"
"light+=tint[i]*k*(rim?.78:.19);}}"
"c=clamp(c+(1.-c)*min(light,vec3(.65)),0.,1.);"
"ivec3 cell=min(ivec3(c*63.999),ivec3(63));"
"uvec4 ids=texelFetch(picks,ivec2(cell.x+64*cell.y,cell.z),0);"
"vec3 samples[4];float err=2.;vec3 a=vec3(0.);"
"for(int j=0;j<4;j++){vec3 v=texelFetch(inks,ivec2(int(ids[j]),0),0).rgb;"
"samples[j]=v;float d=norm2(c-v);if(d<err){err=d;a=v;}}"
"vec3 b=a;float frac=0.;"
"for(int j=0;j<4;j++){vec3 v=samples[j]-a;float d=norm2(v);"
"float t=clamp(dot((c-a)*v,vec3(.30,.50,.20))/max(d,.000001),0.,.5);"
"float loss=norm2(c-a-t*v)+.095*d*t*(1.-t);"
"if(loss<err){err=loss;frac=t;b=samples[j];}}"
"ivec2 q=p;if(activity>.15 && !actor)q+=ivec2(phase,phase>>1);"
"float threshold=(float(bayer[(q.x&3)+4*(q.y&3)])+.5)/16.;"
"color.rgb=threshold<frac*(actor?.62:1.)?b:a;}";
static void vga_init(void){
    vga_program=0;vga_w=vga_h=0;
    if(!getenv("SWFX_GL_VGA"))return;
    vga_program=program(vert,vga_shader,0);
    if(!vga_program)return;
    Uint8 *lut=calloc(64*64*64,4);
    if(!lut){glDeleteProgram(vga_program);vga_program=0;return;}
    vga_colors();vga_candidates(lut);
    glGenTextures(3,vga_tex);
    bind2(0,vga_tex[0]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,256,1,0,GL_RGB,GL_UNSIGNED_BYTE,vga_palette);
    bind2(1,vga_tex[1]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,4096,64,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,lut);
    free(lut);
    glUseProgram(vga_program);
    sampler(vga_program,"inks",0);sampler(vga_program,"picks",1);sampler(vga_program,"frame",2);
    sampler(vga_program,"hud",3);sampler(vga_program,"actors",13);sampler(vga_program,"shapes",14);
    glUseProgram(prog);
    int unique=0;
    for(int i=0;i<256;i++)unique+=vga_index[vga_key(vga_palette[i])]==i;
    fprintf(stderr,"GL VGA palette=%d DAC=6 grid=4x4\n",unique);
}
static void vga_lamp(float x,float y,float size,int rgb,float power){
    if(!vga_program || power<.06f || size<1)return;
    int slot=vga_count;
    if(slot>=8){
        slot=0;
        for(int i=1;i<8;i++)if(vga_source[i][3]<vga_source[slot][3])slot=i;
        if(power<=vga_source[slot][3])return;
    }else vga_count++;
    GLfloat *v=vga_source[slot];
    v[0]=x;v[1]=y;v[2]=size*2.35f;v[3]=power;
    for(int k=0;k<3;k++)vga_tint[slot][k]=((rgb>>(16-8*k))&255)/255.f;
}
static void vga_present(int w,int h,int check){
    if(!vga_program || w!=sw || h!=sh)return;
    size_t bytes=(size_t)w*h*4;
    Uint8 *before=check?malloc(bytes):NULL;
    if(before)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,before);
    bind2(2,vga_tex[2]);
    if(w!=vga_w || h!=vga_h){
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        vga_w=w;vga_h=h;
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
    glUseProgram(vga_program);
    bind2(0,vga_tex[0]);bind2(1,vga_tex[1]);
    sampler(vga_program,"dressed",actors_active);
    sampler(vga_program,"posed",actors_active && shape_on && (shape_count || civil_count || car_count));
    sampler(vga_program,"phase",(render_anim_turn/512)&3);
    sampler(vga_program,"count",vga_count);
    glUniform4fv(glGetUniformLocation(vga_program,"lamps[0]"),vga_count,vga_source[0]);
    glUniform3fv(glGetUniformLocation(vga_program,"tint[0]"),vga_count,vga_tint[0]);
    glDrawArrays(GL_TRIANGLES,0,3);
    glUseProgram(prog);
    for(int i=0;i<3;i++)bind2(i,tex[i]);
    if(before){
        Uint8 *after=malloc(bytes);
        if(after){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
            if(frames==120 && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_VGA_CAPTURE")){
                SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
                if(snap){
                    for(int j=0;j<h;j++)memcpy((Uint8*)snap->pixels+j*snap->pitch,after+4*(h-1-j)*w,4*w);
                    SDL_SaveBMP(snap,"vga-sprite.bmp");SDL_FreeSurface(snap);
                }
            }
            int changed=0,invalid=0,outside=0,used=0;
            Uint8 seen[256]={0};
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int k=4*((h-1-y)*w+x),diff=memcmp(before+k,after+k,3)!=0;
                if(mask[y*mask_width+x/8]&(1<<(x%8))){invalid+=diff;continue;}
                changed+=diff;
                int key=vga_key(after+k);
                int n=vga_index[key];
                outside+=memcmp(vga_palette[n],after+k,3)!=0;
                if(!seen[n]){seen[n]=1;used++;}
            }
            fprintf(stderr,"GL VGA frame=%d changed=%d colors=%d outside=%d HUD mismatches=%d lamps=%d sparks=%d\n",
                    frames,changed,used,outside,invalid,vga_count,vga_sparks);
            free(after);
        }
        free(before);
    }
}
