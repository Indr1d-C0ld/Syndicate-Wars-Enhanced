// SPDX-License-Identifier: GPL-2.0-or-later
#include "player.h"
// Six pieces of cladding, two rigid fragments per piece. The native
// building health pipeline remains authoritative for whole-bay failures.
typedef struct {
    int owner;
    unsigned version,planned,open,reverse,detached;
    Uint32 due[6],ignited[6];
    unsigned burnt,sources,weakened,ejected;
    Uint8 lead[6],fuel,depth,duct,vented,dumped,transmitted;
    Uint32 ignition,duct_at;
    float u,v;
} Partial;
static Partial partials[65536];
static void reset_partial(void){memset(partials,0,sizeof partials);memset(spills,0,sizeof spills);spill_cursor=0;}
static void plan_cell(Partial *s,int k,Uint32 due,int reverse,int lead){
    unsigned bit=1u<<k;
    if(s->planned&bit && (Sint32)(s->due[k]-due)<=0)return;
    s->lead[k]=lead;
    s->due[k]=due;
    s->planned|=bit;
    s->reverse=(s->reverse&~bit)|(reverse?bit:0);
}
static void plan_partial(Partial *s,float u,float v,int hits,Uint32 first,Uint32 next,int kind){
    if(hits<4 || u<.17f || u>.83f || v<.18f || v>.82f)return;
    int col=SDL_min(2,(int)((u-.17f)/.22f)),floor=v>=.5f;
    int k=col+3*floor,dir=u>.28f+col*.22f;
    int adjacent=col==1?(dir?2:0):1;
    int lead=kind==W_GLASS?2:kind==W_METAL?6:4;
    if(!s->planned){s->u=u;s->v=v;}
    plan_cell(s,k,first+lead*256,dir,lead);
    if(hits<5)return;
    // Losing the lower support pulls the panel above down first. A high
    // opening tears sideways before its lower edge gives way.
    plan_cell(s,col+3*(1-floor),next+(lead+(floor?10:1))*256,dir,lead+(floor?10:1));
    plan_cell(s,adjacent+3*floor,next+(lead+(floor?1:10))*256,adjacent<col,lead+(floor?1:10));
}
#include "breach_fire.inc"
#include "storey.inc"
static void partial_fixture(PanelPoint base,float ux,float uz,float span,float height){
    static const int times[]={70,86,102,120,158,244};
    if(fixture_step>=(breach_fire_test?6:5) || frames<times[fixture_step])return;
    PanelPoint far={base.x+span*ux,base.y,base.z+span*uz};
    int left=project_piece(base).X<project_piece(far).X;
    float u=((breach_test!=2)==left)?.28f:.72f;
    float v=breach_test!=2?.34f:.66f;
    PanelPoint pt={base.x+span*u*ux,base.y+height*v,base.z+span*u*uz};
    if(fixture_step==5){
        emit_pulse(FIRE_FX,-6000,pt.x,pt.y,pt.z,9,2);
        fixture_step++;
        return;
    }
    struct Thing *agent=players[local_player_no].MyAgent[3];
    if(!agent || agent->Type!=TT_PERSON)return;
    PanelPoint from={agent->X>>8,(agent->Y>>5)+135,agent->Z>>8};
    record_trace(-5400-fixture_step,RUBY,from,pt);
    fixture_step++;
}
static void partial_face(Partial *s,int face,int kind,int first,int end,
                         PanelPoint base,float ux,float uz,float span,float height,
                         const float *u,const float *v,const int *sx,const int *sy,
                         const PanelStage *native){
    if(s->owner!=wall_owner || s->version!=generation[wall_owner])
        *s=(Partial){.owner=wall_owner,.version=generation[wall_owner]};
    if(breach_test && wall_owner==75 && face==3125)partial_fixture(base,ux,uz,span,height);
    if(scar_pending[face]){
        for(int i=0;i<SCAR_LIMIT;i++){
            Scar *m=scars+i;
            if(m->owner!=wall_owner || m->version!=s->version ||
               m->face!=65536u+face || m->hits<4)continue;
            float x=((m->p.x-base.x)*ux+(m->p.z-base.z)*uz)/span;
            plan_partial(s,x,(m->p.y-base.y)/height,m->hits,m->fracture,m->spread,kind);
        }
        scar_pending[face]=0;
    }
    if(!s->planned)return;
    float nx=-uz,nz=ux;
    if(nx*(base.x-walls[wall_owner].x)+nz*(base.z-walls[wall_owner].z)<0){nx=-nx;nz=-nz;}
    PanelPoint centres[6];
    for(int k=0;k<6;k++){
        float mid=.28f+.22f*(k%3);
        centres[k]=(PanelPoint){base.x+span*ux*mid+nx*8,base.y+height*(.34f+.32f*(k/3)),base.z+span*uz*mid+nz*8};
    }
    if(!native->stage)heat_face(s,centres,kind,render_anim_turn);
    if(pressure_test && face==3125)
        fprintf(stderr,"GL cascade frame=%d burnt=%u weak=%u open=%u ejected=%u depth=%u\n",
            frames,s->burnt,s->weakened,s->open,s->ejected,s->depth);
    // A cold breach cannot release masonry. All six openings must have
    // lost support and burned. The centre fails before the outer anchors.
    if(!native->stage && s->open==63 && s->burnt==63 && header_count+3<=36){
        Uint32 latest=s->ignited[0];
        for(int k=1;k<6;k++)if((Sint32)(s->ignited[k]-latest)>0)latest=s->ignited[k];
        int steel=kind==W_METAL || kind==W_BOARD;
        for(int k=0;k<3;k++){
            unsigned seed=mix_citizen(face*47u+k);
            int delay=(steel?23:15)+(k==1?0:k==0?7:13);
            float w=span*.108f,d=SDL_clamp(span*.045f,13.f,48.f);
            PanelPoint p=centres[k+3];
            p.y+=height*.176f;
            p.x+=nx*d;p.z+=nz*d;
            float run=SDL_clamp(span*(k==1?.26f:.16f),64.f,264.f);
            run*=sweep_piece(p,nx*run,nz*run,w*ux,w*uz,wall_owner);
            headers[header_count++]=(Lintel){p,ux,uz,nx,nz,w,d,
                SDL_clamp(height*(steel?.022f:.039f),7.f,27.f),run,
                latest+delay*256,seed,k-1,steel?W_METAL:W_STONE,
                (s->ejected & (9u<<k))!=0};
        }
    }
    float ages[6]={0},flames[6]={0};
    for(int k=0;k<6;k++){
        if(!(s->planned&(1u<<k)))continue;
        int col=k%3;
        if(native->stage && native->released[col] && !(s->open&(1u<<k)))continue;
        float age=(Sint32)(render_anim_turn-s->due[k])/256.f;
        int reverse=(s->reverse>>k)&1;
        float lead=s->lead[k],lag=hinge_lag(kind);
        if(age<0){
            if(native->stage || age<=-lead || hanging_count+2>48)continue;
            float progress=1+age/lead;
            ages[k]=reverse?-1:1;
            flames[k]=-progress-((s->transmitted>>k)&1)*2.f; // negative values describe pre-release strain
            for(int j=0;j<2;j++){
                float side=span*(j?.055f:-.055f);
                PanelPoint p=centres[k];
                p.x+=side*ux;p.z+=side*uz;
                float w=span*.054f,h=height*.156f;
                piece_size(kind,&w,&h);
                float tilt=hinge_angle(progress,kind,j^reverse);
                hanging[hanging_count++]=(PanelPiece){
                    .origin=hinge_centre(p,nx,nz,h,tilt),.ux=ux,.uz=uz,.nx=nx,.nz=nz,
                    .width=w,.height=h,.duration=1,.birth=render_anim_turn,
                    .seed=mix_citizen(17u*face+2*k+j),.kind=kind,.tilt=tilt,
                    .opacity=SDL_min(1.f,progress*4)};
            }
            continue;
        }
        ages[k]=(1+SDL_min(512.f,age))*(reverse?-1:1);

        PanelPoint pos=centres[k];
        float y=pos.y;
        if(!native->stage && (s->burnt&(1u<<k)))
            flames[k]=vent_cell(s,k,face,kind,pos,nx,nz);
        else if(!native->stage && interiors.count<4 && age>2){
            float power=63+9*cosf(SDL_min(age,24.f)*1.3f);
            interiors.lights[interiors.count++]=(SurfaceLamp){pos.x,pos.y,pos.z,power,-3};
        }
        if(!native->stage && strut_count<32 && age>=lag){
            struts[strut_count++]=(Strut){pos,ux,uz,nx,nz,span*.088f,height*.14f,
                age-lag,flames[k]-1,mix_citizen(31u*face+k)};
        }
        unsigned bit=1u<<k;
        if(!native->stage && flames[k]>=15 && !(s->vented&bit)){
            int fitting=(col+(k>=3?2:0)+wall_owner%3)%3;
            s->vented|=bit;
            if(fitting!=2){
                PanelPoint lower=pos;
                lower.y-=height*.071f;
                float size=SDL_clamp(SDL_min(span*.033f,height*.047f),4.f,31.f);
                spill_batch(lower,nx,nz,fitting?SPL_RACK:SPL_MONITOR,1,size,
                            s->ignited[k]+14*256,face*79u+k);
            }
        }
        if(s->detached&bit)continue;
        if(kind==W_GLASS || kind==W_STONE)
            spill_batch(pos,nx,nz,kind==W_GLASS?SPL_GLASS:SPL_PLASTER,6,
                        kind==W_GLASS?4.7f:7.f,s->due[k],face*99u+11*k);
        s->open|=1u<<k;s->detached|=1u<<k;
        if(age<4)surface_hit(wall_owner,face,kind,1,pos,s->due[k]);
        for(int j=0;j<2;j++){
            float side=span*(j?.055f:-.055f);
            PanelPoint origin={pos.x+side*ux,y,pos.z+side*uz};
            release_piece(origin,ux,uz,nx,nz,span*.054f,height*.156f,
                mix_citizen(17u*face+2*k+j),s->due[k],kind,(j^reverse)*lag,hinge_angle(1,kind,j^reverse));
        }
    }
    float floors[3];
    floor_ages(s,kind,render_anim_turn,floors);
    for(int k=0;k<3;k++)if(!native->stage && floors[k]>=18 && !(s->dumped&(1u<<k))){
        s->dumped|=1u<<k;
        PanelPoint sill=centres[k];
        sill.y+=height*.08f;
        spill_batch(sill,nx,nz,SPL_PLASTER,9,8.f,
                    render_anim_turn-(Uint32)((floors[k]-18)*256),face*29u+k);
    }
    for(int i=first*3;i<end*3;i++){
        SampleVertex *sv=hi_vertices+i;
        for(int j=0;j<4;j++)if(sv->x==sx[j] && sv->y==sy[j]){
            sv->pu=u[j];sv->pv=v[j];
            memcpy(sv->floors,floors,sizeof floors);
            memcpy(sv->flames,flames,sizeof flames);
            memcpy(sv->partial,ages,sizeof ages);
            break;
        }
    }
}
static void report_partial(void){
    Partial *s=&partials[3125];
    fprintf(stderr,"GL hinge frame=%d held=%d tilt=%.3f\n",frames,hanging_count,hanging_count?hanging[0].tilt:0);
    if(breach_fire_test)fprintf(stderr,"GL heat frame=%d burnt=%02x weak=%02x ejected=%02x jets=%d smoke=%d blasts=%d\n",
        frames,s->burnt,s->weakened,s->ejected,vent_stats.jets,vent_stats.smoke,vent_stats.bursts);
    fprintf(stderr,"GL partial frame=%d planned=%02x open=%02x panels=%u falling=%d settled=%d native=%d\n",
            frames,s->planned,s->open,piece_cursor,panel_stats.falling,panel_stats.settled,panel_state[3125].stage);
}
