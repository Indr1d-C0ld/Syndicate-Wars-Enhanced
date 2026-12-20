// SPDX-License-Identifier: GPL-2.0-or-later
typedef struct {PanelPoint p;int kind,foot;unsigned seed;Uint32 stamp;} GapCloud;
static GapCloud clouds[48];
static unsigned cloud_next;
static void gap_dust(PanelPoint p,int kind,unsigned seed,int foot){
    if(fx_active)clouds[cloud_next++%48]=(GapCloud){p,kind,foot,seed,render_anim_turn};
}
static void draw_cloud(GapCloud e,float t){
    int glass=e.kind==W_GLASS || e.kind==W_NEON,metal=e.kind==W_METAL;
    float scale=overall_scale/256.f*(e.foot?.23f:.44f);
    for(int j=0;j<(e.foot?6:34) && fx_count<805;j++){
        unsigned h=mix_citizen(e.seed+99u*j);
        float u=t-.012f*(h&15);
        if(u<=0 || u>=1)continue;
        float a=(h>>16)*.000095874f;
        float reach=(e.foot?42:145)*(.52f+.48f*((h>>8)&255)/255.f);
        float f=1-(1-u)*(1-u),d=reach*f;
        PanelPoint p=e.p;
        p.x+=d*cosf(a);p.z+=d*sinf(a);
        float h0=(e.foot?6:42)*(1+(h&3));
        float flight=u<.62f?u/.62f:(u-.62f)/.38f;
        float bounce=u<.62f?1:.19f;
        int dust=j%4==0;
        p.y+=dust?(e.foot?26:115)*f:h0*bounce*4*flight*(1-flight);
        struct ShEnginePoint pt=project_piece(p);
        fx_depth=SDL_clamp(125+pt.Depth/48,2,254);
        float r=SDL_max(1.f,scale*(1.4f+((h>>5)&3)*.65f));
        if(dust){
            float w=scale*(e.foot?23:42)*(.4f+u);
            mote(pt.X,pt.Y,w,w*.69f,15,a,j+u,glass?0x9ec8d4:0xad9585,.55f*(1-u));
        }else{
            int shine=glass && sinf(26*u+a)>.67f;
            int rgb=shine?0xf9ffff:glass?0x73c2d7:metal?(u<.25f?0xffba57:0x758594):j%2?0xa38e79:0x5c514b;
            mote(pt.X,pt.Y,r*(glass?2.4f:1.55f),r,glass?24:3,a+14*f,h%13,rgb,1-u*u);
            if(shine)mote(pt.X,pt.Y,3*r,r,1,a,0,0xe2ffff,.72f*(1-u));
        }
    }
}
// Film the same footwork on two available London character rigs. Only the
// hidden animation regression may choreograph the player's actors.
static void stage_retreat(void){
    static Retreat demo[2];
    static int ox[2],oz[2];
    if(frames<96 || frames>166 || (frames&1))return;
    for(int k=0;k<2;k++){
        int id=k?47:14;
        struct Thing *t=things+id;
        if(t->Type!=TT_PERSON || !(t->Flag&TngF_PlayerAgent))continue;
        Retreat *r=demo+k;
        if(frames==96){
            ox[k]=t->X>>8;oz[k]=t->Z>>8;
            float dx=ox[k]-(things[k?14:47].X>>8),dz=oz[k]-(things[k?14:47].Z>>8);
            float d=SDL_max(1.f,hypotf(dx,dz));
            dx/=d;dz/=d;
            *r=(Retreat){.go=1,.x=ox[k]+dx*305,.z=oz[k]+dz*305,.back_x=dx,.back_z=dz};
            gap_dust((PanelPoint){ox[k]-dx*64,(t->Y>>5)+6,oz[k]-dz*64},k?W_GLASS:W_STONE,47+k,0);
        }
        if(frames>=108 && frames<160){
            int dx=0,dz=0;
            retreat_motion(t,r,(frames-108)/2,&dx,&dz);
            if(dx || dz)tactical_displace(t,dx,dz);
        }
        if(frames==166)fprintf(stderr,"GL tactical id=%d travel=%d clouds=%u\n",
            id,(int)hypotf((t->X>>8)-ox[k],(t->Z>>8)-oz[k]),cloud_next);
    }
}
static void draw_tactical(void){
    for(int i=0;i<48;i++){
        GapCloud *e=clouds+i;
        if(!e->stamp)continue;
        float t=(render_anim_turn-e->stamp)/(256.f*(e->foot?7:22));
        if(t>=1.18f){e->stamp=0;continue;}
        if(fabsf(e->p.x-engn_xc)<8500 && fabsf(e->p.z-engn_zc)<8500)draw_cloud(*e,t);
    }
    fx_depth=0;
}
static void gap_mark(const Scar *m,float *pos,float *info){
    if(m->hits<4)return;
    for(unsigned i=0;i<gap_count;i++){
        Gap *g=gaps+i;
        if(m->owner!=g->owner || fabsf(m->p.y-g->p.y)>180 ||
           fabsf(gap_side(g,m->p.x,m->p.z))>36 || fabsf(gap_axis(g,m->p.x,m->p.z))>g->half || !gap_live(g))continue;
        pos[0]=g->p.x;pos[1]=g->p.y;pos[2]=g->p.z;pos[3]=-g->half;
        info[0]=(render_anim_turn-g->stamp)/256.f;info[1]=g->vector%97;
        return;
    }
}
static void reset_clouds(void){memset(clouds,0,sizeof clouds);cloud_next=0;}
