// SPDX-License-Identifier: GPL-2.0-or-later
// Distances in map coordinates, durability in game points.
enum { STOPPED, THROUGH, DEFLECTED, SPLINTER };
typedef struct {int vector,face,wear;PanelPoint p;} WeakSpot;
typedef struct {int path,energy,open,shards;float dx,dz;} ExitRay;
static WeakSpot spots[2048];
static unsigned spot_next;
static struct Plating {unsigned uid;unsigned char wear[4];} plating[THINGS_LIMIT];
static void clear_tactical(void);
static void clear_cover(void){
    clear_tactical();
    memset(spots,0,sizeof spots);spot_next=0;
    memset(plating,0,sizeof plating);
}
static WeakSpot *cover_spot(int v,int face,PanelPoint p){
    WeakSpot *best=NULL;
    float limit=48*48;
    for(unsigned i=0;i<SDL_min(spot_next,2048u);i++){
        WeakSpot *s=spots+i;
        if(s->vector!=v || s->face!=face)continue;
        float x=p.x-s->p.x,y=p.y-s->p.y,z=p.z-s->p.z,d=x*x+y*y+z*z;
        if(d<limit){best=s;limit=d;}
    }
    if(!best){
        best=spots+(spot_next++%2048);
        *best=(WeakSpot){v,face,0,p};
    }
    return best;
}
static ExitRay strike_cover(WeakSpot *s,int kind,int load,int power,float dx,float dz,
                            float tx,float tz,int bounced){
    ExitRay out={.dx=dx,.dz=dz,.open=s->wear==100};
    float span=hypotf(tx,tz);
    if(span<1 || power<8)return out;
    tx/=span;tz/=span;
    float normal=fabsf(dx*tz-dz*tx);
    if(out.open){out.path=THROUGH;out.energy=power-2;return out;}
    int glass=kind==W_GLASS || kind==W_NEON,metal=kind==W_METAL;
    int strength=glass?29:metal?198:kind==W_BOARD?66:132;
    int cost=8+(int)roundf(strength*(100-s->wear)/(45+55*normal));
    int deflect=!bounced && load!=2 && (metal || kind==W_STONE) && normal<(metal?.43f:.23f);
    int wear=(int)(power*(18+42*normal)/strength);
    s->wear=SDL_min(100,s->wear+SDL_max(1,wear));
    if(deflect){
        float along=dx*tx+dz*tz;
        out.dx=2*along*tx-dx;out.dz=2*along*tz-dz;
        out.energy=power*(metal?53:31)/100;out.path=DEFLECTED;
    }else if(power>=cost+8){
        out.energy=power-cost;out.path=THROUGH;s->wear=100;
    }
    out.shards=(glass && s->wear==100) || load==2;
    return out;
}
static int plate_damage(int id,unsigned uid,int angle,float dx,float dz,int hp,int energy){
    struct Plating *p=plating+id;
    if(p->uid!=uid)*p=(struct Plating){.uid=uid};
    float a=atan2f(-dx,-dz)-angle*(6.2831853f/2048);
    int side=((int)floorf(a*.63661977f+.5f))&3;
    int before=p->wear[side];
    p->wear[side]=SDL_min(100,before+energy/4);
    return SDL_min(32767,hp+hp*before/350);
}
// The engine reports a sample on the last step. Snap only along the ray.
static PanelPoint contact_point(int v,PanelPoint p,float dx,float dz,float slope){
    if(!game_col_vects || v<=0 || v>=next_col_vect)return p;
    struct ColVect c=game_col_vects[v];
    float tx=c.X2-c.X1,tz=c.Z2-c.Z1,d=dx*tz-dz*tx;
    if(fabsf(d)<.001f)return p;
    float k=((c.X1-p.x)*tz-(c.Z1-p.z)*tx)/d;
    if(fabsf(k)>128)return p;
    return (PanelPoint){p.x+dx*k,p.y+8*slope*k,p.z+dz*k};
}
