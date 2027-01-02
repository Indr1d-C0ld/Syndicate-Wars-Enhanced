// SPDX-License-Identifier: GPL-2.0-or-later
// Drawing either view is read-only. The explicit alternate-route command
// queues a request for the simulation, never a search in the input loop.
enum { GUIDE_SINGLE=1, GUIDE_SQUAD=2 };
static const Route *guided_order(struct Thing *t){
    if(!guide_enabled || !city_allowed() || !t || t->ThingOffset<=0 || t->ThingOffset>=THINGS_LIMIT)return NULL;
    const Route *r=routes+t->ThingOffset;
    if(!r->next || r->target || !route_valid(t,r) || debris_ahead(t,r))return NULL;
    return r;
}
// The dotted line and its estimate share the same starting point, even
// while the walker keeps moving on the active path. Recheck the edges
// without asking the planner for another route or changing the order.
static int sketch_clear(struct Thing *t,const Route *sketch){
    if(sketch->count<1 || sketch->count>LEG_N || sketch->next!=sketch->count)return 0;
    NavPoint from=sketch->prior;
    for(int i=sketch->count-1;i>=0;i--){
        int via;
        if(nav_edge(t,from,sketch->path[i],&via)<0)return 0;
        from=sketch->path[i];
    }
    return 1;
}
// A slot may be occupied by another agent or receive a new order during
// the display interval. Only show a result while its route is still live.
static int guide_status(int a,RouteReport *out){
    if(!guide_enabled || (guide_enabled==GUIDE_SINGLE && controlled_agent()!=a))return 0;
    struct Thing *t=arc_person(a);
    const Route *r=guided_order(t);
    if(!r)return 0;
    if(r->alternative){
        *out=(RouteReport){.state=ROUTE_QUEUED,.tick=env_tick,.request=r->alternative};
        return 1;
    }
    const RouteReceipt *note=guide_reports+a;
    if(note->route!=r || note->uid!=r->uid || note->until!=r->until ||
       env_tick-note->report.tick>=REPORT_TURNS || nav_dist(note->goal,r->goal)>=1 ||
       fire_ahead(nav_pos(t),r))return 0;
    if(note->report.state==ROUTE_PREVIEW_GATE){
        // The current crossing must still be ahead. Check the proposed
        // crossing from its original start, not from the moving walker.
        int from=pending_portal(t,r);
        int to=portal_from(t,&note->sketch,note->sketch.prior);
        if(!from || from!=note->original.portal || !to || to==from)return 0;
    }
    if((note->report.state==ROUTE_PREVIEW_FLANK || note->report.state==ROUTE_PREVIEW_GATE) &&
       (!sketch_clear(t,&note->sketch) || !sketch_clear(t,&note->original)))return 0;
    *out=note->report;
    return 1;
}
static int guide_report(int a,RouteReport *out){
    if(!guide_status(a,out))return 0;
    // A decision already taken keeps the estimate that led to it.
    if(out->state==ROUTE_PREVIEW_FLANK || out->state==ROUTE_PREVIEW_GATE){
        const RouteReceipt *note=guide_reports+a;
        *out=preview_timing(note);
        if(guide_surface)out->revised|=out->rough_before!=note->report.rough_before ||
                                       out->rough_after!=note->report.rough_after;
        route_traffic(arc_person(a),note->route,&note->sketch,out);
        out->revised|=out->peers_before!=note->report.peers_before ||
                      out->peers_after!=note->report.peers_after;
    }
    return 1;
}
static int has_sketch(int a){
    RouteReport note;
    return a>=0 && a<4 && guide_status(a,&note) &&
        (note.state==ROUTE_PREVIEW_FLANK || note.state==ROUTE_PREVIEW_GATE);
}
// Use the planner's exact cell traversal, including both endpoints. A
// warning concerns the path, not whether the walker will arrive in time.
static int watch_crosses(NavPoint from,const Route *r,const Uint8 *forecast){
    if(r->next<1 || r->next>r->count || r->count>LEG_N)return 0;
    int a=city_index(from.x,from.z);
    if(!a)return 0;
    if(forecast[a])return 1;
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        int b=city_index(to.x,to.z);
        if(!b)return 0;
        if(forecast[b] || nav_scan(from,to,a,b,0,NULL,forecast))return 1;
        a=b;from=to;
    }
    return 0;
}
static int fire_watch_status(int *orders,int *previews){
    *orders=*previews=0;
    if(!fire_watch_mode || !city_allowed() || !arc_active())return 0;
    if(!guide_enabled || !watch_forecast())return fire_watch_mode;
    int direct=controlled_agent();
    for(int a=0;a<4;a++){
        if(guide_enabled==GUIDE_SINGLE && a!=direct)continue;
        struct Thing *t=arc_person(a);
        const Route *r=guided_order(t);
        if(!r)continue;
        if(watch_crosses(nav_pos(t),r,watch_plan.cells))*orders|=1<<a;
        const Route *ghost=&guide_reports[a].sketch;
        if(has_sketch(a) && watch_crosses(ghost->prior,ghost,watch_plan.cells))*previews|=1<<a;
    }
    return fire_watch_mode;
}
// Inspect one existing result at a time. Never queue work, extend its
// lifetime or change direct control. A final step hides the overlay.
static void next_sketch(void){
    int start=guide_focus && has_sketch(guide_focus-1)?guide_focus:0;
    guide_focus=0;
    for(int a=start;a<4;a++)if(has_sketch(a)){guide_focus=a+1;break;}
}
// Compare the percentages the player actually sees. A more crowded
// crossing would fail the speed check. Equal savings keep the lower slot.
static int best_sketch(const RouteReport views[4]){
    int slot=0,best=0;
    for(int a=0;a<4;a++){
        const RouteReport *v=views+a;
        if(v->state!=ROUTE_PREVIEW_FLANK && v->state!=ROUTE_PREVIEW_GATE)continue;
        if(v->time_pct>=best || v->peers_after>v->peers_before)continue;
        slot=a+1;
        best=v->time_pct;
    }
    return slot;
}
// Crossing traffic is a separate choice from speed. Compare the number
// of other walkers avoided, then the displayed time delta, then HUD order.
// A longer walk can still be worth inspecting. Never assign a route here.
static int quieter_sketch(const RouteReport views[4]){
    int slot=0,best=0;
    for(int a=0;a<4;a++){
        const RouteReport *v=views+a;
        if(v->state!=ROUTE_PREVIEW_GATE)continue;
        int fewer=v->peers_before-v->peers_after;
        if(fewer<=0 || fewer<best)continue;
        if(slot && fewer==best && v->time_pct>=views[slot-1].time_pct)continue;
        slot=a+1;
        best=fewer;
    }
    return slot;
}
// Rank the same rounded map units shown on the HUD. A blocked or stale
// preview is already filtered out by guide_report.
static int cleaner_sketch(const RouteReport views[4]){
    int slot=0,best=0;
    for(int a=0;a<4;a++){
        const RouteReport *v=views+a;
        if(v->state!=ROUTE_PREVIEW_GATE && v->state!=ROUTE_PREVIEW_FLANK)continue;
        int saved=v->rough_before-v->rough_after;
        if(saved<=0 || saved<best || v->peers_after>v->peers_before)continue;
        if(slot && saved==best && v->time_pct>=views[slot-1].time_pct)continue;
        slot=a+1;
        best=saved;
    }
    return slot;
}
static void focus_preview(int request){
    RouteReport views[4]={0};
    for(int a=0;a<4;a++)guide_report(a,views+a);
    if(request==REQUEST_CLEANER){
        guide_focus=cleaner_sketch(views);
        if(guide_focus)guide_surface=1;
    }else guide_focus=request==REQUEST_QUIETER?quieter_sketch(views):best_sketch(views);
}
static int guide_request(int a,int repeat,int kind){
    struct Thing *t=a<0?NULL:arc_person(a);
    if(!guided_order(t))return 0;
    Route *r=routes+t->ThingOffset;
    // A preview cannot cancel an order. An explicit choice takes priority.
    if(!repeat && (!r->alternative || kind<r->alternative)){
        if(guide_focus==a+1)guide_focus=0;
        guide_reports[a]=(RouteReceipt){0};
        r->alternative=kind;
    }
    return 1;
}
// The two searches per turn are shared. Withdraw only requests still
// waiting for a turn, never movement, a completed receipt or a safety replan.
static void guide_cancel_pending(void){
    int direct=guide_enabled==GUIDE_SINGLE?controlled_agent():-1;
    for(int a=0;a<4;a++){
        if(guide_enabled!=GUIDE_SQUAD && a!=direct)continue;
        struct Thing *t=arc_person(a);
        if(!guided_order(t))continue;
        Route *r=routes+t->ThingOffset;
        if(!r->alternative)continue;
        r->alternative=0;
        guide_reports[a]=(RouteReceipt){.route=r,.uid=r->uid,.until=r->until,.goal=r->goal,
            .report={.state=ROUTE_CANCELLED,.tick=env_tick}};
    }
}
static int guide_key(const SDL_KeyboardEvent *key){
    if(key->type!=SDL_KEYDOWN)return 0;
    int mod=key->keysym.mod;
    SDL_Keycode k=key->keysym.sym;
    int digit=k>=SDLK_1 && k<=SDLK_4?k-SDLK_1:
              k>=SDLK_KP_1 && k<=SDLK_KP_4?4+k-SDLK_KP_1:
              k==SDLK_0?8:k==SDLK_KP_0?9:k==SDLK_9?10:k==SDLK_KP_9?11:
              k==SDLK_8?12:k==SDLK_KP_8?13:
              k==SDLK_7?14:k==SDLK_KP_7?15:
              k==SDLK_6?16:k==SDLK_KP_6?17:
              k==SDLK_5?18:k==SDLK_KP_5?19:
              k==SDLK_MINUS?20:k==SDLK_KP_MINUS?21:k==SDLK_BACKSPACE?22:
              k==SDLK_r?23:k==SDLK_m?24:k==SDLK_PLUS?25:k==SDLK_EQUALS?26:k==SDLK_KP_PLUS?27:k==SDLK_f?28:-1;
    if(digit>=0){
        // Releasing either modifier before the key must not turn a
        // held shortcut into a native command. A fresh press resets it.
        unsigned bit=1u<<digit;
        if(key->repeat && (guide_digits&bit))return 1;
        if(!key->repeat)guide_digits&=~bit;
    }else if(k!=SDLK_F7)return 0;
    if(!(mod&(KMOD_CTRL|KMOD_SHIFT)) || (mod&(KMOD_ALT|KMOD_GUI|KMOD_MODE)) ||
       !city_allowed() || !arc_active())return 0;
    int request=(mod&KMOD_CTRL) && (mod&KMOD_SHIFT);
    if(digit>=0){
        if(request && k==SDLK_f){
            if(!key->repeat){
                guide_digits|=1u<<digit;
                fire_watch_mode=(fire_watch_mode+1)%3;
            }
            return 1;
        }
        if(!request || !guide_enabled)return 0;
        if(digit>=23){
            if(k==SDLK_m && guide_enabled!=GUIDE_SQUAD)return 0;
            if(!key->repeat){
                guide_digits|=1u<<digit;
                if(k==SDLK_r)guide_surface=!guide_surface;
                else if(k==SDLK_m)focus_preview(REQUEST_CLEANER);
                else{
                    int a=guide_enabled==GUIDE_SQUAD?guide_focus-1:controlled_agent();
                    if(has_sketch(a))guide_request(a,0,REQUEST_CLEANER);
                    guide_focus=0;
                }
            }
            return 1;
        }
        if(k==SDLK_BACKSPACE){
            if(!key->repeat){
                guide_digits|=1u<<digit;
                guide_cancel_pending();
            }
            return 1;
        }
        if(digit>=12){
            if(guide_enabled!=GUIDE_SQUAD)return 0;
            if(!key->repeat){
                guide_digits|=1u<<digit;
                if(digit<14)next_sketch();
                else if(digit>=20){
                    int a=guide_focus-1;
                    if(!has_sketch(a))guide_focus=0;
                    else if(guide_reports[a].report.state==ROUTE_PREVIEW_GATE)
                        guide_request(a,0,REQUEST_QUIETER);
                }
                else if(digit>=16)focus_preview(digit>=18?REQUEST_QUIETER:REQUEST_FASTER);
                else{
                    // Act only on the framed, still valid preview. No
                    // fallback to another slot if it expired mid-chord.
                    int a=guide_focus-1;
                    if(has_sketch(a))guide_request(a,0,REQUEST_FASTER);
                    guide_focus=0;
                }
            }
            return 1;
        }
        if(digit>=8){
            if(!key->repeat){
                guide_digits|=1u<<digit;
                guide_focus=0;
                int kind=digit>=10?REQUEST_PREVIEW:REQUEST_FASTER;
                if(guide_enabled==GUIDE_SINGLE)guide_request(controlled_agent(),0,kind);
                else for(int a=0;a<4;a++)guide_request(a,0,kind);
            }
            return 1;
        }
        if(guide_enabled!=GUIDE_SQUAD)return 0;
        // Even an empty or ineligible slot owns the chord in squad view.
        // Never redirect a rejected request to the controlled agent.
        if(!key->repeat){
            guide_digits|=1u<<digit;
            guide_request(digit%4,0,REQUEST_OTHER);
        }
        return 1;
    }
    if(request)return guide_request(controlled_agent(),key->repeat,REQUEST_OTHER);
    int mode=mod&KMOD_CTRL?GUIDE_SQUAD:GUIDE_SINGLE;
    if(!key->repeat){
        guide_focus=0;guide_enabled=guide_enabled==mode?0:mode;
        if(!guide_enabled)guide_surface=0;
    }
    return 1;
}
typedef struct {NavPoint pos,towards;int ahead;} GuideMark;
enum { GUIDE_LIMIT=64 };
// Read the same cell as city_stride, including debris from a collapse
// after the order was issued. Never cache surface state in the route.
static int guide_rubble(NavPoint pos){
    int k=city_index(pos.x,pos.z);
    return k && street[k].rubble;
}
// From the arrow back to the previous marker (or goal). Use the
// original leg for boundary times, even on a short subinterval. Rounded
// arrow positions could turn exact vertex contact into a false warning.
static int guide_span(NavPoint from,NavPoint to,NavPoint last,NavPoint tip){
    int a=city_index(last.x,last.z),b=city_index(tip.x,tip.z);
    return a && b && (street[a].rubble || nav_inner_cell(from,to,a,b,1));
}
// Walk backwards from the destination to anchor the spacing as the agent
// advances. Hide stale guidance if fire has spread onto a later leg.
static int spaced_marks(const Route *r,NavPoint here,GuideMark *out,float minimum){
    if(!r || r->next<1 || r->next>r->count || r->count>LEG_N)return 0;
    NavPoint from=here;
    float total=0;
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        if(!nav_cells_clear(from,to))return 0;
        total+=nav_dist(from,to);
        from=to;
    }
    out[0]=(GuideMark){from,from,0};
    int count=1,ahead=0;
    float spacing=SDL_max(minimum,total/(GUIDE_LIMIT-1)),offset=spacing;
    for(int i=0;i<r->next;i++){
        NavPoint to=i+1<r->next?r->path[i+1]:here;
        NavPoint last=from;
        float len=nav_dist(from,to);
        while(len>0 && offset<=len && count<GUIDE_LIMIT){
            float f=offset/len;
            NavPoint p={from.x+(to.x-from.x)*f,from.z+(to.z-from.z)*f};
            if(nav_dist(p,here)>56){
                out[count++]=(GuideMark){p,from,ahead || guide_span(from,to,last,p)};
                ahead=0;last=p;
            }
            offset+=spacing;
        }
        // Follow every bend between two arrows, never the straight chord.
        if(i+1<r->next && guide_span(from,to,last,to))ahead=1;
        offset-=len;
        from=to;
    }
    return count;
}
static int guide_marks(const Route *r,NavPoint here,GuideMark *out){
    return spaced_marks(r,here,out,82.f);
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
// One amber bar announces debris ahead, two mean debris under the tip.
// When the squad shares a limited batch, fold omitted intervals into
// the preceding visible arrow. Each interval is checked at most once.
static int guide_bars(const GuideLine *line,int i){
    int index=guide_index(line,i);
    if(guide_rubble(line->marks[index].pos))return 2;
    int next=guide_index(line,i-1);
    for(int k=index;k>next;k--)if(line->marks[k].ahead)return 1;
    return 0;
}
// Keep the full circle on screen before computing the horizontal gaps.
// Moving a clipped badge inward can bring it closer to the next one.
// Only the visible slots participate. Depth is always the real projection.
static int guide_gap(int dy,int diameter){
    if(abs(dy)>=diameter)return 0;
    return (int)ceilf(sqrtf(diameter*diameter-dy*dy));
}
static void guide_layout(struct ShEnginePoint p[4],int mask,int radius,int width,int height){
    int order[4],n=0;
    for(int a=0;a<4;a++)if(mask&(1<<a)){
        p[a].Y=SDL_clamp(p[a].Y,radius,height-radius);
        int j=n++;
        while(j && p[order[j-1]].X>p[a].X){order[j]=order[j-1];j--;}
        order[j]=a;
    }
    // Sweep from both sides. One pass pushes the minimum distance
    // rightwards, the other leftwards. Average the feasible placements
    // so four identical goals still centre on their common anchor.
    int lo[4],hi[4],right[4],left[4];
    for(int i=0;i<n;i++){
        int a=order[i];
        lo[a]=radius;right[a]=p[a].X;
        for(int j=0;j<i;j++){
            int b=order[j],gap=guide_gap(p[a].Y-p[b].Y,2*radius);
            if(!gap)continue;
            lo[a]=SDL_max(lo[a],lo[b]+gap);
            right[a]=SDL_max(right[a],right[b]+gap);
        }
    }
    for(int i=n-1;i>=0;i--){
        int a=order[i];
        hi[a]=width-radius;left[a]=p[a].X;
        for(int j=i+1;j<n;j++){
            int b=order[j],gap=guide_gap(p[a].Y-p[b].Y,2*radius);
            if(!gap)continue;
            hi[a]=SDL_min(hi[a],hi[b]-gap);
            left[a]=SDL_min(left[a],left[b]-gap);
        }
        // Both horizontal edges limit the available space. Neither
        // changes the projection used by the arrows or by navigation.
        p[a].X=SDL_clamp((right[a]+left[a])/2,lo[a],hi[a]);
    }
}
// The left status strip and the radar have different widths. Use the
// actual HUD bits, keeping the projected order of nearby numbers even
// when a pair must slide together. A concealed anchor deep inside the
// radar should not push the other badges across the street.
static void guide_clear_left(Billboard *badge[4],int count,const Uint8 *hud,int width,int height){
    int order[4],target[4],pitch=(width+7)/8;
    for(int i=0;i<count;i++){
        int j=i;
        while(j && badge[order[j-1]]->xywh[0]>badge[i]->xywh[0]){
            order[j]=order[j-1];j--;
        }
        order[j]=i;
    }
    for(int i=0;i<count;i++){
        float *box=badge[order[i]]->xywh;
        int x=box[0],y=box[1],r=box[2];
        target[i]=x;
        if(x>5*r && (y<height/2 || x>width/4))continue;
        int first=x;
        for(int j=0;j<i;j++){
            float *other=badge[order[j]]->xywh;
            int gap=guide_gap(y-other[1],r+other[2]);
            if(gap)first=SDL_max(first,target[j]+gap);
        }
        int run=0;
        for(int col=first-r;col<width && col<x+7*r;col++){
            int clear=1;
            for(int row=y-r;row<y+r;row++){
                if(hud[row*pitch+col/8]&(1u<<(col%8))){clear=0;break;}
            }
            run=clear?run+1:0;
            if(run==2*r){target[i]=col-r+1;break;}
        }
    }
    // A later neighbour may have no room. Undo only the shifts that
    // would overlap or overtake it, leaving independent pairs intact.
    for(int i=count-1;i>=0;i--){
        float *box=badge[order[i]]->xywh;
        if(target[i]==box[0])continue;
        for(int j=i+1;j<count;j++){
            float *other=badge[order[j]]->xywh;
            int gap=guide_gap(box[1]-other[1],box[2]+other[2]);
            if(gap && target[i]+gap>other[0]){target[i]=box[0];break;}
        }
        box[0]=target[i];
    }
}
// The native HUD mask becomes available after terrain preparation.
// Scan inwards once from the top or bottom, looking for a full badge
// width of clear pixels over a full diameter. Leave deep panels alone.
static void guide_clear_panels(Billboard *marks,int count,const Uint8 *hud,int width,int height){
    Billboard *badge[4];
    int n=0,pitch=(width+7)/8;
    for(int i=0;i<count && n<4;i++)
        if(marks[i].effect[0]==43 && marks[i].effect[2])badge[n++]=marks+i;
    for(int i=0;i<n;i++){
        float *box=badge[i]->xywh;
        int x=box[0],y=box[1],r=box[2],step=y<height/2?1:-1;
        if(y>5*r && y<height-5*r)continue;
        int run=0,start=step>0?y-r:y+r-1;
        for(int k=0;k<8*r;k++){
            int row=start+step*k;
            if(row<0 || row>=height)break;
            int blocked=0;
            for(int u=x-r;u<x+r;u++)
                if(hud[row*pitch+u/8]&(1u<<(u%8))){blocked=1;break;}
            run=blocked?0:run+1;
            if(run<2*r)continue;
            int cy=step>0?row-r+1:row+r;
            for(int j=0;j<n;j++)if(j!=i){
                int dx=x-badge[j]->xywh[0],dy=cy-badge[j]->xywh[1],sum=r+badge[j]->xywh[2];
                if(dx*dx+dy*dy<sum*sum){blocked=1;break;}
            }
            if(!blocked){box[1]=cy;break;}
        }
    }
    guide_clear_left(badge,n,hud,width,height);
}
// Only set by the hidden four-sector drill.
static const Route *guide_demo;
static RouteReceipt sketch_demo;
static const int *guide_ids;
static int guide_squad_demo,guide_cluster_demo,guide_dense_demo,guide_edges_demo;
static struct {int mask,visible,rough,approach,actor[4],radius,pairs,overlap;} guide_probe;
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
            if(squad)guide_probe.actor[a]=t->ThingOffset;
        }else r=guided_order(t);
        if(!r)continue;
        // The hidden close-up uses four distinct virtual endpoints.
        // Leave the formation drill and its movement measurements intact.
        if(demo && guide_cluster_demo && frames<=90 && r->next){
            Route sample={.next=1,.count=1};
            sample.path[0]=guide_demo[3].path[0];
            sample.path[0].x+=a*10;
            lines[a].count=guide_marks(&sample,nav_pos(t),lines[a].marks);
        }else if(demo && guide_dense_demo){
            // Stress the draw limit on the same four short approaches.
            lines[a].count=spaced_marks(r,nav_pos(t),lines[a].marks,30.f);
        }else lines[a].count=guide_marks(r,nav_pos(t),lines[a].marks);
        if(lines[a].count)mask|=1<<a;
    }
    return mask;
}
static const Route *guide_sketch(void){
    if(guide_demo)return sketch_demo.sketch.next && frames<=120?&sketch_demo.sketch:NULL;
    int a=guide_enabled==GUIDE_SQUAD?guide_focus-1:controlled_agent();
    return has_sketch(a)?&guide_reports[a].sketch:NULL;
}
// Keep every active arrow, warning and destination. Use the remaining
// instances for the alternative, drawn underneath the live instructions.
static int sketch_quota(int capacity,int used,int marks){
    // The active paths own their full batch. A sketch has at most
    // 63 dots (no second goal), and still yields to physical effects.
    int spare=SDL_min(GUIDE_LIMIT-1,capacity-used);
    return SDL_max(0,SDL_min(spare,marks-1));
}
// Use the shared goal as interval zero. It takes no extra draw slot.
// As on the active path, keep warnings on spans skipped when thinning.
static int sketch_line(const Route *r,int capacity,int used,GuideLine *line){
    line->count=guide_marks(r,r->prior,line->marks);
    int dots=sketch_quota(capacity,used,line->count);
    line->quota=dots?dots+1:0;
    return dots;
}
static void draw_sketch(const Route *r,float size,int capacity,int used){
    if(!r || !sketch_quota(capacity,used,2))return;
    GuideLine line;
    int dots=sketch_line(r,capacity,used,&line);
    int start=fx_count;
    for(int i=1;i<=dots;i++){
        int j=guide_index(&line,i),slow=guide_bars(&line,i);
        float radius=slow?SDL_max(5.f,size*.76f):SDL_max(3.f,size*.57f);
        struct ShEnginePoint p=guide_project(line.marks[j].pos);
        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        mote(p.X,p.Y,radius,radius,44,0,slow,slow?0xffa51b:0xfffcde,.96f);
    }
    guide_dots=fx_count-start;
}
// Keep the 15 bitmap bits and the focus flag in one exact float.
// Highlight only a live sketch, even if the dot budget has run out.
static int guide_badge(int slot,int focus){
    static const int digits[]={072232,071747,074747,044755};
    return digits[slot] | (slot+1==focus?0x8000:0);
}
static void draw_route_guide(void){
    if(!guide_enabled && !guide_demo)return;
    int squad=guide_demo?guide_squad_demo:guide_enabled==GUIDE_SQUAD;
    GuideLine lines[4];
    int mask=collect_guides(lines,squad);
    int capacity=(int)SDL_arraysize(motes)-fx_count;
    int used=guide_budget(lines,capacity);
    if(!mask || !used)return;
    static const int colors[]={0x42ffef,0xffc442,0xff84e6,0xb5ff62};
    float size=SDL_clamp(overall_scale*.078f,5.f,11.f);
    const Route *sketch=guide_sketch();
    int focus=0;
    if(squad && sketch)focus=guide_demo?career_slot(things+guide_ids[3])+1:guide_focus;
    draw_sketch(sketch,size,capacity,used);
    int rough=0,approach=0;
    for(int a=0;a<4;a++){
        const GuideLine *line=lines+a;
        for(int i=1;i<line->quota;i++){
            int index=guide_index(line,i);
            const GuideMark *mark=line->marks+index;
            struct ShEnginePoint p=guide_project(mark->pos),q=guide_project(mark->towards);
            if(q.X==p.X && q.Y==p.Y)continue;
            fx_depth=SDL_clamp(125+p.Depth/48,2,254);
            float pulse=.80f+.18f*cosf(((env_tick+6*index)%32)*.19634954f);
            int slow=guide_bars(line,i);
            float radius=slow?size*1.22f:size;
            mote(p.X,p.Y,radius,radius,42,atan2f(q.Y-p.Y,q.X-p.X),slow,squad?colors[a]:colors[0],slow?1.f:pulse);
            rough+=slow==2;approach+=slow==1;
        }
    }
    struct ShEnginePoint dest[4],anchor[4];
    int visible=0,in_view=0,radius=size>=8?15:10;
    for(int a=0;a<4;a++)if(lines[a].quota){
        dest[a]=guide_project(lines[a].marks[0].pos);
        if(guide_edges_demo && frames<=90){
            // Project the four virtual targets in two pairs at the limits
            // of the viewport, before applying ordinary visibility rules.
            if(guide_edges_demo==2){
                dest[a].X=a<2?a:hi_w/5-8+(a%2?2:-2);
                dest[a].Y=a<2?hi_h/3:hi_h-100;
            }else{
                dest[a].X=hi_w*3/5+(a%2?2:-2);
                dest[a].Y=a<2?a:hi_h-1-(a%2);
            }
        }
        anchor[a]=dest[a];
        if(dest[a].X>=0 && dest[a].X<hi_w && dest[a].Y>=0 && dest[a].Y<hi_h)in_view|=1<<a;
    }
    if(squad)guide_layout(dest,in_view,radius,hi_w,hi_h);
    if(guide_cluster_demo && frames<=90){
        int pairs=0,overlap=0;
        for(int a=0;a<4;a++)if(in_view&(1<<a))for(int b=0;b<a;b++)if(in_view&(1<<b)){
            struct ShEnginePoint p=anchor[a],q=anchor[b];
            pairs+=hypotf(p.X-q.X,p.Y-q.Y)<2*radius;
            overlap+=hypotf(dest[a].X-dest[b].X,dest[a].Y-dest[b].Y)<2*radius;
        }
        guide_probe.radius=radius;guide_probe.pairs=pairs;guide_probe.overlap=overlap;
    }
    for(int a=0;a<4;a++)if(lines[a].quota){
        struct ShEnginePoint p=dest[a];
        fx_depth=SDL_clamp(125+p.Depth/48,2,254);
        int before=fx_count;
        if(squad){
            if(!(in_view&(1<<a)))continue;
            mote(p.X,p.Y,radius,radius,43,0,guide_badge(a,focus),colors[a],1.f);
        }else mote(p.X,p.Y,size*1.65f,size*1.65f,43,0,0,0xffd44a,1.f);
        if(fx_count>before)visible|=1<<a;
    }
    if(guide_demo){
        guide_probe.mask=mask;guide_probe.visible=visible;guide_probe.rough=rough;guide_probe.approach=approach;
    }
    fx_depth=0;
}
