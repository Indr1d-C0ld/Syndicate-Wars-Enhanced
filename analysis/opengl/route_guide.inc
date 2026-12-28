// SPDX-License-Identifier: GPL-2.0-or-later
// Drawing either view is read-only. The explicit alternate-route command
// queues a request for the simulation, never a search in the input loop.
enum { GUIDE_SINGLE=1, GUIDE_SQUAD=2 };
static const Route *guided_order(struct Thing *t){
    if(!guide_enabled || !city_allowed() || !t || t->ThingOffset<=0 || t->ThingOffset>=THINGS_LIMIT)return NULL;
    const Route *r=routes+t->ThingOffset;
    if(!r->next || r->target || !route_valid(t,r))return NULL;
    return r;
}
// A slot may be occupied by another agent or receive a new order during
// the display interval. Only show a result while its route is still live.
static int guide_report(int a,RouteReport *out){
    if(!guide_enabled || (guide_enabled==GUIDE_SINGLE && controlled_agent()!=a))return 0;
    struct Thing *t=arc_person(a);
    const Route *r=guided_order(t);
    if(!r)return 0;
    if(r->alternative){
        *out=(RouteReport){.state=ROUTE_QUEUED,.tick=env_tick};
        return 1;
    }
    const RouteReceipt *note=guide_reports+a;
    if(note->route!=r || note->uid!=r->uid || note->until!=r->until ||
       env_tick-note->report.tick>=REPORT_TURNS || nav_dist(note->goal,r->goal)>=1 ||
       fire_ahead(nav_pos(t),r))return 0;
    *out=note->report;
    return 1;
}
static int guide_key(const SDL_KeyboardEvent *key){
    int mod=key->keysym.mod;
    if(key->type!=SDL_KEYDOWN || key->keysym.sym!=SDLK_F7 ||
       !(mod&(KMOD_CTRL|KMOD_SHIFT)) || (mod&(KMOD_ALT|KMOD_GUI|KMOD_MODE)) ||
       !city_allowed() || !arc_active())return 0;
    if((mod&KMOD_CTRL) && (mod&KMOD_SHIFT)){
        int a=controlled_agent();
        struct Thing *t=a<0?NULL:arc_person(a);
        if(!guided_order(t))return 0;
        if(!key->repeat){
            guide_reports[a]=(RouteReceipt){0};
            routes[t->ThingOffset].alternative=1;
        }
        return 1;
    }
    int mode=mod&KMOD_CTRL?GUIDE_SQUAD:GUIDE_SINGLE;
    if(!key->repeat)guide_enabled=guide_enabled==mode?0:mode;
    return 1;
}
typedef struct {NavPoint pos,towards;} GuideMark;
enum { GUIDE_LIMIT=64 };
// Read the same cell as city_stride, including debris from a collapse
// after the order was issued. Never cache surface state in the route.
static int guide_rubble(NavPoint pos){
    int k=city_index(pos.x,pos.z);
    return k && street[k].rubble;
}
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
// Reserve the endpoints first. Redistribute unused arrow slots from
// short paths and sample long paths end to end within one GPU batch.
typedef struct {GuideMark marks[GUIDE_LIMIT];int count,quota;} GuideLine;
static int guide_budget(GuideLine lines[4],int capacity){
    int used=0,needed=0;
    for(int i=0;i<4;i++){
        lines[i].quota=0;
        needed+=lines[i].count>0;
    }
    int limit=SDL_min(capacity,GUIDE_LIMIT);
    if(limit<needed)return 0;
    for(int step=0;step<GUIDE_LIMIT && used<limit;step++){
        int before=used;
        for(int i=0;i<4 && used<limit;i++)if(step<lines[i].count){
            lines[i].quota++;used++;
        }
        if(used==before)break;
    }
    return used;
}
static int guide_index(const GuideLine *line,int i){
    return i?i*(line->count-1)/(line->quota-1):0;
}
// Centre adjacent numbers on a shared destination, keeping every slot legible.
static float guide_shift(const GuideLine lines[4],int a){
    int offset=0;
    for(int i=0;i<4;i++)if(i!=a && lines[i].quota &&
        nav_dist(lines[i].marks[0].pos,lines[a].marks[0].pos)<1)offset+=i<a?1:-1;
    return offset;
}
// Only set by the hidden four-sector drill.
static const Route *guide_demo;
static const int *guide_ids;
static int guide_squad_demo;
static int collect_guides(GuideLine lines[4],int squad){
    int demo=guide_demo && verify && getenv("SWFX_GL_HIDDEN");
    int direct=demo?career_slot(things+guide_ids[3]):controlled_agent(),mask=0;
    for(int a=0;a<4;a++){
        lines[a].count=0;
        if(!squad && a!=direct)continue;
        struct Thing *t=arc_person(a);
        if(!t)continue;
        const Route *r=NULL;
        if(demo){
            // Formation order is unrelated to the native HUD slot number.
            for(int i=0;i<4;i++)if(t->ThingOffset==guide_ids[i])r=guide_demo+i;
            if(frames==60 && squad)fprintf(stderr,"GL guide slot=%d actor=%d\n",a+1,t->ThingOffset);
        }else r=guided_order(t);
        if(!r)continue;
        lines[a].count=guide_marks(r,nav_pos(t),lines[a].marks);
        if(lines[a].count)mask|=1<<a;
    }
    return mask;
}
static void draw_route_guide(void){
    if(!guide_enabled && !guide_demo)return;
    int squad=guide_demo?guide_squad_demo:guide_enabled==GUIDE_SQUAD;
    GuideLine lines[4];
    int mask=collect_guides(lines,squad);
    if(!mask || !guide_budget(lines,SDL_arraysize(motes)-fx_count))return;
    static const int colors[]={0x42ffef,0xffc442,0xff84e6,0xb5ff62};
    // Three bits per row, top row in the least significant octal digit.
    static const int digits[]={072232,071747,074747,044755};
    float size=SDL_clamp(overall_scale*.078f,5.f,11.f);
    int start=fx_count,rough=0;
    for(int a=0;a<4;a++){
        const GuideLine *line=lines+a;
        for(int i=1;i<line->quota;i++){
            int index=guide_index(line,i);
            const GuideMark *mark=line->marks+index;
            struct ShEnginePoint p=guide_project(mark->pos),q=guide_project(mark->towards);
            if(q.X==p.X && q.Y==p.Y)continue;
            fx_depth=SDL_clamp(125+p.Depth/48,2,254);
            float pulse=.80f+.18f*cosf(((env_tick+6*index)%32)*.19634954f);
            int slow=guide_rubble(mark->pos);
            float radius=slow?size*1.22f:size;
            mote(p.X,p.Y,radius,radius,42,atan2f(q.Y-p.Y,q.X-p.X),slow,squad?colors[a]:colors[0],slow?1.f:pulse);
            rough+=slow;
        }
    }
    int visible=0;
    for(int a=0;a<4;a++)if(lines[a].quota){
        struct ShEnginePoint p=guide_project(lines[a].marks[0].pos);
        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        int before=fx_count;
        if(squad){
            float radius=size>=8?15:10;
            mote(p.X+guide_shift(lines,a)*radius,p.Y,radius,radius,43,0,digits[a],colors[a],1.f);
        }else mote(p.X,p.Y,size*1.65f,size*1.65f,43,0,0,0xffd44a,1.f);
        if(fx_count>before)visible|=1<<a;
    }
    if(guide_squad_demo && (frames==60 || frames==120 || frames==180))
        fprintf(stderr,"GL squad guide frame=%d routes=%x badges=%x marks=%d\n",frames,mask,visible,fx_count-start);
    if(guide_demo && (frames==60 || frames==120 || frames==180))
        fprintf(stderr,"GL rubble guide frame=%d warnings=%d\n",frames,rough);
    fx_depth=0;
}
