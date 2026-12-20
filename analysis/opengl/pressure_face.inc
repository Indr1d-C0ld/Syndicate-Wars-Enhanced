// SPDX-License-Identifier: GPL-2.0-or-later
typedef struct {int owner;unsigned version;Uint32 stamp;float load,u;} SignFlex;
static SignFlex signs[65536];
static void pressure_face(Partial *s,int face,int kind,int first,int end,
    PanelPoint base,float ux,float uz,float span,float height,const float *u,const float *v,
    const int *sx,const int *sy){
    if(pressure_test && (wall_owner!=75 || face!=3125))return;
    if(kind!=W_GLASS && kind!=W_NEON)return;
    SignFlex *sign=signs+face;
    if(sign->owner!=wall_owner || sign->version!=generation[wall_owner])
        *sign=(SignFlex){.owner=wall_owner,.version=generation[wall_owner]};
    if(kind==W_GLASS && (s->owner!=wall_owner || s->version!=generation[wall_owner]))
        *s=(Partial){.owner=wall_owner,.version=generation[wall_owner]};
    for(int i=0;i<FRONT_LIMIT && front_active;i++){
        Front *f=fronts+i;
        if(!f->radius)continue;
        float along=((f->site.x-base.x)*ux+(f->site.z-base.z)*uz)/span;
        for(int k=0;k<(kind==W_NEON?1:6);k++){
            float x=kind==W_NEON?SDL_clamp(along,.12f,.88f):.28f+.22f*(k%3);
            float y=kind==W_NEON?.5f:.34f+.32f*(k/3);
            float dx=base.x+span*x*ux-f->site.x,dz=base.z+span*x*uz-f->site.z;
            float dy=base.y+height*y-f->site.y;
            float d=sqrtf(dx*dx+dz*dz+dy*dy);
            float force=front_load(f,d);
            if(force<(kind==W_NEON?.018f:.115f))continue;
            Uint32 at=f->birth+lrintf(256*d/f->speed);
            if((Sint32)(render_anim_turn-at)<0)continue;
            int planned=kind==W_GLASS && (s->planned&(1u<<k));
            int hot=f->profile==INCENDIARY || f->profile==PLASMA ||
                    (f->profile==CONVENTIONAL && f->power>=1.3f);
            if(planned && (!hot || s->fuel || s->burnt))continue;
            if(kind==W_NEON && sign->load && (Sint32)(at-sign->stamp)<=0)continue;
            if(sweep_piece(f->site,dx,dz,0,0,wall_owner)<1){pressure_stats.blocked++;continue;}
            if(kind==W_GLASS){
                if(!s->planned){s->u=x;s->v=y;}
                // Hot gas enters through one breach. A slow flame front
                // leaves the upper course supported until the lintel fails.
                if(!planned && f->profile==INCENDIARY && k>=3 && force<.44f)continue;
                if(!planned)plan_cell(s,k,at+512,along>x,2);
                if(hot && !s->fuel && !s->burnt){
                    s->fuel=k+1;
                    s->depth=f->depth;
                    s->ignition=at+6*256;
                    if((Sint32)(s->ignition-s->due[k])<0)s->ignition=s->due[k]+3*256;
                }
                if(planned)continue;
                pressure_stats.glass++;
                if(pressure_test)pressure_panes|=1u<<k;
            }else{
                sign->stamp=at;sign->load=SDL_min(1.f,force*2.7f);sign->u=x;
                if(render_anim_turn-at<512)
                    surface_hit(wall_owner,face,W_NEON,1,(PanelPoint){base.x+span*x*ux,base.y+height*y,base.z+span*x*uz},at);
            }
        }
    }
    if(kind!=W_NEON || (!sign->load && !pressure_test))return;
    float age=(render_anim_turn-sign->stamp)/256.f;
    float flex=sign->load*(.23f+.77f*expf(-.093f*age)*sinf(age*.94f));
    pressure_stats.signs+=sign->load>0;pressure_stats.bend=flex;pressure_stats.peak=sign->load;
    for(int i=first*3;i<end*3;i++){
        SampleVertex *sv=hi_vertices+i;
        for(int k=0;k<4;k++)if(sv->x==sx[k] && sv->y==sy[k]){
            sv->pu=u[k];sv->pv=v[k];sv->growth=pressure_test?-2:-1;sv->hitU=sign->u;
            sv->hitV=flex;sv->originCol=sign->load;sv->timing[3]=SDL_min(64.f,age);break;
        }
    }
}
