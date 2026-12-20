// SPDX-License-Identifier: GPL-2.0-or-later
// Sample a short visual skid in map units, once per simulation turn.
// All native positions, collisions and selection data remain untouched.
enum { SKID_END=15 };
typedef struct {
    Uint32 stamp,tick;
    int uid,steps,contact,material;
    float age,radius;
    Slip path[SKID_END+1],velocity,position,edge;
} Skid;
static Skid skids[THINGS_LIMIT];
static int replace_shadow(ushort id){
    if(!fall_on || !fx_active || !actors_active)return 0;
    const struct Thing *t=(const struct Thing*)game_sort_sprites[id].SrcItem;
    if(!t || t->Type!=TT_PERSON || t->SubType!=SubTT_PERS_AGENT || (t->Flag&TngF_InVehicle))return 0;
    if(skid_test)return frames>=138;
    int i=t->ThingOffset;
    return i>0 && i<THINGS_LIMIT && worn[i].dead && worn[i].uid==t->U.UPerson.UniqueID &&
           render_anim_turn-worn[i].death>=7*256;
}

// Earliest entering time for the swept centre against a rubble footprint.
static float skid_hit(Slip p,Slip v,Slip c,float radius){
    float x=p.x-c.x,z=p.z-c.z,a=v.x*v.x+v.z*v.z,b=x*v.x+z*v.z;
    if(b>=0 || a<.0001f)return 1;
    float disc=b*b-a*(x*x+z*z-radius*radius);
    return disc<=0?1:SDL_clamp((-b-sqrtf(disc))/a,0.f,1.f);
}
static void skid_step(Skid *s,Uint32 now,int owner){
    Slip p=s->path[s->steps],v=s->velocity;
    float speed=hypotf(v.x,v.z),scale=21/SDL_max(1.f,speed);
    float reach=sweep_piece((PanelPoint){p.x,0,p.z},v.x,v.z,-v.z*scale,v.x*scale,owner);
    int material=W_STONE;
    for(int i=0;i<256;i++){
        const PanelPiece *q=pieces+i;
        if(!q->duration || (Sint32)(now-q->birth)<256*(q->delay+q->duration))continue;
        Slip c={q->origin.x+q->travel*q->nx+q->drift*q->ux,
                q->origin.z+q->travel*q->nz+q->drift*q->uz};
        float f=skid_hit(p,v,c,s->radius+.72f*q->width);
        if(f<reach){reach=f;material=q->kind;}
    }
    for(int i=0;i<48;i++){
        const FloorBay *q=bays+i;
        if(!q->width)continue;
        for(int k=0;k<4;k++){
            const Slider *b=q->slide+k;
            int landed=20+6*q->rank+22*(k/2)+2*(k&1);
            if(!b->radius || (Sint32)(now-q->start)<256*(landed+SLIDE_STEPS))continue;
            float f=skid_hit(p,v,b->path[SLIDE_STEPS],s->radius+b->radius);
            if(f<reach){reach=f;material=q->kind;}
        }
    }
    s->path[++s->steps]=(Slip){p.x+v.x*reach,p.z+v.z*reach};
    if(reach<1){
        s->contact=s->steps;s->material=material;
        float forward=s->radius/SDL_max(1.f,speed);
        s->edge=(Slip){p.x+v.x*(reach+forward),p.z+v.z*(reach+forward)};
        s->velocity=(Slip){0};
    }else{
        float friction=SDL_max(0.f,1-1.6f/SDL_max(1.f,speed));
        s->velocity=(Slip){v.x*friction,v.z*friction};
    }
}
static void blast_direction(const struct Thing *t,Wear *w){
    float best=.08f;
    for(int i=0;i<FRONT_LIMIT;i++){
        const Front *f=fronts+i;
        if(!f->radius || w->death-f->birth>10*256)continue;
        float x=(t->X>>8)-f->site.x,z=(t->Z>>8)-f->site.z;
        float d=hypotf(x,z),load=front_load(f,d);
        if(d<1 || load<=best || sweep_piece(f->site,x,z,0,0,-1)<1)continue;
        float a=t->U.UPerson.Angle*.7853981634f;
        w->lateral=(x*cosf(a)-z*sinf(a))/d;
        w->forward=(x*sinf(a)+z*cosf(a))/d;
        best=load;
    }
}
static void place_fall(const struct Thing *t,int *x0,int *y0){
    Wear *w=agent_wear(t);

    if(!w || !fx_active || (!skid_test && (!w->dead || wear_test)))return;
    int id=t->ThingOffset;
    Skid *s=skids+id;
    Uint32 stamp=skid_test?1:w->death;
    float age=(skid_test?(frames-110)*.25f:(render_anim_turn-stamp)/256.f)-7;
    Slip origin={t->X>>8,t->Z>>8};
    if(s->uid!=w->uid || s->stamp!=stamp || !s->tick){
        float a=t->U.UPerson.Angle*.7853981634f;
        float vx=w->lateral*cosf(a)+w->forward*sinf(a);
        float vz=-w->lateral*sinf(a)+w->forward*cosf(a);
        float speed=w->family==1?23:w->family==3?9:16;
        if(skid_test){
            int k=(wear_draws-1)&3;
            vx=k<2?-1:1;vz=k==0?-.38f:k==1?-.46f:.6f;speed=k?23-k*2:27;
            if(k==0){
                PanelPiece *q=&pieces[piece_cursor++%256];
                *q=(PanelPiece){.origin={origin.x-265,0,origin.z-101},.ux=0,.uz=1,.nx=1,
                    .width=62,.height=47,.landing=ground_height(origin.x-265,origin.z-101),
                    .duration=1,.birth=0,.kind=W_STONE,.seed=0x034e0213,.opacity=1};
                q->origin.y=q->landing;
            }
        }
        float f=speed/SDL_max(1.f,hypotf(vx,vz));
        *s=(Skid){.uid=w->uid,.stamp=stamp,.radius=98,.path={origin},.velocity={vx*f,vz*f}};
    }
    s->tick=crowd_tick;s->age=age;
    if(age<0)return;
    float u=SDL_min(age,(float)SKID_END);
    int k=SDL_min((int)u,SKID_END-1);
    while(s->steps<=k){
        Uint32 time=skid_test?render_anim_turn:stamp+(8+s->steps)*256;
        skid_step(s,time,id);
    }
    Slip a=s->path[k],b=s->path[k+1];
    s->position=(Slip){a.x+(b.x-a.x)*(u-k),a.z+(b.z-a.z)*(u-k)};
    Slip p=s->position;
    if(hypotf(p.x-origin.x,p.z-origin.z)>320){s->tick=0;return;}
    struct ShEnginePoint from=project_piece((PanelPoint){origin.x,ground_height(origin.x,origin.z),origin.z});
    struct ShEnginePoint to=project_piece((PanelPoint){p.x,ground_height(p.x,p.z),p.z});
    *x0+=to.X-from.X;*y0+=to.Y-from.Y;
    if(skid_test && !(frames&1))fprintf(stderr,"GL skid frame=%d slot=%d age=%.2f x=%.2f z=%.2f hit=%d dx=%d dy=%d\n",
        frames,wear_draws,age,p.x,p.z,s->contact,to.X-from.X,to.Y-from.Y);
}
static void draw_skids(void){
    if(!crowd_tick)return;
    for(int id=1;id<THINGS_LIMIT && fx_count<800;id++){
        Skid *s=skids+id;
        if(s->tick!=crowd_tick || s->age<0)continue;
        Slip p=s->position;
        floor_patch(CONTACT,p.x,p.z,107,0,0,81,.78f);
        if(s->age>SKID_END+6)continue;
        for(int j=0;j<s->steps;j++){
            float age=s->age-j;
            if(age<0 || age>=7 || (s->contact && j>=s->contact))continue;
            Slip q=s->path[j],next=s->path[j+1];
            if(j && q.x==next.x && q.z==next.z)continue;
            unsigned h=mix_citizen(37u*id+j);
            int hit=s->contact==j+1 && age>=1;
            if(hit)q=s->edge;
            float power=(hit?1.f:.46f)*(1-age/7);
            struct ShEnginePoint c=project_piece((PanelPoint){q.x,ground_height(q.x,q.z)+5+age*4,q.z});
            fx_depth=SDL_clamp(128+c.Depth/48-1,2,254);
            float r=overall_scale*(.009f+.002f*age);
            mote(c.X,c.Y,r,r*.65f,31,age/7,h%71,0xab9e90,power);
            if(hit)for(int n=0;n<6;n++){
                float a=n*2.4f+h%7,d=r*(age-1)*.86f;
                mote(c.X+cosf(a)*d,c.Y+sinf(a)*d*.5f-d*(1-age/6),
                    r*.23f,r*.12f,35,a+age,h%41,s->material==W_GLASS?0x98c9e6:0xb8a690,power);
            }
        }
    }
    fx_depth=0;
}
