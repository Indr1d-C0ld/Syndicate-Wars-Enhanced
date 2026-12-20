// SPDX-License-Identifier: GPL-2.0-or-later
// One exposed bay per column. Stress and permanent deflection survive the
// handoff to the final ruin through RoomFire. Level zero is the foundation.
static struct {int bent,broken,landed,chain,held;unsigned hash;} slabs;
enum { DECK_TILT=6, DECK_IMPACT=15 };
static unsigned deck_limit(const Ruin *r,int i){
    return 74+(fixture_seed(r,i)>>16)%35;
}
static float deck_drop(const Ruin *r,int i,float x){
    const RoomFire *s=&r->fire;
    float drop=0;
    for(int k=i%6+6;k<=i;k+=6){
        float bend=SDL_min(1.f,s->stress[k]/(float)deck_limit(r,k));
        float a=(fixture_seed(r,k)&1)?x:1-x;
        float sag=bend*bend*(.04f+.13f*a);
        if(!s->failed[k]){drop=sag;continue;}
        float age=env_tick-s->failed[k];
        float tilt=sag+(.04f+.36f*a)*ease_break(age/DECK_TILT);
        float t=SDL_clamp((age-DECK_TILT)/(DECK_IMPACT-DECK_TILT),0.f,1.f);
        drop=tilt+(drop+.84f-tilt)*t*t;
    }
    return drop;
}
static int deck_hot(const RoomFire *s,int i){
    return s->lit[i] && env_tick-s->lit[i]<98;
}
static void deck_step(Ruin *r){
    RoomFire *s=&r->fire;
    // Visit lower floors first. A strike is consumed on the next turn,
    // so no number of failures can traverse the tower in one update.
    for(int i=6;i<6*r->box.levels;i++){
        unsigned limit=deck_limit(r,i);
        if(!s->failed[i]){
            int heat=deck_hot(s,i)+2*deck_hot(s,i-6);
            int impulse=s->load[i];
            if(!heat && !impulse)continue;
            unsigned stress=s->stress[i]+heat+impulse;
            s->load[i]=0;
            if(s->stress[i]<limit/2 && stress>=limit/2)slabs.bent++;
            s->stress[i]=SDL_min(stress,limit);
            if(stress<limit){slabs.held+=impulse>0;continue;}
            s->failed[i]=env_tick;
            slabs.broken++;slabs.chain+=impulse>0;
            slabs.hash^=mix_citizen(fixture_seed(r,i)+env_tick*43u);
        }
        if(env_tick-s->failed[i]!=DECK_IMPACT)continue;
        slabs.landed++;
        int below=i-6;
        if(below>=6 && !s->failed[below])
            s->load[below]=84+fixture_seed(r,i)%12;
    }
}
// The exposed flange bows between its fastenings before one end tears free.
static void deck_beam(RoomPlane plane,float bend,float fall){
    for(int j=0;j<4;j++){
        SkinPoint p[4];
        for(int k=0;k<4;k++){
            float u=(j+(k&1))*.25f;
            p[k]=room_point(plane,u,0,66);
            p[k].y-=(1-fall*fall)*(12+36*u*(1-u)*bend+(k>=2?12:0));
        }
        room_quad(p[0],p[1],p[2],p[3],SIDE,plane.light+8,plane.base);
    }
}
static void deck_report(void){
    fprintf(stderr,"GL decks frame=%d bent=%d broken=%d landed=%d chain=%d held=%d hash=%08x\n",
        frames,slabs.bent,slabs.broken,slabs.landed,slabs.chain,slabs.held,slabs.hash);
}
static void clear_decks(void){memset(&slabs,0,sizeof slabs);}
typedef struct { PanelPoint p;unsigned age,seed; } DeckDust;
static DeckDust deck_dust[48];
static int deck_count;
static void deck_particles(void){
    for(int i=0;i<deck_count && fx_count<815;i++){
        DeckDust d=deck_dust[i];
        struct ShEnginePoint tip=project_piece(d.p);
        fx_depth=SDL_clamp(128+tip.Depth/48-2,2,254);
        float s=overall_scale*.055f;
        int hit=d.age>=DECK_IMPACT;
        float t=hit?(d.age-DECK_IMPACT)/15.f:d.age/(float)DECK_IMPACT;
        for(int j=0;j<6;j++){
            unsigned h=mix_citizen(d.seed+j);
            float x=tip.X+s*((int)(h%41)-20)*(.012f+t*.05f);
            float y=tip.Y+s*t*(hit?-.45f:1.55f*t)-(h%11)*s*.02f;
            float size=s*(hit?.35f+.55f*t:.046f);
            mote(x,y,size,size*.8f,hit?15:12,j+t*4,j+t*3,
                 hit?0xc2aa92:0xffbd66,(1-t)*(hit?.58f:.94f));
        }
    }
    fx_depth=0;
}
