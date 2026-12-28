// SPDX-License-Identifier: GPL-2.0-or-later
// Read-only guidance for the player under direct control. No search here.
static int guide_key(const SDL_KeyboardEvent *key){
    int mod=key->keysym.mod;
    if(key->type!=SDL_KEYDOWN || key->keysym.sym!=SDLK_F7 || !(mod&KMOD_SHIFT) ||
       (mod&(KMOD_CTRL|KMOD_ALT|KMOD_GUI|KMOD_MODE)) || !city_allowed() || !arc_active())return 0;
    if(!key->repeat)guide_enabled=!guide_enabled;
    return 1;
}
static const Route *guided_order(struct Thing *t){
    if(!guide_enabled || !city_allowed() || !t || t->ThingOffset<=0 || t->ThingOffset>=THINGS_LIMIT)return NULL;
    const Route *r=routes+t->ThingOffset;
    if(!r->next || r->target || !route_valid(t,r))return NULL;
    return r;
}
typedef struct {NavPoint pos,towards;} GuideMark;
enum { GUIDE_LIMIT=64 };
// Walk backwards from the destination to anchor the spacing as the agent
// advances. Hide stale guidance if fire has spread onto a later leg.
static int guide_marks(const Route *r,NavPoint here,GuideMark *out){
    if(!r || r->next<1 || r->next>r->count || r->count>LEG_N)return 0;
    NavPoint from=here;
    float total=0;
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        if(!nav_cells_clear(from,to))return 0;
        total+=nav_dist(from,to);
        from=to;
    }
    out[0]=(GuideMark){from,from};
    int count=1;
    float spacing=SDL_max(82.f,total/(GUIDE_LIMIT-1)),offset=spacing;
    for(int i=0;i<r->next;i++){
        NavPoint to=i+1<r->next?r->path[i+1]:here;
        float len=nav_dist(from,to);
        while(len>0 && offset<=len && count<GUIDE_LIMIT){
            float f=offset/len;
            NavPoint p={from.x+(to.x-from.x)*f,from.z+(to.z-from.z)*f};
            if(nav_dist(p,here)>56)out[count++]=(GuideMark){p,from};
            offset+=spacing;
        }
        offset-=len;
        from=to;
    }
    return count;
}
static struct ShEnginePoint guide_project(NavPoint p){
    return project_piece((PanelPoint){p.x,ground_height(p.x,p.z)+5,p.z});
}
// Only set by the hidden four-sector drill.
static const Route *guide_demo;
static void draw_route_guide(void){
    if(!guide_enabled && !guide_demo)return;
    const Route *r;
    struct Thing *t;
    if(guide_demo && verify && getenv("SWFX_GL_HIDDEN")){
        r=guide_demo;t=things+49;
    }else{
        int a=controlled_agent();
        if(a<0)return;
        t=arc_person(a);r=guided_order(t);
    }
    if(!r)return;
    GuideMark marks[GUIDE_LIMIT];
    int n=guide_marks(r,nav_pos(t),marks);
    if(fx_count+n>(int)SDL_arraysize(motes))return;
    float size=SDL_clamp(overall_scale*.078f,5.f,11.f);
    for(int i=0;i<n;i++){
        struct ShEnginePoint p=guide_project(marks[i].pos);
        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        if(!i)mote(p.X,p.Y,size*1.65f,size*1.65f,43,0,0,0xffd44a,1.f);
        else{
            struct ShEnginePoint q=guide_project(marks[i].towards);
            if(q.X==p.X && q.Y==p.Y)continue;
            float pulse=.80f+.18f*cosf(((env_tick+6*i)%32)*.19634954f);
            mote(p.X,p.Y,size,size,42,atan2f(q.Y-p.Y,q.X-p.X),0,0x42ffef,pulse);
        }
    }
    fx_depth=0;
}
