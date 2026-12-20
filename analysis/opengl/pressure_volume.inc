// SPDX-License-Identifier: GPL-2.0-or-later
// Sample a half sphere in world space. Each condensation patch is clipped
// independently by the three neighbouring collision rays and scene depth.
static struct {int vapor,low,high,embers,glass;} plume_stats;
static Front ground_fronts[32];
static void trace_front(Front *f,int owner){
    for(int k=0;k<FRONT_RAYS;k++){
        float a=k*6.2831853f/FRONT_RAYS;
        f->reach[k]=f->radius*sweep_piece(f->site,f->radius*cosf(a),f->radius*sinf(a),0,0,owner);
    }
}
static void pressure_volume(const Front *f,float age,int tint,int ground){
    if(age<=0 || age>39 || fabsf(f->site.x-engn_xc)>9500 || fabsf(f->site.z-engn_zc)>9500)return;
    float distance=age*f->speed,fade=1-distance/f->radius;
    for(int k=0;k<FRONT_RAYS && fx_count<690;k+=2){
        float a=k*6.2831853f/FRONT_RAYS,x=cosf(a),z=sinf(a);
        float limit=SDL_min(f->reach[k],SDL_min(f->reach[(k+FRONT_RAYS-1)%FRONT_RAYS],f->reach[(k+1)%FRONT_RAYS]));
        unsigned hash=mix_citizen(f->seed+k*31);
        for(int layer=0;layer<3 && fade>0 && plume_stats.vapor<96;layer++){
            float y=.11f+layer*.37f;
            float ray=distance*sqrtf(1-y*y);
            if(ray<42 || ray>=limit)continue;
            PanelPoint p={f->site.x+x*ray,f->site.y+distance*y,f->site.z+z*ray};
            struct ShEnginePoint q=project_piece(p);
            fx_depth=SDL_clamp(128+q.Depth/48-1,2,254);
            float r=overall_scale*(.026f+ray*.00029f);
            int before=fx_count;
            mote(q.X,q.Y,r,r*(.64f+.12f*layer),41,0,(hash%71)*.4f+age*.16f,
                 tint,(ground?.67f:.48f)*fade*(1-.18f*layer));
            plume_stats.vapor+=fx_count>before;
        }
        if(!ground || limit<85)continue;
        float reach=SDL_min(limit,f->radius*(.54f+.03f*(hash>>29)));
        float lag=age-reach/f->speed;
        float t=lag/23.f;
        if(t>0 && lag<29){
            float d=reach*(.69f+.31f*SDL_min(1.f,t));
            float px=f->site.x+x*d,pz=f->site.z+z*d;
            float floor=ground_height(px,pz);
            for(int h=0;h<2;h++){
                float u=h?(lag-3)/26.f:t;
                if(u<=0 || u>=1)continue;
                PanelPoint p={px,floor+18+(h?325:54)*sqrtf(u),pz};
                struct ShEnginePoint q=project_piece(p);
                fx_depth=SDL_clamp(128+q.Depth/48-1,2,254);
                float r=overall_scale*(.061f+.16f*u);
                int before=fx_count;
                mote(q.X,q.Y,r,r*(h?1.32f:.43f),25,.18f*x,hash%97+u*2.7f,
                     h?0xc6b49e:0x856958,(1-u)*SDL_min(1.f,u*8)*(h?.49f:.82f));
                if(h)plume_stats.high+=fx_count>before;
                else plume_stats.low+=fx_count>before;
            }
        }
        // Hot splinters cool from white to orange before the first bounce.
        float u=age/(14+(hash%10));
        if(u>=1 || (hash&3)==0)continue;
        float px=f->site.x+x*reach*u,pz=f->site.z+z*reach*u;
        float lift=u<.72f?u*(.72f-u)*8:(u-.72f)*(1-u)*7;
        PanelPoint p={px,ground_height(px,pz)+5+lift*(150+hash%285),pz};
        struct ShEnginePoint q=project_piece(p);
        fx_depth=SDL_clamp(128+q.Depth/48-1,2,254);
        float size=overall_scale*(.004f+.0015f*(hash>>30));
        int before=fx_count;
        mote(q.X,q.Y,size*6,size*6,1,0,0,0xff721d,.96f*(1-u));
        mote(q.X,q.Y,size*1.6f,size,14,u*13,1-u,u<.31f?0xffefbf:0xff5715,1-u*u);
        plume_stats.embers+=fx_count>before;
    }
    fx_depth=0;
}
static void impact_volumes(void){
    for(int i=0;i<32;i++){
        Front *f=ground_fronts+i;
        if(!f->radius || !heaps[i].life)continue;
        float age=(Sint32)(render_anim_turn-f->birth)/256.f;
        if(age>39)f->radius=0;
        else pressure_volume(f,age,0xebd8c0,1);
    }
}
