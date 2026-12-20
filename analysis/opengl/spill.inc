// SPDX-License-Identifier: GPL-2.0-or-later
// Sample a fixed series of ballistic arcs in map space. The contact
// times are independent of frame rate, zoom and draw order.
enum { SPL_GLASS, SPL_PLASTER, SPL_MONITOR, SPL_RACK, SPILL_CAP=192 };
typedef struct {
    PanelPoint p;
    float ux,uz,size,along[4],floor[4],time[4],up[3];
    Uint32 born,seed;
    int type;
} Spill;
typedef struct {PanelPoint pos; float turn,ground,since;int hits;} SpillPose;
static Spill spills[SPILL_CAP];
static unsigned spill_cursor;
static int spill_boxes;
static float spill_time(float up,float height){
    return (up+sqrtf(up*up+7.6f*SDL_max(0.f,height)))/3.8f;
}
static void spill_path(Spill *s,int owner,PanelPoint p,float nx,float nz,int type,float size,Uint32 born,unsigned seed){
    *s=(Spill){.p=p,.type=type,.size=size,.born=born,.seed=seed};
    float drift=((int)(seed&255)-128)*.005f;
    float norm=1/sqrtf(1+drift*drift);
    s->ux=(nx-drift*nz)*norm;s->uz=(nz+drift*nx)*norm;
    float speed=(type==SPL_GLASS?15:type==SPL_PLASTER?6:14)+(seed>>8)%9;
    float up=5+(seed>>16)%11;
    float rest=type==SPL_GLASS?.52f:type==SPL_PLASTER?.21f:.31f;
    float grip=type==SPL_GLASS?.68f:type==SPL_PLASTER?.26f:.42f;
    float radius=type>=SPL_MONITOR?size*1.35f:size;
    s->floor[0]=p.y;
    for(int i=0;i<3;i++){
        float floor=ground_height(p.x,p.z);
        float dt=spill_time(up,p.y-floor);
        float dx=s->ux*speed*dt,dz=s->uz*speed*dt;
        float limit=sweep_piece(p,dx,dz,-radius*s->uz,radius*s->ux,owner);
        p.x=SDL_clamp(p.x+dx*limit,1.f,32510.f);p.z=SDL_clamp(p.z+dz*limit,1.f,32510.f);
        floor=support_height(p.x,p.z,radius,0,0,radius);
        dt=spill_time(up,p.y-floor);
        s->time[i+1]=s->time[i]+dt;
        s->along[i+1]=hypotf(p.x-s->p.x,p.z-s->p.z);
        s->up[i]=up;s->floor[i+1]=p.y=floor;
        up=SDL_max(0.f,3.8f*dt-up)*rest;
        speed=limit<1?0:speed*grip;
    }
}
static void spill_launch(PanelPoint p,float nx,float nz,int type,float size,Uint32 born,unsigned seed){
    spill_path(spills+spill_cursor++%SPILL_CAP,wall_owner,p,nx,nz,type,size,born,seed);
}
static SpillPose spill_pose(const Spill *s,float age){
    int i=0;
    while(i<3 && age>=s->time[i+1])i++;
    float dt=age-s->time[i],dist=s->along[i],y=s->floor[i],turn=1;
    if(i<3){
        float t=dt/SDL_max(.001f,s->time[i+1]-s->time[i]);
        dist+=(s->along[i+1]-dist)*t;
        y+=dt*(s->up[i]-1.9f*dt);
        turn=i==0?.79f*t:i==1?.79f+.16f*t:.95f+.05f*t;
    }
    float x=s->p.x+dist*s->ux,z=s->p.z+dist*s->uz;
    float h=ground_height(x,z);
    return (SpillPose){{x,SDL_max(y,h),z},turn,h,dt,i};
}
static void spill_particles(void){
    int air=0,bounce=0,rest=0,counts[4]={0};
    for(int i=0;i<SPILL_CAP;i++){
        const Spill *s=spills+i;
        float age=(Sint32)(render_anim_turn-s->born)/256.f;
        if(!s->size || age<0 || age>300)continue;
        SpillPose q=spill_pose(s,age);
        counts[s->type]++;
        if(!q.hits)air++;else if(q.hits<3)bounce++;else rest++;
        if(fx_count>=812 || fabsf(q.pos.x-engn_xc)>9500 || fabsf(q.pos.z-engn_zc)>9500)continue;
        struct ShEnginePoint tip=project_piece(q.pos);
        struct ShEnginePoint foot=project_piece((PanelPoint){q.pos.x,q.ground,q.pos.z});
        // Measure the local scale on the map rather than assuming a
        // fixed relation between sprite zoom and world units.
        PanelPoint axis=q.pos;
        axis.x+=96;
        struct ShEnginePoint right=project_piece(axis);
        axis.x-=96;axis.z+=96;
        struct ShEnginePoint back=project_piece(axis);
        float px=hypotf(right.X-tip.X,back.X-tip.X)/96.f;
        float r=SDL_max(1.25f,s->size*px);
        fx_depth=SDL_clamp(128+tip.Depth/48-2,2,254);
        int glass=s->type==SPL_GLASS;
        float a=s->seed%23+(glass?14.f:7.f)*q.turn;
        if(q.hits>=2){
            float groundAngle=atan2f((right.Y-tip.Y)*s->ux+(back.Y-tip.Y)*s->uz,
                                     (right.X-tip.X)*s->ux+(back.X-tip.X)*s->uz);
            float blend=SDL_clamp((age-s->time[2])/SDL_max(.01f,s->time[3]-s->time[2]),0.f,1.f);
            a+=remainderf(groundAngle-a,3.14159265f)*blend;
        }
        float fade=SDL_clamp((300-age)/20,0.f,1.f);
        if(q.hits<3 || s->type>=SPL_MONITOR)
            mote(foot.X,foot.Y,r*1.12f,r*.44f,0,0,0,0x100d17,.54f*fade);
        if(s->type<SPL_MONITOR){
            int rgb=glass?(sinf(a*2+s->seed%19)>.61f?0xe3ffff:0x68b6d2):s->seed&1?0xaf9980:0x766359;
            mote(tip.X,tip.Y,r,r*(glass?.36f:.72f),3,a,0,rgb,fade);
            if(glass && q.hits && q.hits<3 && q.since<1.6f)
                mote(tip.X,tip.Y,r*1.8f,r*.38f,2,.1f,0,0xb5faff,1-q.since/1.6f);
        }
        float dust=(age-s->time[1])/11;
        if(!glass && dust>=0 && dust<1){
            float d=r*(1+2*dust);
            mote(foot.X+wind_x*d*dust,foot.Y-d*dust,d,d*.68f,15,a,dust*4,0xbca48b,.6f*(1-dust));
        }
    }
    if(frontage_test && frames%10==0)
        fprintf(stderr,"GL spill frame=%d glass=%d plaster=%d monitor=%d rack=%d air=%d bounce=%d rest=%d boxes=%d\n",
            frames,counts[0],counts[1],counts[2],counts[3],air,bounce,rest,spill_boxes);
}
static void spill_batch(PanelPoint pos,float nx,float nz,int type,int n,float size,Uint32 born,unsigned seed){
    if((Sint32)(render_anim_turn-born)>300*256)return;
    for(int i=0;i<n;i++){
        unsigned h=mix_citizen(seed+29u*i);
        float shift=n>1?((int)(h%61)-30):0;
        PanelPoint p={pos.x-nz*shift,pos.y,pos.z+nx*shift};
        spill_launch(p,nx,nz,type,size*(n>1?.72f+.12f*(h>>30):1.f),born+i*84,h);
    }
}
