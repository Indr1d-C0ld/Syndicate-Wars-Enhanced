// SPDX-License-Identifier: GPL-2.0-or-later
extern int bul_path_end(int,int,int,int *,int *,int *,int,struct Thing *,ubyte *);
// do_fvect_colide returns a list index. Adjacent tiles share its Vect.
static int cover_vector(unsigned hit){
    unsigned k=0u-hit;
    if(!game_col_vects_list || k==0 || k>=next_vects_list)return 0;
    int v=game_col_vects_list[k].Vect;
    return v<next_col_vect?v:0;
}
static int cover_owner(unsigned hit){
    if(!cover_vector(hit))return 0;
    int id=game_col_vects_list[0u-hit].Object;
    return id>0 && id<THINGS_LIMIT?id:0;
}
#include "tactical.inc"
static ExitRay cover_contact(unsigned hit,PanelPoint p,float dx,float dz,int power,int load,int bounce,Trace *q){
    int v=cover_vector(hit);
    if(v<=0 || v>=next_col_vect || !game_col_vects)return (ExitRay){0};
    struct ColVect c=game_col_vects[v];
    int owner=cover_owner(hit),kind=W_STONE;
    Receiver r={.face=-1};
    if(owner && things[owner].Type==TT_BUILDING){
        WallStrike a={.id=owner,.key=things[owner].U.UObject.Object,.point=p};
        r=find_receiver((WallArrival){a,render_anim_turn},0);
        if(r.face>=0 && r.cost<180)kind=r.kind;
        if(things[owner].SubType==SubTT_BLD_GATE)kind=W_METAL;
    }
    if(shot_gap(v,p)){
        if(q)q->marked=q->passed=1;
        return (ExitRay){.open=1,.path=THROUGH,.energy=power-2,.dx=dx,.dz=dz};
    }
    WeakSpot *s=cover_spot(v,c.Face,p);
    ExitRay out=strike_cover(s,kind,load,power,dx,dz,c.X2-c.X1,c.Z2-c.Z1,bounce);
    if(!out.open && s->wear==100)open_gap(s,owner,kind,dx,dz);
    if(q){
        q->material=kind;q->passed=out.open;
        if(out.open)q->marked=1;
        else if(r.face>=0 && r.cost<180){
            Scar *m=stamp_scar(owner,65536u+r.face,kind,p,render_anim_turn);
            m->hits=1+3*s->wear/100;
            if(m->hits>=4){scar_pending[r.face]=1;if(!m->fracture)m->fracture=render_anim_turn;}
            q->marked=1;
        }
    }
    return out;
}
static int vehicle_plate(int id,float dx,float dz,int hp,int energy,Trace *q){
    struct Thing *t=things+id;
    if(t->Type!=TT_VEHICLE)return hp;
    if(q)q->material=W_METAL;
    return plate_damage(id,t->U.UVehicle.UniqueID,t->U.UVehicle.AngleY,dx,dz,hp,energy);
}
// A quantised step can report the entry face at the starting point.
// Retry only that immediate self-contact, never a different obstacle.
static unsigned exit_query(struct Thing *src,PanelPoint p,int previous,float dx,float dz,
                           float slope,int radius,int *x,int *y,int *z,ubyte *status){
    int ex=*x,ey=*y,ez=*z;
    float reach=hypotf(ex-p.x,ez-p.z);
    unsigned hit=0;
    for(int skip=4;skip<=16 && skip<reach;skip*=2){
        int sx=roundf(p.x+skip*dx),sz=roundf(p.z+skip*dz);
        *x=ex;*y=ey;*z=ez;*status=0;
        hit=bul_path_end(sx,roundf(p.y/8+skip*slope),sz,x,y,z,radius,src,status);
        if(*status!=1 || cover_vector(hit)!=previous || *x!=sx || *z!=sz)break;
    }
    return hit;
}
// An empty result has no fallback target.
static void secondary_ray(struct Thing *src,PanelPoint p,int previous,float slope,float reach,
                          ExitRay ray,int load,int hp,int type,int initial){
    if(reach<16 || ray.energy<8)return;
    float dx=ray.dx,dz=ray.dz;
    if(dx!=0)reach=SDL_min(reach,((dx>0?32766:1)-p.x)/dx);
    if(dz!=0)reach=SDL_min(reach,((dz>0?32766:1)-p.z)/dz);
    if(reach<16)return;
    int x=roundf(p.x+dx*reach),z=roundf(p.z+dz*reach),y=roundf(p.y/8+slope*reach);
    ubyte status=0;
    unsigned hit=exit_query(src,p,previous,dx,dz,slope,ray.path==SPLINTER?12:50,&x,&y,&z,&status);
    if((hit&0x80000000) && cover_vector(hit)==previous)return;
    float distance=hypotf(x-p.x,z-p.z);
    if(distance<1 || distance>reach+2)return;
    int energy=ray.energy-(int)(distance/230);
    if(energy<=0)return;
    PanelPoint end={x,y*8.f,z};
    if((hit&0x80000000) && status==1)end=contact_point(cover_vector(hit),end,dx,dz,slope);
    Trace *q=NULL;
    if(fx_active){
        static unsigned serial;
        q=record_trace(0x20000+(++serial&65535),AMBER,p,end);
        q->path=ray.path;q->energy=energy;q->marked=!hit;
    }
    if(hit&0x80000000){
        if(status==1 && ray.path!=SPLINTER)cover_contact(hit,end,dx,dz,energy,load,1,q);
    }else if(hit && hit<THINGS_LIMIT && things+hit!=src && !(things[hit].Flag&TngF_Destroyed)){
        int damage=vehicle_plate(hit,dx,dz,SDL_max(1,hp*energy/initial),energy,q);
        thing_hit_by_bullet(things+hit,damage,x-p.x,y-p.y/8,z-p.z,src,type);
    }
}
// Negative return suppresses the native wall strike only for an existing hole.
int cover_shot(struct Thing *src,int w,int x,int y,int z,int ex,int ey,int ez,
               const int *aim,unsigned hit,int status,int hp,int type){
    Trace *q=workshop_trace(src,w,x,y,z,ex,ey,ez);
    if(!city_allowed() || hp<=0)return hp;
    int a=career_slot(src),j=bench_index(w);
    // Keep the actual first segment, including shots by off-screen NPCs.
    // The following turn handles witnesses outside the native shot loop.
    if(j>=0 && j<=2)civil_shot(x,y,z,ex,ey,ez);
    if(j<0 || j>2 || (a<0 && (!gap_count || status!=1)))return hp;
    Tuning g=a<0?(Tuning){0}:*tuning(a,j);
    int initial=(j==0?64:j==1?92:152)+(g.fitting==3?12:0);
    initial=initial*(g.load==1?145:g.load==2?69:100)/100;
    float len=hypotf(ex-x,ez-z);
    if(len<1)return hp;
    int energy=SDL_max(initial/3,initial-(int)(len/180));
    float dx=(ex-x)/len,dz=(ez-z)/len;
    if(hit && hit<THINGS_LIMIT)return vehicle_plate(hit,dx,dz,hp,energy,q);
    if(!(hit&0x80000000) || status!=1)return hp;
    float slope=(ey-y)/len;
    PanelPoint p=contact_point(cover_vector(hit),(PanelPoint){ex,ey*8.f,ez},dx,dz,slope);
    if(a<0){
        if(!shot_gap(cover_vector(hit),p))return hp;
        static unsigned hostile_serial;
        if(fx_active)q=record_trace(0x30000+(++hostile_serial&65535),shot_look(0,w),(PanelPoint){x,y*8.f,z},p);
    }
    if(q)q->to=p;
    ExitRay out=cover_contact(hit,p,dx,dz,energy,g.load,0,q);
    float left=hypotf(aim[0]-x,aim[2]-z)-hypotf(p.x-x,p.z-z);
    if(out.path)secondary_ray(src,p,cover_vector(hit),slope,SDL_min(left,out.energy*100.f),out,g.load,hp,type,initial);
    if(out.shards){
        int share=SDL_min(16,(energy-out.energy)/2);
        for(int side=-1;side<=1;side+=2){
            float angle=atan2f(dz,dx)+side*.32f+(g.load==2?3.141593f:0);
            ExitRay chip={.path=SPLINTER,.energy=share,.dx=cosf(angle),.dz=sinf(angle)};
            secondary_ray(src,p,cover_vector(hit),side*.018f,SDL_min(left,235.f),chip,g.load,hp,type,initial);
        }
    }
    return out.open?-1:hp;
}
// Hidden capture only. Query live geometry without applying native damage.
static void probe_cover(void){
    struct Thing *src=arc_person(0);
    for(int id=1;!src && id<THINGS_LIMIT;id++)if(things[id].Type==TT_PERSON)src=things+id;
    int hits=0,passed=0,owned=0,queries=0;
    for(int v=1;src && game_col_vects && v<next_col_vect && hits<32;v++){
        struct ColVect c=game_col_vects[v];
        float x=(c.X1+c.X2)*.5f,z=(c.Z1+c.Z2)*.5f;
        float len=hypotf(c.X2-c.X1,c.Z2-c.Z1);
        if(len<96 || x<512 || z<512 || x>32000 || z>32000)continue;
        float dx=(c.Z2-c.Z1)/len,dz=(c.X1-c.X2)/len;
        int y=(ground_height(x,z)>>3)+12;
        int ex=x+dx*290,ey=y,ez=z+dz*290;
        ubyte status=0;
        unsigned hit=bul_path_end(x-dx*240,y,z-dz*240,&ex,&ey,&ez,50,src,&status);
        queries++;
        if(status!=1 || cover_vector(hit)!=v)continue;
        hits++;
        PanelPoint p=contact_point(v,(PanelPoint){ex,ey*8.f,ez},dx,dz,0);
        owned+=cover_owner(hit)>0;
        ExitRay a=cover_contact(hit,p,dx,dz,240,1,0,NULL);
        ExitRay b=cover_contact(hit,p,-dx,-dz,64,0,0,NULL);
        if(a.path!=THROUGH || !b.open){
            fprintf(stderr,"GL cover stopped vector=%d path=%d open=%d\n",v,a.path,b.open);
            continue;
        }
        ex=p.x+dx*290;ey=y;ez=p.z+dz*290;
        hit=exit_query(src,p,v,dx,dz,0,50,&ex,&ey,&ez,&status);
        float travel=hypotf(ex-p.x,ez-p.z);
        if(cover_vector(hit)!=v && travel>4)passed++;
        else fprintf(stderr,"GL cover stopped vector=%d next=%d status=%d travel=%.2f hit=%u\n",
            v,cover_vector(hit),status,travel,hit);
    }
    fprintf(stderr,"GL cover native=%d owner=%d through=%d vectors=%d queries=%d\n",hits,owned,passed,next_col_vect,queries);
    clear_cover();
}
// Challenge only an already selected, hostile target. Two native casts must
// establish the opening and the target, with no friendly or wall in between.
int tactical_trigger(struct Thing *t){
    if(!city_allowed() || (!gap_count && (!t->PTarget || !burst_window(t))) || !defender(t))return 0;
    int j=bench_index(t->U.UPerson.CurrentWeapon);
    if(j<0 || j>2)return 0;
    Retreat *r=active_retreat(t);
    if(r && env_tick-r->start<SHOCK_TURNS)return -1;
    struct Thing *dst=t->PTarget;
    if(!dst || career_slot(dst)<0 || (t->Flag&(TngF_TriggerUse|TngF_WepCharging|TngF_ShootAtPos)) ||
       t->U.UPerson.WeaponTurn || dst->Health<=0 || (dst->Flag&TngF_InVehicle) ||
       !person_has_weapon_target_within_range(t,dst->ThingOffset))return 0;
    int support=j<2 && !r && covering_burst(t);
    if(!gap_count && !support)return 0;
    int x=t->X>>8,y=(t->Y>>8)+13,z=t->Z>>8;
    int ex=dst->X>>8,ey=(dst->Y>>8)+13,ez=dst->Z>>8;
    float len=hypotf(ex-x,ez-z);
    if(len<32)return 0;
    float dx=(ex-x)/len,dz=(ez-z)/len,slope=(ey-y)/len;
    int ax=ex,ay=ey,az=ez;
    ubyte status=0;
    unsigned hit=bul_path_end(x,y,z,&ax,&ay,&az,50,t,&status);
    if(status!=1)return support && hit==(unsigned)dst->ThingOffset;
    int v=cover_vector(hit);
    PanelPoint p=contact_point(v,(PanelPoint){ax,ay*8.f,az},dx,dz,slope);
    if(!shot_gap(v,p) || hypotf(ex-p.x,ez-p.z)<16)return 0;
    return exit_query(t,p,v,dx,dz,slope,50,&ex,&ey,&ez,&status)==(unsigned)dst->ThingOffset;
}
