// SPDX-License-Identifier: GPL-2.0-or-later
// Predict the same contacts as the facade renderer without submitting a
// single triangle. Keep a per-mission mask so a second wave cannot eject
// the same cabinet or shower of glass twice.
typedef struct {int owner,key;unsigned panes,boxes,slabs;} FallenMask;
static FallenMask fallen_mask[65536];
static void plan_contact(int owner,PanelPoint p,float nx,float nz,int type,float size,
                         unsigned seed,unsigned delay,int hot){
    Spill path;
    unsigned h=mix_citizen(seed);
    if(type<SPL_MONITOR){
        float shift=(int)(h%61)-30;
        p.x-=nz*shift;p.z+=nx*shift;
        size*=.72f+.12f*(h>>30);
    }
    spill_path(&path,owner,p,nx,nz,type,size,0,h);
    schedule_fall(&path,owner,env_tick+delay,hot);
}
static void street_plan(WallArrival a,int probe){
    int id=a.strike.id;
    Receiver b=find_receiver(a,probe);
    if(b.face<0 || !b.regular || b.kind<W_GLASS || b.kind>W_METAL)return;
    if(b.kind!=W_GLASS && a.strike.loss<=51)return;
    FallenMask *m=fallen_mask+b.face;
    if(m->owner!=id || m->key!=a.strike.key)*m=(FallenMask){.owner=id,.key=a.strike.key};
    Partial s={0};
    plan_receiver(&s,b,a);
    Uint32 end=a.stamp+150*256;
    ignite_planned(&s,end);
    // Resolve in chronological order, including torn conduits.
    if(s.burnt)for(unsigned t=0;t<=150;t++)spread_heat(&s,a.stamp+t*256,b.kind);
    float floors[3];
    floor_ages(&s,b.kind,end,floors);
    float nx=-b.uz,nz=b.ux;
    if(nx*(b.p.x-(things[id].X>>8))+nz*(b.p.z-(things[id].Z>>8))<0){nx=-nx;nz=-nz;}
    for(int k=0;k<6;k++){
        unsigned bit=1u<<k;
        if(!(s.planned&bit))continue;
        float offset=b.span*(.28f+.22f*(k%3)-b.u);
        PanelPoint pos={b.p.x+b.ux*offset+nx*8,b.p.y+b.height*(.34f+.32f*(k/3)-b.v),
                        b.p.z+b.uz*offset+nz*8};
        if(!(m->panes&bit) && b.kind!=W_METAL){
            m->panes|=bit;
            int glass=b.kind==W_GLASS;
            plan_contact(id,pos,nx,nz,glass?SPL_GLASS:SPL_PLASTER,glass?4.7f:7.f,
                         b.face*99u+11*k,(s.due[k]-a.stamp)/256,0);
        }
        if(k<3 && floors[k]>=18 && !(m->slabs&bit)){
            m->slabs|=bit;
            PanelPoint sill=pos;sill.y+=b.height*.08f;
            plan_contact(id,sill,nx,nz,SPL_PLASTER,8,b.face*29u+k,168-(int)floors[k],0);
        }
        int fitting=(k%3+(k>=3?2:0)+id%3)%3;
        if(!(s.burnt&bit) || (m->boxes&bit) || fitting==2)continue;
        m->boxes|=bit;
        pos.y-=b.height*.071f;
        float size=SDL_clamp(SDL_min(b.span*.033f,b.height*.047f),4.f,31.f);
        plan_contact(id,pos,nx,nz,fitting?SPL_RACK:SPL_MONITOR,size,b.face*79u+k,
                     14+(s.ignited[k]-a.stamp)/256,1);
    }
}
#include "street_fixture.inc"
static void plan_street_falls(int first){
    if(env_tick==1)memset(fallen_mask,0,sizeof fallen_mask);
    for(int i=first;i<arrival_count;i++)street_plan(arrivals[i],0);
    if(frontage_test==7){traffic_fixture();return;}
    if(frontage_test>=5 && env_tick==37){
        WallStrike hit={.id=75,.key=things[75].U.UObject.Object,.loss=300,.hot=!(frontage_test&1)};
        street_plan((WallArrival){hit,render_anim_turn},1);
    }
}
