// SPDX-License-Identifier: GPL-2.0-or-later
// Forecast once per simulation turn. Both the HUD and the street use
// this map without changing the planner, its budget or any street cell.
static int arc_active(void);
static struct {
    unsigned tick;
    int count;
    FireForecast next[FIRE_FORECAST_MAX];
    Uint8 cells[128*128];
} watch_plan;
static int watch_forecast(void){
    if(!env_tick)return 0;
    if(watch_plan.tick!=env_tick){
        for(int i=0;i<watch_plan.count;i++)watch_plan.cells[watch_plan.next[i].cell]=0;
        watch_plan.tick=env_tick;
        watch_plan.count=forecast_fires(watch_plan.next);
        for(int i=0;i<watch_plan.count;i++)watch_plan.cells[watch_plan.next[i].cell]=1;
    }
    return watch_plan.count;
}
// A burning cell blocks entry up to, but not including, its burnout
// turn. A recently cooled tile can still be slow or otherwise obstructed.
enum { WATCH_FLAME=45, WATCH_RISK, WATCH_CLEAR };
static int watch_phase(int cell,int mode,int *turns){
    if(!mode || !street[cell].fire)return 0;
    unsigned age=env_tick-street[cell].fire,duration=burn_time();
    if(age>=duration+FIRE_HORIZON)return 0;
    if(age>=duration){
        if(!street_open(cell))return 0;
        *turns=0;
        return WATCH_CLEAR;
    }
    *turns=duration-age;
    return mode==2 && *turns>FIRE_HORIZON?0:WATCH_FLAME;
}
// Keep a separate upload. No monitor mark can displace debris, smoke,
// active arrows, a preview dot or a numbered destination.
static struct {
    unsigned tick;
    int mode,count,flames,risks,charged,clear,rough;
    Billboard marks[2*STREET_FIRE_LIMIT+FIRE_FORECAST_MAX];
} watch_view;
static void watch_mark(int k,int kind,int turns,int extra){
    if(watch_view.count>=(int)SDL_arraysize(watch_view.marks))return;
    int x=k%128*256+128,z=k/128*256+128;
    if(abs(x-engn_xc)>6656 || abs(z-engn_zc)>6656)return;
    struct ShEnginePoint p=project_piece((PanelPoint){x,ground_height(x,z)+5,z});
    // Reserve a dark gutter between the 3x5 digit strokes and the rim.
    int high=hi_h>=900;
    int w=kind==WATCH_RISK?(high?22:15):(high?18:12);
    int h=kind==WATCH_RISK?(high?16:11):w;
    if(p.X<-w || p.Y<-h || p.X>=hi_w+w || p.Y>=hi_h+h)return;
    int rgb=kind==WATCH_FLAME?0xff5945:kind==WATCH_RISK?0xffbf22:0x42ffdc;
    if(kind==WATCH_FLAME)watch_view.flames++;
    if(kind==WATCH_RISK){watch_view.risks++;watch_view.charged+=extra;}
    if(kind==WATCH_CLEAR){watch_view.clear++;watch_view.rough+=extra;}
    watch_view.marks[watch_view.count++]=(Billboard){{p.X,p.Y,w,h},
        {(rgb>>16)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1.f},
        {kind,0,turns+(extra?128:0),SDL_clamp(125+p.Depth/48,2,254)}};
}
static void prepare_fire_watch(void){
    int mode=fire_watch_mode;
    // The London drill isolates the last twelve turns on one sample.
    if(env_test && getenv("SWFX_WATCH_TEST"))mode=env_tick==90?2:1;
    if(!mode || !env_tick || !city_allowed() || !arc_active())return;
    watch_view=(typeof(watch_view)){.tick=env_tick,.mode=mode};
    int cx=engn_xc>>8,cz=engn_zc>>8;
    for(int z=SDL_max(1,cz-25);z<=SDL_min(126,cz+25);z++)
    for(int x=SDL_max(1,cx-25);x<=SDL_min(126,cx+25);x++){
        int k=128*z+x,turns=0;
        int kind=watch_phase(k,mode,&turns);
        if(kind)watch_mark(k,kind,turns,kind==WATCH_CLEAR && street[k].rubble);
    }
    int count=watch_forecast();
    for(int i=0;i<count;i++){
        FireForecast f=watch_plan.next[i];
        watch_mark(f.cell,WATCH_RISK,f.delay,f.charged);
    }
}
// Regression snapshots are tied to the simulation tick of the terrain,
// even if the native game advances before swap.
static int watch_sample(unsigned tick){
    return tick==14 || tick==26 || tick==60 || tick==90 || tick==100 ||
           tick==116 || tick==124 || tick==136;
}
static void draw_fire_watch_marks(int w,int h){
    static unsigned checked;
    int test=env_test && getenv("SWFX_WATCH_TEST") && watch_sample(watch_view.tick) && checked!=watch_view.tick;
    if(!watch_view.count && !test)return;
    size_t bytes=(size_t)w*h*4;
    Uint8 *before=test?malloc(bytes):NULL;
    if(before)glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,before);
    for(int i=0;i<watch_view.count;i+=64){
        int n=SDL_min(watch_view.count-i,64);
        glUniform4fv(glGetUniformLocation(plume_program,"data[0]"),n*3,watch_view.marks[i].xywh);
        glDrawArrays(GL_TRIANGLES,0,n*6);
    }
    if(before){
        Uint8 *after=malloc(bytes);
        if(after){
            checked=watch_view.tick;
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,after);
            int changed=0,hud=0;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                int j=4*((h-1-y)*w+x);
                if(!memcmp(before+j,after+j,3))continue;
                changed++;
                hud+=!!(mask[y*mask_width+x/8]&(1u<<(x&7)));
            }
            fprintf(stderr,"GL watch tick=%u mode=%d flame=%d risk=%d charged=%d clear=%d rough=%d pixels=%d HUD mismatches=%d\n",
                watch_view.tick,watch_view.mode,watch_view.flames,watch_view.risks,watch_view.charged,
                watch_view.clear,watch_view.rough,changed,hud);
            free(after);
        }
        free(before);
    }
}
static void capture_fire_watch(int w,int h){
    static unsigned saved;
    if(!watch_sample(watch_view.tick) || saved==watch_view.tick)return;
    saved=watch_view.tick;
    SDL_Surface *pic=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
    if(pic){
        char path[40];
        snprintf(path,sizeof path,"fuoco-%03u.bmp",saved);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pic->pixels);
        SDL_SaveBMP(pic,path);SDL_FreeSurface(pic);
    }
}
