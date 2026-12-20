// SPDX-License-Identifier: GPL-2.0-or-later
// A panel is parameterized from the model's vertical axis and horizontal span.
// Keep a separate stage for each quad so revisiting a street cannot replay a fall.
enum { CRACK_LEAD=6*256, CHAIN_INTERVAL=10*256 };
typedef struct {
    unsigned generation;
    int owner,stage,target,col;
    Uint32 due,start,released[3];
    float u,v;
} PanelStage;
static PanelStage panel_state[65536];
#include "partial.inc"
#include "pressure_face.inc"
static void reset_panels(void){
    memset(skids,0,sizeof skids);
    memset(braces,0,sizeof braces);brace_fixture=0;
    memset(fronts,0,sizeof fronts);pressure_panes=front_cursor=front_active=0;memset(signs,0,sizeof signs);
    reset_partial();
    reset_impacts();reset_scars();
    memset(panel_state,0,sizeof panel_state);
    memset(pieces,0,sizeof pieces);
    memset(loose,0,sizeof loose);floor_fire_count=0;
    memset(bays,0,sizeof bays);bay_cursor=0;
    piece_cursor=0;panel_contacts=chain_stage=0;chain_growth=0;
}
static void break_panel(int obj,int face,int first,int end){
    if(!fx_active || !wall_owner || !material_count || wall_test || first>=end)return;
    PanelStage *state=panel_state+face;
    float damage=fabsf(wall_damage);
    Partial *local=partials+face;
    if(!front_active && !signs[face].load && !(pressure_test==W_NEON && wall_owner==75 && face==3125) && !damage && !state->target && !scar_pending[face] && !local->planned &&
       !(breach_test && wall_owner==75 && face==3125))return;
    if(state->owner!=wall_owner || state->generation!=generation[wall_owner])
        *state=(PanelStage){.generation=generation[wall_owner],.owner=wall_owner};

    struct SingleObject *o=game_objects+obj;
    PanelPoint p[4];int sx[4],sy[4];
    float low=1e6f,high=-1e6f,span=0,ux=0,uz=0;
    for(int k=0;k<4;k++){
        int id=game_object_faces4[face].PointNo[k];
        if(id<0 || id>=next_object_point)return;
        struct SinglePoint v=game_object_points[id];
        struct SpecialPoint screenpt=game_screen_point_pool[v.PointOffset];
        sx[k]=screenpt.X+dword_176D00;sy[k]=screenpt.Y+dword_176D04;
        p[k]=(PanelPoint){o->MapX+v.X,o->OffsetY+v.Y,o->MapZ+v.Z};
        low=SDL_min(low,p[k].y);high=SDL_max(high,p[k].y);
        float dx=p[k].x-p[0].x,dz=p[k].z-p[0].z;
        float dist=hypotf(dx,dz);
        if(dist>span){span=dist;ux=dx/dist;uz=dz/dist;}
    }
    float height=high-low;
    int kind=hi_vertices[first*3].kind;
    int narrow=span<100 || span<.72f*height;
    if(height<84 || span<32 || span>4096 || height>4096)return;
    if(narrow && kind!=W_BOARD && kind!=W_NEON)return;
    float u[4],v[4];
    for(int k=0;k<4;k++){
        float dx=p[k].x-p[0].x,dz=p[k].z-p[0].z;
        u[k]=(dx*ux+dz*uz)/span;v[k]=(p[k].y-low)/height;
        if(fabsf(dx*uz-dz*ux)>span*.06f || fabsf(u[k]-roundf(u[k]))>.08f ||
           fabsf(v[k]-roundf(v[k]))>.08f)return;
    }
    if((front_active || signs[face].load || pressure_test==W_NEON) && (!narrow || kind==W_NEON) && !state->stage)
        pressure_face(local,face,kind,first,end,(PanelPoint){p[0].x,low,p[0].z},
                      ux,uz,span,height,u,v,sx,sy);
    if(!narrow && kind>=W_GLASS && kind<=W_METAL)
        partial_face(local,face,kind,first,end,(PanelPoint){p[0].x,low,p[0].z},
                     ux,uz,span,height,u,v,sx,sy,state);
    if(!damage){state->stage=state->target=0;return;}
    static const float limits[][3]={
        {1,1,1},{.22f,.44f,.72f},{.4f,.65f,.88f},{.35f,.58f,.8f},
        {.2f,.5f,.77f},{.3f,.54f,.75f}
    };
    const float *threshold=limits[kind];
    int stage=(damage>=threshold[0])+(damage>=threshold[1])+(damage>=threshold[2]);
    // Keep previously detached sections if an older contact leaves the history.
    if(walls[wall_owner].hp<walls[wall_owner].peak)stage=SDL_max(state->stage,stage);
    if(!stage)return;
    // Control boxes and light strips can short out without shedding the pillar.
    if(narrow){
        if(stage>state->stage && render_anim_turn-last_loss[wall_owner]<=4*256){
            PanelPoint mid={p[0].x+ux*span*.5f,low+height*.5f,p[0].z+uz*span*.5f};
            surface_hit(wall_owner,face,kind,stage,mid,last_loss[wall_owner]);
        }
        state->stage=stage;
        return;
    }
    WallState *wall=walls+wall_owner;
    if(!state->target){
        state->u=.5f;state->v=.48f;
        // Anchor once per damaged face. Following hits must not move old cracks.
        if(local->planned && local->owner==wall_owner && local->version==generation[wall_owner]){
            state->u=local->u;state->v=local->v;
        }else if(wall->hits){
            HitPoint hit=wall->marks[(wall->hits-1)%4];
            state->u=SDL_clamp(((hit.x-p[0].x)*ux+(hit.z-p[0].z)*uz)/span,.06f,.94f);
            state->v=SDL_clamp((hit.y-low)/height,.06f,.94f);
        }else if(room_test){state->u=.73f;state->v=.68f;}else if(chain_test){state->u=.29f;state->v=.57f;}
        state->col=state->u<.39f?0:state->u>.61f?2:1;
        state->start=last_loss[wall_owner];
    }
    if(stage>state->target){
        if(state->target==state->stage)
            state->due=last_loss[wall_owner]+(stage>state->stage+1?CRACK_LEAD:0);
        state->target=stage;
    }
    // A single large loss can breach multiple sections. Measure the next
    // release from the previous deadline, even when frames are skipped.
    static const int order[][3]={{0,1,2},{1,0,2},{2,1,0}};
    int old=state->stage;
    Uint32 release=state->due;
    while(state->stage<state->target && (Sint32)(render_anim_turn-state->due)>=0){
        state->released[order[state->col][state->stage]]=state->due;
        state->stage++;
        state->due+=CHAIN_INTERVAL;
    }
    stage=state->stage;
    float growth=SDL_min(1.f,(render_anim_turn-state->start)/(float)CRACK_LEAD)*(.54f+.36f*damage);
    float ages[4]={-1,-1,-1,SDL_min(64.f,(render_anim_turn-state->start)/256.f)};
    float levels[4]={0};
    Uint32 pressure[3]={0};
    for(int i=0;i<stage;i++){
        int bay=order[state->col][i];
        ages[bay]=SDL_min(512.f,(render_anim_turn-state->released[bay])/256.f);
    }
    if(stage && kind>=W_GLASS && kind<=W_METAL){
        interiors.open+=stage;
        float age=ages[state->col];
        for(int floor=0;floor<2;floor++){
            unsigned key=mix_citizen(37u*face+floor);
            float start=4.f+(key%5)+(floor?14.f:0.f);
            float burn=stage>=2?ages[order[state->col][1]]-start:-1.f;
            float heat=SDL_clamp(burn*.17f,0.f,1.f)*SDL_clamp((138.f-burn)/24.f,0.f,1.f);
            // Power drops independently on the two levels, then stays off.
            float power=(age<52.f+floor*12 && (mix_citizen(key+((unsigned)age/3))&7)>1)?1.f:.06f;
            if(age>68)power=0;
            levels[floor]=heat;levels[floor+2]=power;
            interiors.flames+=heat>.05f;
            interiors.lit+=power>.5f;
            float along=span*(.28f+.22f*order[state->col][floor && stage>=2?1:0]);
            float outX=-uz,outZ=ux;
            if(outX*(p[0].x-wall->x)+outZ*(p[0].z-wall->z)<0){outX=-outX;outZ=-outZ;}
            PanelPoint base={p[0].x+ux*along+outX*12,low+height*(.34f+.32f*floor),
                             p[0].z+uz*along+outZ*12};
            // Each floor has one finite pressure pulse during severe damage.
            float delay=22.f+(key%7)+floor*7.f;
            float blast=stage==3?(burn-delay)/12.f:-1.f;
            if(stage==3)pressure[floor]=state->released[order[state->col][1]]+
                (Uint32)((start+delay)*256);
            float flash=blast>=0 && blast<1?(1-blast)*(1-blast):0;
            if(burn>=0 && burn<186 && vent_count<4)
                vents[vent_count++]=(Vent){base,outX,outZ,burn,heat,blast,key,wall_owner,138.f};
            if(interiors.count>=4 || age<1 || (heat<.05f && power<.5f))continue;
            interiors.lights[interiors.count++]=(SurfaceLamp){base.x,base.y,base.z,
                heat>.05f?heat*(103+14*sinf(age+floor))+150*flash:56,heat>.05f?-1:-3};
        }
    }
    if(chain_test){chain_stage=stage;chain_growth=growth;}
    for(int j=first*3;j<end*3;j++){
        SampleVertex *sv=hi_vertices+j;
        int k=0;
        while(k<4 && (sv->x!=sx[k] || sv->y!=sy[k]))k++;
        if(k==4)return;
        memcpy(sv->timing,ages,sizeof ages);memcpy(sv->levels,levels,sizeof levels);
        sv->pu=u[k];sv->pv=v[k];
        sv->hitU=state->u;sv->hitV=state->v;sv->growth=growth;sv->originCol=state->col;
    }
    for(int j=first*3;j<end*3;j++)hi_vertices[j].stage=stage;
    float nx=-uz,nz=ux;
    if(nx*(p[0].x-wall->x)+nz*(p[0].z-wall->z)<0){nx=-nx;nz=-nz;}
    if(old<3 && stage==3 && kind>=W_GLASS && kind<=W_METAL){
        for(int i=0;i<3;i++){
            float mid=.28f+.22f*order[state->col][i];
            PanelPoint site={p[0].x+ux*span*mid,low,p[0].z+uz*span*mid};
            fracture_floor(site,ux,uz,nx,nz,span*.105f,height,i,kind,
                           state->released[order[state->col][2]],mix_citizen(3u*face+i),pressure[i]);
        }
    }
    for(int s=old;s<stage;s++,release+=CHAIN_INTERVAL){
        if(render_anim_turn-release>4*256)continue;
        float mid=.28f+.22f*order[state->col][s];
        PanelPoint site={p[0].x+ux*span*mid+nx*8,low+height*.48f,p[0].z+uz*span*mid+nz*8};
        surface_hit(wall_owner,face,kind,s+1,site,release);
        for(int k=0;k<4;k++){
            int cell=order[state->col][s]+3*(k/2);
            if(local->owner==wall_owner && local->version==generation[wall_owner] &&
               (local->open&(1u<<cell)))continue;
            float along=span*(mid+((k&1)?.055f:-.055f));
            PanelPoint origin={p[0].x+ux*along,low+height*((k&2)?.66f:.34f),p[0].z+uz*along};
            release_piece(origin,ux,uz,nx,nz,span*.054f,height*.156f,mix_citizen(face*16u+s*4+k),release,kind,
                1.35f*(k ^ (state->u>.5f?1:0) ^ (state->v>.60f?2:0)),0);
        }
    }
}
