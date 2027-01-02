// SPDX-License-Identifier: GPL-2.0-or-later
#include <limits.h>
// Local A* on a 192-unit lattice. Extra nodes straddle narrow apertures
// whose centres would otherwise fall between two lattice lines.
enum { NAV_SIDE=25, GRID_N=NAV_SIDE*NAV_SIDE, NODE_N=GRID_N+2*GAP_LIMIT+1, LEG_N=48 };
typedef struct {float x,z;} NavPoint;
typedef struct {
    NavPoint path[LEG_N],goal,focus,prior;
    int count,next,uid,target,target_uid,group,sector,stalled,waiting,portal,withdraw,alternative;
    unsigned retry,until,stamp,last_dust,failed_at;
} Route;
#include "navigation_fx.inc"
static Route routes[THINGS_LIMIT];
static unsigned nav_turn;
static int nav_cursor=1;
// Keep messages out of route state. A failed search leaves the path intact.
typedef struct {const Route *route;int uid;unsigned until;NavPoint goal;RouteReport report;
    Route original,sketch; // Display copies only. Never fed back into a movement order.
} RouteReceipt;
static RouteReceipt guide_reports[4];
static unsigned guide_digits;
static void reset_navigation(void){
    guide_enabled=guide_focus=guide_surface=0;guide_digits=0;
    fire_watch_mode=0;
    watch_plan.tick=0;
    memset(guide_reports,0,sizeof guide_reports);
    clear_tracks();
    memset(routes,0,sizeof routes);nav_turn=0;nav_cursor=1;
}
static NavPoint nav_pos(const struct Thing *t){return (NavPoint){t->X/256.f,t->Z/256.f};}
static float nav_dist(NavPoint a,NavPoint b){return hypotf(a.x-b.x,a.z-b.z);}
static int nav_safe(NavPoint a){
    if(a.x<256 || a.z<256 || a.x>=32512 || a.z>=32512)return 0;
    int k=city_index(a.x,a.z);
    return street_walkable(k);
}
// The local planner and the guide must agree on diagonal crossings.
// The caller checks the endpoints. The cell range can be a subset of
// the original segment from a to b. A rubble query is read-only and
// never changes which cells the planner accepts.
// For a full leg, rough can also collect its fraction on rubble,
// including the partial first and last cells. Ordinary queries still
// stop at the first interior match and perform no divisions.
static int nav_scan(NavPoint a,NavPoint b,int from,int to,int rubble,double *rough,const Uint8 *forecast){
    int x=from%128,z=from/128,end_x=to%128,end_z=to/128;
    if(!rough && (x==end_x || z==end_z)){
        if(from==to)return 0;
        int step=x==end_x?128:1;
        if(from>to)step=-step;
        for(int k=from+step;k!=to;k+=step)
            if(forecast?forecast[k]:rubble?street[k].rubble:!street_walkable(k))return k;
        return 0;
    }
    int sx=x<end_x?1:-1,sz=z<end_z?1:-1;
    double dx=fabs((double)b.x-a.x),dz=fabs((double)b.z-a.z);
    double nx=fabs(256*(x+(sx>0))-(double)a.x);
    double nz=fabs(256*(z+(sz>0))-(double)a.z);
    double start=0;
    for(;;){
        // Compare boundary times without dividing. On an exact vertex
        // both axes advance, so merely touching a side tile never blocks.
        double tx=nx*dz,tz=nz*dx;
        int cross_x=x!=end_x && (z==end_z || tx<=tz);
        int cross_z=z!=end_z && (x==end_x || tz<=tx);
        if(rough){
            double end=cross_x?nx/dx:cross_z?nz/dz:1;
            if(street[128*z+x].rubble)*rough+=end-start;
            if(!cross_x && !cross_z)return 0;
            start=end;
        }
        if(cross_x){x+=sx;nx+=256;}
        if(cross_z){z+=sz;nz+=256;}
        if(rough)continue;
        if(x==end_x && z==end_z)return 0;
        int k=128*z+x;
        if(forecast?forecast[k]:rubble?street[k].rubble:!street_walkable(k))return k;
    }
}
static int nav_inner_cell(NavPoint a,NavPoint b,int from,int to,int rubble){
    return nav_scan(a,b,from,to,rubble,NULL,NULL);
}
// Terrain samples can miss a short diagonal through a burning tile. Visit
// each entered cell in order. A walker may leave an unsafe starting cell.
// Zero means clear, a positive index identifies the first obstruction,
// and -1 excludes an invalid origin or an unsafe destination.
static int nav_first_block(NavPoint a,NavPoint b){
    int from=city_index(a.x,a.z),to=city_index(b.x,b.z);
    if(!from || !street_walkable(to))return -1;
    return nav_inner_cell(a,b,from,to,0);
}
static int nav_cells_clear(NavPoint a,NavPoint b){
    return !nav_first_block(a,b);
}
// A solid wall anywhere along the segment blocks it, even past an open gap.
// Return -1 for a barrier, 0 for open ground or the last crossed portal.
static int wall_passage_at(NavPoint a,NavPoint b,int floor,int radius,unsigned tick){
    float dx=b.x-a.x,dz=b.z-a.z;
    int portal=0;
    int x0=(int)SDL_min(a.x,b.x)>>8,x1=(int)SDL_max(a.x,b.x)>>8;
    int z0=(int)SDL_min(a.z,b.z)>>8,z1=(int)SDL_max(a.z,b.z)>>8;
    for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
        int k=game_my_big_map[z*128+x].ColHead;
        for(int n=0;k && n<128;n++){
            if(k>=next_vects_list || !game_col_vects_list)return -1;
            struct ColVectList link=game_col_vects_list[k];
            k=link.NextColList&32767;
            if(link.NextColList&32768)continue;
            if(!link.Vect || link.Vect>=next_col_vect || !game_col_vects)return -1;
            struct ColVect c=game_col_vects[link.Vect];
            float tx=c.X2-c.X1,tz=c.Z2-c.Z1,den=dx*tz-dz*tx;
            if(fabsf(den)<.001f || abs(c.Y1-floor)>=208)continue;
            float u=((c.X1-a.x)*tz-(c.Z1-a.z)*tx)/den;
            float v=((c.X1-a.x)*dz-(c.Z1-a.z)*dx)/den;
            if(u<0 || u>1 || v<0 || v>1)continue;
            int open=0;
            for(unsigned j=0;j<gap_count;j++){
                Gap *g=gaps+j;
                if(g->vector==link.Vect && g->owner==link.Object && tick>=g->ready &&
                   fabsf(g->p.y-floor)<=52 && gap_live(g) &&
                   gap_cut(g,a.x,a.z,dx,dz,radius)){open=j+1;break;}
            }
            if(!open)return -1;
            portal=open;
        }
    }
    return portal;
}
static int wall_passage(NavPoint a,NavPoint b,int floor,int radius){
    return wall_passage_at(a,b,floor,radius,env_tick);
}
static int street_fire_path_at(int from,int to,unsigned tick){
    NavPoint a={(from%128)*256+128,(from/128)*256+128};
    NavPoint b={(to%128)*256+128,(to/128)*256+128};
    // A spark crosses the cell boundary at ground level without needing
    // shoulder clearance. Never use nav_safe here: the source is on fire.
    int floor=ground_height((a.x+b.x)*.5f,(a.z+b.z)*.5f);
    return wall_passage_at(a,b,floor,0,tick)>=0;
}
static int street_fire_path(int from,int to){
    return street_fire_path_at(from,to,env_tick);
}
// A manual flank request needs the closest blocking centre, independent
// of the order in which the map recorded slabs and heavy objects.
static void note_obstacle(NavPoint from,NavPoint p,NavPoint *nearest,float *best){
    float distance=nav_dist(from,p);
    if(*best<0 || distance<*best){
        *best=distance;*nearest=p;
    }
}
// A short navigation edge uses its sampled floor. On a long direct
// order, compare the height at the obstacle instead of the distant goal.
// A failed search can ask specifically about landings since that attempt.
static int nav_debris(const struct Thing *t,NavPoint a,NavPoint b,int floor,unsigned after,NavPoint *nearest){
    float dx=b.x-a.x,dz=b.z-a.z,best=-1;
    if(city_stats.groups)for(int i=0;i<32;i++){
        const Wreck *w=wrecks+i;
        unsigned age=env_tick-w->born;
        if(!w->count || age>=420)continue;
        for(int j=0;j<w->count;j++){
            Landing p=w->chip[j];
            if(age<p.due || (after && w->born+p.due<=after))continue;
            float vx=dx,vz=dz;
            if(!deflect(a.x-p.x,a.z-p.z,36+SDL_clamp(t->Radius,12,42),&vx,&vz))continue;
            int y=floor==INT_MIN?ground_height(p.x,p.z):floor;
            if(fabsf(y-p.y)>115)continue;
            if(!nearest)return 1;
            note_obstacle(a,(NavPoint){p.x,p.z},nearest,&best);
        }
    }
    if(fallout.solid)for(int i=0;i<STREET_FALLS;i++){
        const StreetFall *s=street_falls+i;
        if(!s->solid || (after && s->rest<=after))continue;
        float vx=dx,vz=dz;
        if(!deflect(a.x-s->stop.x,a.z-s->stop.z,42+s->radius,&vx,&vz))continue;
        int y=floor==INT_MIN?ground_height(s->stop.x,s->stop.z):floor;
        if(fabsf(y-s->stop.y)>110)continue;
        if(!nearest)return 1;
        note_obstacle(a,(NavPoint){s->stop.x,s->stop.z},nearest,&best);
    }
    return best>=0;
}
// Return the traversal cost, including rubble, and the crossed portal if any.
static float nav_edge(struct Thing *t,NavPoint a,NavPoint b,int *portal){
    float dx=b.x-a.x,dz=b.z-a.z,d=hypotf(dx,dz);
    *portal=0;
    if(!nav_cells_clear(a,b))return -1;
    int samples=1+(int)(d/48),floor=ground_height(a.x,a.z),rough=0;
    for(int i=1;i<=samples;i++){
        float f=i/(float)samples;
        NavPoint p={a.x+dx*f,a.z+dz*f};
        int k=city_index(p.x,p.z);
        int y=ground_height(p.x,p.z);
        if(abs(y-floor)>52)return -1;
        floor=y;
        if(street[k].rubble)rough++;
    }
    if(nav_debris(t,a,b,floor,0,NULL))return -1;
    int crossing=wall_passage(a,b,floor,SDL_max(48,t->Radius)+6);
    if(crossing<0)return -1;
    *portal=crossing;
    return d*(1+1.6f*rough/samples);
}
typedef struct {NavPoint p;float cost,estimate;int prev,via,closed;} NavNode;
// Exclude one passage or one flank without mutating map geometry.
typedef struct {int portal,along_z,side;NavPoint centre,axis;} RouteAvoid;
static int crossing_side(const RouteAvoid *avoid,NavPoint a,NavPoint b){
    // A solid object can land anywhere in a tile. Split the two flanks
    // perpendicular to the actual order, including diagonal approaches.
    NavPoint axis=avoid->axis;
    int solid=axis.x || axis.z;
    if(!solid)axis=avoid->along_z?(NavPoint){0,1}:(NavPoint){1,0};
    float u=(a.x-avoid->centre.x)*axis.x+(a.z-avoid->centre.z)*axis.z;
    float v=(b.x-avoid->centre.x)*axis.x+(b.z-avoid->centre.z)*axis.z;
    if((u<0)==(v<0))return 0;
    float f=u/(u-v);
    float x=a.x+(b.x-a.x)*f-avoid->centre.x,z=a.z+(b.z-a.z)*f-avoid->centre.z;
    float side=solid?axis.x*z-axis.z*x:(avoid->along_z?x:z);
    return side<0?-1:1;
}
static int crosses_gap(const struct Thing *t,int portal,NavPoint a,NavPoint b){
    const Gap *g=gaps+portal-1;
    return gap_cut(g,a.x,a.z,b.x-a.x,b.z-a.z,SDL_max(48,t->Radius)+6);
}
static int search_path(struct Thing *t,NavPoint goal,Route *out,int busy,const RouteAvoid *avoid){
    NavPoint from=nav_pos(t);
    if(!nav_safe(goal) || nav_dist(from,goal)>3072)return 0;
    NavNode nodes[NODE_N]={0};
    int origin=GRID_N/2,n=GRID_N;
    for(int i=0;i<GRID_N;i++)
        nodes[i].p=(NavPoint){from.x+192*(i%NAV_SIDE-12),from.z+192*(i/NAV_SIDE-12)};
    for(unsigned i=0;i<gap_count;i++){
        Gap *g=gaps+i;
        if(g->ready>env_tick || !gap_live(g) || fabsf(g->p.x-from.x)>2500 || fabsf(g->p.z-from.z)>2500)continue;
        for(int side=-1;side<=1;side+=2)
            nodes[n++].p=(NavPoint){g->p.x-side*96*g->uz,g->p.z+side*96*g->ux};
    }
    int end=n++;
    nodes[end].p=goal;
    for(int i=0;i<n;i++)nodes[i].cost=nodes[i].estimate=1e9f;
    nodes[origin].estimate=nodes[origin].cost=0;
    for(int loop=0;loop<320;loop++){
        int cur=-1;
        float best=1e9f;
        for(int i=0;i<n;i++)if(!nodes[i].closed && nodes[i].estimate<best){cur=i;best=nodes[i].estimate;}
        if(cur<0)return 0;
        if(cur==end){
            int count=0,via=0;
            for(int j=end;j!=origin;j=nodes[j].prev){
                if(count>=LEG_N)return 0;
                out->path[count++]=nodes[j].p;
                if(nodes[j].via)via=nodes[j].via;
            }
            out->goal=goal;out->next=out->count=count;out->portal=via;
            return 1;
        }
        NavNode *a=nodes+cur;
        a->closed=1;
        for(int i=0;i<n;i++){
            NavNode *b=nodes+i;
            if(b->closed || b->cost<=a->cost)continue;
            if(cur<GRID_N && i<GRID_N && (abs(i/NAV_SIDE-cur/NAV_SIDE)>1 || abs(i%NAV_SIDE-cur%NAV_SIDE)>1))continue;
            float d=nav_dist(a->p,b->p);
            if(d>320 || a->cost+d>=b->cost)continue;
            if(avoid){
                if(avoid->portal){
                    if(crosses_gap(t,avoid->portal,a->p,b->p))continue;
                }else if(crossing_side(avoid,a->p,b->p)==avoid->side)continue;
            }
            if(out->sector && d>0){
                float x=b->p.x-a->p.x,z=b->p.z-a->p.z;
                float f=SDL_clamp(((out->focus.x-a->p.x)*x+(out->focus.z-a->p.z)*z)/(d*d),0.f,1.f);
                if(nav_dist((NavPoint){a->p.x+x*f,a->p.z+z*f},out->focus)<SDL_min(315.f,nav_dist(from,out->focus)))continue;
            }
            int via;
            float cost=nav_edge(t,a->p,b->p,&via);
            if(cost<0)continue;
            cost+=a->cost+(via && via==busy?520:0);
            if(cost>=b->cost)continue;
            b->cost=cost;b->estimate=cost+nav_dist(b->p,goal);b->prev=cur;b->via=via;
        }
    }
    return 0;
}
static int plan_path(struct Thing *t,NavPoint goal,Route *out,int busy){
    return search_path(t,goal,out,busy,NULL);
}
static int combat_target(struct Thing *t){
    if(t->Type!=TT_PERSON || !t->PTarget || t->U.UPerson.Within || !defender(t) ||
       (t->State!=PerSt_KILL_PERSON && t->State!=PerSt_AGENT_DEFENSIVE &&
        t->State!=PerSt_NONE && t->State!=PerSt_BLOCK_PERSON))return 0;
    struct Thing *dst=t->PTarget;
    if(career_slot(dst)<0 || dst->Health<=0 || (dst->Flag&TngF_InVehicle) ||
       labs((t->Y>>5)-(dst->Y>>5))>128 || nav_dist(nav_pos(t),nav_pos(dst))>2048)return 0;
    return dst->ThingOffset;
}
static int point_order(struct Thing *t){
    return (t->Flag&TngF_PlayerAgent) && t->State==PerSt_GOTO_POINT && career_slot(t)>=0;
}
static NavPoint ordered_point(struct Thing *t){
    return (NavPoint){t->U.UPerson.GotoX,t->U.UPerson.GotoZ};
}
static int needs_distance(struct Thing *t){
    return t->U.UPerson.MaxHealth>0 && t->Health*3<=t->U.UPerson.MaxHealth;
}
static int route_valid(struct Thing *t,const Route *r){
    if(!r->count || env_tick>=r->until || !tactical_walker(t) ||
       r->uid!=t->U.UPerson.UniqueID || r->group!=t->U.UPerson.EffectiveGroup)return 0;
    if(!r->target)return point_order(t) && nav_dist(ordered_point(t),r->goal)<1;
    return r->withdraw==needs_distance(t) && combat_target(t)==r->target && t->PTarget->U.UPerson.UniqueID==r->target_uid &&
           nav_dist(nav_pos(t->PTarget),r->focus)<240;
}
// Same faction and same acquired target only. The first combatant holds the
// front, the next two wrap opposite sides and the fourth moves to the rear.
static NavPoint sector_point(NavPoint focus,NavPoint lead,int slot,int alternate){
    static const float bearings[]={0,1.56f,-1.56f,3.141593f};
    float a=atan2f(lead.z-focus.z,lead.x-focus.x)+bearings[slot]+(alternate==1?.38f:alternate==2?-.38f:0);
    float d=slot?475:630;
    return (NavPoint){focus.x+d*cosf(a),focus.z+d*sinf(a)};
}
static int plan_manoeuvre(struct Thing *t,Route *r,int target){
    int id=t->ThingOffset,rank=0,lead=0,busy=0,group=t->U.UPerson.EffectiveGroup;
    NavPoint focus=nav_pos(things+target);
    if(needs_distance(t)){
        NavPoint here=nav_pos(t);
        float d=nav_dist(here,focus);
        if(d<1 || d>1500)return 0;
        float heading=atan2f(here.z-focus.z,here.x-focus.x);
        // Rank the three escape corridors before running A*. Keep the
        // original straight-first order on equal terrain despite float noise.
        NavPoint goals[3];
        float costs[3];
        int count=0;
        for(int k=0;k<3;k++){
            float a=heading+(k==1?.68f:k==2?-.68f:0);
            NavPoint goal={here.x+360*cosf(a),here.z+360*sinf(a)};
            int via;
            float cost=nav_edge(t,here,goal,&via);
            if(cost<0)continue;
            int pos=count++;
            while(pos && cost+.1f<costs[pos-1]){
                costs[pos]=costs[pos-1];goals[pos]=goals[pos-1];pos--;
            }
            costs[pos]=cost;goals[pos]=goal;
        }
        for(int k=0;k<count;k++){
            if(!plan_path(t,goals[k],r,0))continue;
            r->withdraw=1;r->focus=focus;r->target=target;r->target_uid=things[target].U.UPerson.UniqueID;
            return 1;
        }
        return 0;
    }
    for(int i=1;i<THINGS_LIMIT;i++){
        struct Thing *peer=things+i;
        if(peer->Type!=TT_PERSON || peer->PTarget!=t->PTarget || needs_distance(peer) ||
           peer->U.UPerson.EffectiveGroup!=group || combat_target(peer)!=target)continue;
        if(!lead)lead=i;
        if(i<id)rank++;
        if(i!=id && routes[i].target==target && routes[i].next && routes[i].portal && routes[i].until>env_tick)busy=routes[i].portal;
    }
    if(!lead || rank>=4)return 0;
    if(!rank && person_has_weapon_target_within_range(t,target) && nav_dist(nav_pos(t),focus)<800){
        int via;
        if(nav_edge(t,nav_pos(t),focus,&via)>=0)return 0;
    }
    r->sector=rank;r->focus=focus;
    for(int k=0;k<3;k++){
        NavPoint goal=sector_point(focus,nav_pos(things+lead),rank,k);
        int via;
        if(!nav_safe(goal) || nav_edge(t,goal,focus,&via)<0)continue;
        if(!plan_path(t,goal,r,busy))continue;
        r->sector=rank;r->focus=focus;r->target=target;r->target_uid=things[target].U.UPerson.UniqueID;
        return 1;
    }
    return 0;
}
// Automatic weapons support a moving ally from outside an active manoeuvre.
static int burst_window(struct Thing *t){
    return (env_tick+t->ThingOffset)%10<3;
}
static int covering_burst(struct Thing *t){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT || !burst_window(t) || needs_distance(t) ||
       (routes[id].next && route_valid(t,routes+id)))return 0;
    int target=combat_target(t);
    if(!target)return 0;
    for(int i=1;i<THINGS_LIMIT;i++){
        Route *r=routes+i;
        if(i==id || !r->next || r->target!=target || r->group!=t->U.UPerson.EffectiveGroup ||
           !route_valid(things+i,r) || nav_dist(nav_pos(t),nav_pos(things+i))>950)continue;
        return 1;
    }
    return 0;
}
// Only failed point orders need to wake up when a nearby breach opens.
static int new_crossing(struct Thing *t,const Route *r){
    if(!r->failed_at)return 0;
    NavPoint here=nav_pos(t);
    for(unsigned i=0;i<gap_count;i++){
        const Gap *g=gaps+i;
        if(g->ready<=r->failed_at || g->ready>env_tick || g->half<SDL_max(48,t->Radius)+6)continue;
        if(fabsf(g->p.x-here.x)<=2500 && fabsf(g->p.z-here.z)<=2500 && gap_live(g))return 1;
    }
    return 0;
}
// A hazard elsewhere in the city must not spend an A* search.
static int ordered_fire(struct Thing *t){
    if(!env_live)return 0;
    NavPoint here=nav_pos(t),goal=ordered_point(t);
    float distance=nav_dist(here,goal);
    if(distance<160 || distance>3072)return 0;
    int k=nav_first_block(here,goal);
    return k>0 && street_burning(k)?k:0;
}
static int ordered_debris(struct Thing *t,unsigned after){
    if(!city_stats.groups && !fallout.solid)return 0;
    NavPoint here=nav_pos(t),goal=ordered_point(t);
    float distance=nav_dist(here,goal);
    return distance>=160 && distance<=3072 && nav_safe(goal) &&
           nav_debris(t,here,goal,INT_MIN,after,NULL);
}
// Test only the untravelled edges of a player's point order. The
// avoidance radius, landing time and expiry are the same as in A*.
static int debris_ahead(struct Thing *t,const Route *r){
    if(r->target || (!city_stats.groups && !fallout.solid))return 0;
    NavPoint here=nav_pos(t);
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        if(nav_debris(t,here,to,ground_height(to.x,to.z),0,NULL))return 1;
        here=to;
    }
    return 0;
}
// A fire can spread onto a later turn of a detour without changing the
// direct line to the destination. Check only the untravelled point order.
static int fire_ahead(NavPoint from,const Route *r){
    if(!env_live || r->target)return 0;
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        int k=nav_first_block(from,to);
        if(k<0)k=city_index(to.x,to.z);
        if(k && street_burning(k))return k;
        from=to;
    }
    return 0;
}
// A route remembers its first breach even after the agent has passed it.
// Count a reservation only while the remaining path still crosses it.
static int portal_from(const struct Thing *t,const Route *r,NavPoint from){
    if(r->target || r->next<1 || r->next>r->count || r->count>LEG_N ||
       r->portal<=0 || (unsigned)r->portal>gap_count || !gap_live(gaps+r->portal-1))return 0;
    for(int i=r->next-1;i>=0;i--){
        if(crosses_gap(t,r->portal,from,r->path[i]))return r->portal;
        from=r->path[i];
    }
    return 0;
}
static int pending_portal(const struct Thing *t,const Route *r){
    return portal_from(t,r,nav_pos(t));
}
// Other agents' current orders only. Each accepted change is visible to
// the next search in the same turn, without a separate reservation table.
static int squad_load(struct Thing *t,int *load){
    int busiest=0;
    for(int a=0;a<4;a++){
        struct Thing *peer=arc_person(a);
        if(!peer || peer==t || peer->ThingOffset<=0 || peer->ThingOffset>=THINGS_LIMIT ||
           peer->U.UPerson.EffectiveGroup!=t->U.UPerson.EffectiveGroup)continue;
        Route *r=routes+peer->ThingOffset;
        if(!r->portal || !route_valid(peer,r) || active_retreat(peer))continue;
        int gate=pending_portal(peer,r);
        if(!gate || fire_ahead(nav_pos(peer),r) || debris_ahead(peer,r))continue;
        load[gate]++;
        if(load[gate]>load[busiest])busiest=gate;
    }
    return busiest;
}
// For an initial order, congestion remains a penalty, never an exclusion.
static int squad_bottleneck(struct Thing *t){
    int load[GAP_LIMIT+1]={0};
    return squad_load(t,load);
}
// Read the same reservations for a preview as for a speed decision.
// Only point orders contribute. Preview sketches never reserve a slot.
static void gate_counts(struct Thing *t,int from,int to,RouteReport *view){
    int load[GAP_LIMIT+1]={0};
    squad_load(t,load);
    view->peers_before=load[from];
    view->peers_after=load[to];
}
// A detour around fire can change crossings too. Even if the walker
// has moved, the proposed path starts at the origin of the preview.
static void route_traffic(struct Thing *t,const Route *active,const Route *candidate,RouteReport *view){
    view->peers_before=view->peers_after=0;
    if(!candidate->portal)return;
    int to=portal_from(t,candidate,candidate->prior),from=pending_portal(t,active);
    if(to && to!=from)gate_counts(t,from,to,view);
}
static int plan_point_route(struct Thing *t,Route *r,int hazard,int busy){
    r->goal=ordered_point(t);
    float distance=nav_dist(r->prior,r->goal);
    if(distance<160 || distance>3072)return 0;
    if(plan_path(t,r->goal,r,busy) && (r->portal || hazard))return 1;
    r->failed_at=env_tick;
    r->next=r->count=0;
    return 0;
}
// Preserve the existing priorities for fire and an upcoming breach.
// Only consider obstacles ahead, never a crossing already behind us.
static int route_exclusion(struct Thing *t,const Route *r,RouteAvoid *avoid){
    if(r->target || r->next<1 || r->next>r->count || r->count>LEG_N)return 0;
    NavPoint here=nav_pos(t);
    int fire=ordered_fire(t);
    *avoid=(RouteAvoid){0};
    if(fire){
        avoid->centre=(NavPoint){(fire%128)*256+128,(fire/128)*256+128};
        avoid->along_z=fabsf(r->goal.z-here.z)>fabsf(r->goal.x-here.x);
        if(!crossing_side(avoid,here,r->goal))avoid->along_z=!avoid->along_z;
        if(!crossing_side(avoid,here,r->goal))return 0;
    }else{
        avoid->portal=pending_portal(t,r);
        if(avoid->portal)return 1;
        if(!nav_debris(t,here,r->goal,INT_MIN,0,&avoid->centre))return 0;
        avoid->axis=(NavPoint){r->goal.x-here.x,r->goal.z-here.z};
        if(!crossing_side(avoid,here,r->goal))return 0;
    }
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        avoid->side=crossing_side(avoid,here,to);
        if(avoid->side)return 1;
        here=to;
    }
    return 0;
}
static int alternate_path(struct Thing *t,Route *r){
    RouteAvoid avoid;
    if(!route_exclusion(t,r,&avoid))return 0;
    // Search on a copy. A cul-de-sac must not cancel movement or extend
    // the lifetime of an otherwise valid path.
    Route fresh={.uid=r->uid,.group=r->group,.prior=nav_pos(t),.last_dust=r->last_dust,
                 .retry=env_tick+18,.until=env_tick+150};
    if(!search_path(t,r->goal,&fresh,0,&avoid))return 0;
    if(avoid.portal && !fresh.portal)return 0;
    *r=fresh;
    return avoid.portal?ROUTE_OPENING:ROUTE_FLANK;
}
// Both lengths start at the agent's position at the instant of the search.
// Use map units, not the A* cost, which includes rubble and congestion.
typedef struct {float distance;double effort,rubble;} RouteMeasure;
static RouteMeasure route_measure(NavPoint from,const Route *r){
    RouteMeasure m={0};
    for(int i=r->next-1;i>=0;i--){
        NavPoint to=r->path[i];
        float length=nav_dist(from,to);
        double rough=0;
        int a=city_index(from.x,from.z),b=city_index(to.x,to.z);
        if(a && b && length>0)nav_scan(from,to,a,b,1,&rough,NULL);
        m.distance+=length;
        m.rubble+=length*rough;
        // street_stride covers 3/4 of a normal step on rubble.
        // At fixed pace the same distance takes 4/3 of the time.
        m.effort+=length*(1+rough/3);
        from=to;
    }
    return m;
}
static int route_time_pct(RouteMeasure before,RouteMeasure after){
    if(before.effort<=0)return 0;
    double change=100*(after.effort/before.effort-1);
    return change>999.5?1000:(int)round(change);
}
// Compare the same two polylines from the same origin even as the agent
// advances. Only the ground changes. No searches, reservations or new TTL.
static void preview_paths(RouteReceipt *note,const Route *active,const Route *candidate){
    note->original=*active;
    note->original.count=active->next;
    note->original.prior=candidate->prior;
    note->sketch=*candidate;
}
static RouteReport preview_timing(const RouteReceipt *note){
    RouteReport view=note->report;
    NavPoint start=note->sketch.prior;
    RouteMeasure before=route_measure(start,&note->original);
    RouteMeasure after=route_measure(start,&note->sketch);
    view.time_pct=route_time_pct(before,after);
    view.rough_before=lrint(before.rubble);
    view.rough_after=lrint(after.rubble);
    view.revised=view.time_pct!=note->report.time_pct;
    return view;
}
static void resolve_alternative(struct Thing *t,Route *r,int request){
    int a=career_slot(t);
    if(a<0)return;
    NavPoint here=nav_pos(t);
    RouteMeasure before=route_measure(here,r);
    Route candidate=*r;
    int state=alternate_path(t,&candidate);
    // A changed street can turn a gate comparison into a flank search.
    // A request to split the squad must never authorise that detour.
    if(request==REQUEST_QUIETER && state!=ROUTE_OPENING)state=ROUTE_UNCHANGED;
    RouteMeasure after=state?route_measure(here,&candidate):before;
    int pct=route_time_pct(before,after);
    // Compare using the displayed precision. A tie must not reset a
    // walker's progress, queue position, retry timer or route lifetime.
    RouteReport note={.state=state,.before=lrintf(before.distance),.after=lrintf(after.distance),
                      .tick=env_tick,.time_pct=pct,.request=request,
                      .rough_before=lrint(before.rubble),.rough_after=lrint(after.rubble)};
    if(state && request!=REQUEST_OTHER){
        route_traffic(t,r,&candidate,&note);
        // A preview never reserves the crossing. A subsequent command
        // searches from the new position, independently of the sketch.
        if(request==REQUEST_PREVIEW)
            note.state=state==ROUTE_OPENING?ROUTE_PREVIEW_GATE:ROUTE_PREVIEW_FLANK;
        else if(request==REQUEST_QUIETER)
            note.state=note.peers_after<note.peers_before?ROUTE_QUIETER:ROUTE_BUSY;
        else if(request==REQUEST_CLEANER){
            // A longer clean detour may be worthwhile. Require a visible
            // reduction and never send the agent into a busier crossing.
            if(note.rough_after>=note.rough_before)note.state=ROUTE_NOT_CLEANER;
            else note.state=note.peers_after>note.peers_before?ROUTE_BUSY:ROUTE_CLEANER;
        }
        else if(pct>=0)note.state=ROUTE_DECLINED;
        else if(note.peers_after>note.peers_before)note.state=ROUTE_BUSY;
    }
    if(note.state==ROUTE_OPENING || note.state==ROUTE_FLANK ||
       note.state==ROUTE_QUIETER || note.state==ROUTE_CLEANER)*r=candidate;
    guide_reports[a]=(RouteReceipt){.route=r,.uid=r->uid,.until=r->until,.goal=r->goal,.report=note};
    if(state && request==REQUEST_PREVIEW)preview_paths(guide_reports+a,r,&candidate);
}
static void navigation_step(void){
    if(nav_turn==env_tick || !game_col_vects || !game_col_vects_list)return;
    nav_turn=env_tick;
    int budget=2;
    for(int n=0;n<THINGS_LIMIT-1 && budget;n++){
        int id=nav_cursor++;
        if(nav_cursor>=THINGS_LIMIT)nav_cursor=1;
        struct Thing *t=things+id;
        Route *r=routes+id;
        if(!tactical_walker(t) || active_retreat(t)){r->alternative=0;continue;}
        int requested=r->alternative;
        r->alternative=0;
        if(route_valid(t,r)){
            if(!fire_ahead(nav_pos(t),r) && !debris_ahead(t,r)){
                if(requested && !r->target){budget--;resolve_alternative(t,r,requested);}
                continue;
            }
            // Re-evaluate the same order within the shared search budget.
            // If the direct street has reopened, native walking can resume.
            *r=(Route){0};
        }
        int point=point_order(t);
        int fire=point?ordered_fire(t):0;
        // New fire or a new solid landing can invalidate an earlier
        // failed search. Old obstacles cannot keep bypassing the cooldown.
        int cooling=env_tick<r->retry && r->uid==t->U.UPerson.UniqueID;
        if(cooling && !point)continue;
        int same=cooling && nav_dist(ordered_point(t),r->goal)<1;
        int debris=point && ordered_debris(t,same?r->failed_at:0);
        int changed=r->failed_at && ((fire && street[fire].fire>r->failed_at) || debris);
        if(same && !changed && !new_crossing(t,r))continue;
        int hazard=fire || debris || (same && point && ordered_debris(t,0));
        int target=combat_target(t);
        if(!target && (!point || (!gap_count && !hazard)))continue;
        *r=(Route){.uid=t->U.UPerson.UniqueID,.group=t->U.UPerson.EffectiveGroup,.retry=env_tick+18,.prior=nav_pos(t)};
        budget--;
        if(target){
            if(!plan_manoeuvre(t,r,target))continue;
        }else if(!plan_point_route(t,r,hazard,gap_count?squad_bottleneck(t):0))continue;
        r->until=env_tick+150;
    }
}
static void cancel_route(Route *r){
    r->count=r->next=r->alternative=0;r->retry=env_tick+2;
}
static int route_step(struct Thing *t,Route *r,int *dx,int *dz,int stationary){
    NavPoint here=nav_pos(t);
    if(!r->next){
        if(!r->target)return 0;
        if(!nav_safe(here) || nav_dist(here,r->goal)>85){cancel_route(r);return 0;}
        *dx=*dz=0;return 1;
    }
    while(r->next && nav_dist(here,r->path[r->next-1])<10)r->next--;
    if(!r->next){
        *dx=*dz=0;
        if(!r->target)cancel_route(r);
        return 1;
    }
    NavPoint goal=r->path[r->next-1];
    float d=nav_dist(here,goal);
    int portal;
    if(d>365 || nav_edge(t,here,goal,&portal)<0){cancel_route(r);*dx=*dz=0;return 1;}
    // Give priority to a peer already in the opening, then to the lower ID.
    if(portal){
        Gap *g=gaps+portal-1;
        NavPoint entry={g->p.x,g->p.z};
        for(int i=1;i<THINGS_LIMIT;i++){
            struct Thing *peer=things+i;
            if(peer==t || peer->Type!=TT_PERSON || peer->Health<=0 ||
               peer->U.UPerson.EffectiveGroup!=r->group ||
               (peer->Flag&(TngF_Destroyed|TngF_InVehicle|TngF_StandOnVehicle)) ||
               (peer->Flag2&(TgF2_KnockedOut|TgF2_ExistsOffMap)) ||
               fabsf((peer->Y>>5)-g->p.y)>52)continue;
            float other=nav_dist(nav_pos(peer),entry),us=nav_dist(here,entry);
            if(other<150 && (other<us-5 || (fabsf(us-other)<=5 && i<t->ThingOffset))){
                *dx=*dz=0;
                if(++r->waiting>12)cancel_route(r);
                return 1;
            }
        }
    }
    float travel=nav_dist(here,r->prior);
    // Let a queued walker take a step before testing physical progress.
    if(r->waiting){
        r->waiting=r->stalled=0;
    }else if(r->stamp && travel<1){
        if(++r->stalled>5){cancel_route(r);return 0;}
    }else r->stalled=0;
    float speed=stationary?18.f:hypotf(*dx,*dz)/256.f;
    speed=SDL_min(speed,d);
    if(r->target)speed=SDL_min(speed,r->next==1?SDL_clamp(d*.52f,10.f,22.f):22.f);
    *dx=lrintf((goal.x-here.x)*speed*256/d);
    *dz=lrintf((goal.z-here.z)*speed*256/d);
    if(travel>=5 && env_tick-r->last_dust>=4){
        int k=city_index(here.x,here.z);
        if(portal || street[k].rubble || (r->target && r->next>1)){
            float foot=(r->last_dust/4&1)?18:-18;
            gap_dust((PanelPoint){here.x-foot*(goal.z-here.z)/d,(t->Y>>5)+4,
                     here.z+foot*(goal.x-here.x)/d},portal?gaps[portal-1].kind:W_STONE,
                     env_tick+t->ThingOffset,1);
        }
        r->last_dust=env_tick;
    }
    r->prior=here;r->stamp=env_tick;
    return 1;
}
static int navigate_stride(struct Thing *t,int *dx,int *dz,int stationary){
    int id=t->ThingOffset;
    if(id<=0 || id>=THINGS_LIMIT || nav_turn!=env_tick)return 0;
    Route *r=routes+id;
    if(!route_valid(t,r))return 0;
    if(stationary && !r->target && (t->Flag&TngF_StationrSht || t->Speed<=0))return 0;
    if(stepped[id]==env_tick){*dx=*dz=0;return 1;}
    if(!stationary && !*dx && !*dz)return 0;
    stepped[id]=env_tick;
    return route_step(t,r,dx,dz,stationary);
}
// Turn through the intermediate sprite banks, leaving active firing poses to the engine.
static void face_sector(struct Thing *t,NavPoint focus){
    if(t->Flag&(TngF_TriggerUse|TngF_WepCharging))return;
    int x=lrintf(focus.x)-(t->X>>8),z=lrintf(focus.z)-(t->Z>>8);
    if(!x && !z)return;
    int aim=((arctan(x,-z)+128)>>8)&7,old=t->U.UPerson.Angle&7;
    int delta=(aim-old+8)&7;
    if(delta)change_person_angle(t,(old+(delta>4?7:1))&7);
}

#include "route_guide.inc"
#include "civilian_objectives.inc"
#include "civilian_memory.inc"
#include "civilian_escape.inc"
#include "civilians.inc"
