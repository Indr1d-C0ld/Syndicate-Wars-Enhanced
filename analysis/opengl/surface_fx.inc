// SPDX-License-Identifier: GPL-2.0-or-later
// Effects attached to map positions. Lifetime uses the simulation clock so
// pausing, moving the camera or changing frame rate cannot restart a fire.
typedef struct {
    PanelPoint pos;
    int owner,face,kind,stage;
    Uint32 start,seed;
} SurfaceEvent;
static SurfaceEvent impacts[48];
static unsigned impact_cursor;
static void reset_impacts(void){
    memset(impacts,0,sizeof impacts);
    impact_cursor=0;
}
static void clear_impacts(int owner){
    for(int i=0;i<48;i++)if(impacts[i].owner==owner)impacts[i].owner=0;
}
static void surface_hit(int id,int face,int kind,int stage,PanelPoint pos,Uint32 start){
    // One source per quad. A later stage moves it to the latest damage site.
    SurfaceEvent *slot=NULL;
    for(int i=0;i<48;i++){
        if(impacts[i].owner==id && impacts[i].face==face){slot=impacts+i;break;}
        if(!impacts[i].owner && !slot)slot=impacts+i;
    }
    if(!slot)slot=&impacts[impact_cursor++%48];
    *slot=(SurfaceEvent){pos,id,face,kind,stage,start,mix_citizen(31u*face+stage)};
}
static void prepare_impacts(void){
    int seen=0,burning=0,arcs=0,begin=fx_count;
    int first_lamp=surface_lamp_count;
    for(int i=0;i<48;i++){
        SurfaceEvent *e=impacts+i;
        if(!e->owner)continue;
        float age=(render_anim_turn-e->start)/256.f;
        int neon=e->kind==W_NEON,electric=e->kind==W_BOARD;
        int burns=(electric && e->stage>=2) || (neon && e->stage==3);
        float life=burns?150.f:electric||neon?30.f:24.f;
        if(age>=life || things[e->owner].Type!=TT_BUILDING ||
            (things[e->owner].Flag&TngF_Destroyed)){e->owner=0;continue;}
        PanelPoint pos=e->pos;
        if(fabsf(pos.x-engn_xc)>9500 || fabsf(pos.z-engn_zc)>9500)continue;
        struct ShEnginePoint p=project_piece(pos);
        float unit=overall_scale*.14f,x=p.X,y=p.Y;
        if(x<-unit || y<-unit || x>hi_w+unit || y>hi_h+unit)continue;
        seen|=1<<e->kind;
        fx_depth=SDL_clamp(128+p.Depth/48-2,2,255);
        float fade=SDL_min(1.f,(life-age)/16.f);
        if(e->kind==W_GLASS){
            fx_at(GLASS_FX,x,y,unit,age/life,e->seed);
            continue;
        }
        if(e->kind==W_STONE){
            fx_at(RUBBLE_FX,x,y,unit*.68f,age/life,e->seed);
            continue;
        }
        int color=neon?0xff56d2:electric?0x78cdff:0xffae52;
        float period=electric?8.f:neon?11.f:24.f;
        unsigned wave=(unsigned)(age/period);
        float t=age/period-wave;
        float flash=(1-t)*(1-t)*fade;
        if(!wave || ((neon || electric) && age<30.f)){
            if(electric || neon)arcs++;
            for(int j=0;j<16;j++){
                unsigned k=mix_citizen(e->seed+j+wave*37);
                float a=(k&255)*.02454f,v=unit*(.24f+.85f*((k>>8)&255)/255.f);
                float vx=v*cosf(a),vy=v*(sinf(a)-.6f);
                mote(x+t*vx,y+t*vy+unit*t*t,unit*.072f*(1-t),1.3f,2,
                    atan2f(vy+2*t*unit,vx),0,color,(1-t)*fade);
            }
            if(electric || neon){
                float xx=x,yy=y;
                for(int j=1;j<=6;j++){
                    unsigned k=mix_citizen(e->seed+17*j+(unsigned)(age*2));
                    float tx=x+unit*(.055f*j),ty=y+unit*((k&255)/1300.f-.1f);
                    mote((xx+tx)*.5f,(yy+ty)*.5f,hypotf(tx-xx,ty-yy)*.72f,1.9f,2,
                        atan2f(ty-yy,tx-xx),0,color,flash);
                    xx=tx;yy=ty;
                }
            }
            mote(x,y,unit*.48f,unit*.32f,1,0,0,color,flash);
            if(surface_lamp_count<8 && flash>.025f)
                surface_lamps[surface_lamp_count++]=(SurfaceLamp){pos.x,pos.y,pos.z,flash*134,neon?-2:electric?-3:-1};
        }
        if(!burns)continue;
        burning++;
        radiant(x,y,unit*1.24f,fx_depth,0xff6420,fade,e->seed%113,1);
        leave_mark(pos.x,pos.y,pos.z,FIRE_FX);
        float pulse=.84f+.12f*sinf(age*2.7f)+.04f*cosf(age*6.8f);
        if(surface_lamp_count<8)
            surface_lamps[surface_lamp_count++]=(SurfaceLamp){pos.x,pos.y,pos.z,152*pulse*fade,-1};
        for(int j=0;j<10;j++){
            float u=fmodf(age*.037f+.1f*j,1.f);
            mote(x+unit*(.13f*u*u+.058f*sinf(9*u+j)),y-unit*(.2f+.83f*u),
                unit*(.13f+.21f*u),unit*(.19f+.27f*u),0,u,j*13+u,0x353039,.55f*(1-u)*fade);
        }
        for(int j=0;j<9;j++){
            float u=fmodf(age*.115f+j/9.f,1.f);
            float xx=x+unit*(.077f*sinf(4*j+u)+.05f*u);
            float yy=y-unit*u*.39f*pulse;
            mote(xx,yy,unit*(.12f-.07f*u),unit*(.23f-.09f*u),0,.22f*sinf(age+j),
                j*7+u,u<.37f?0xffcf56:0xff5311,(1-u)*fade);
        }
        mote(x,y,unit*.61f,unit*.46f,1,0,0,0xff7822,pulse*fade);
    }
    impact_stats=(ImpactStats){seen,fx_count-begin,burning,arcs,surface_lamp_count-first_lamp};
}
