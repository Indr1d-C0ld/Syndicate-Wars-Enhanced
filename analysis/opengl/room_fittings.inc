// SPDX-License-Identifier: GPL-2.0-or-later
// Reserve the lower half of the indexed atlas for equipment and lamps.
enum {DESK,DISPLAY,RACK,PIPE,CHARRED,STRIP,TOP,SIDE};
static int fitting_pixel(int tile,int x,int y,unsigned noise){
    int edge=x<2 || x>29 || y<2 || y>29;
    int c=2+(noise%9==0);
    switch(tile){
    case DESK:
        c=y<6?4:y<9?1:x<14?2:3;
        if(y>11 && x<13)c=0;
        if(x>15 && x<28 && (y==14 || y==23))c=1;
        if(x>19 && x<25 && (y==11 || y==20))c=5;
        break;
    case DISPLAY:
        c=3;
        if(x>3 && x<28 && y>3 && y<26){
            c=y%3?10:2;
            if(x>6 && x<23 && (y==8 || y==12 || y==18 || y==21))c=11;
        }
        if(y==28 && x>22 && x<26)c=8;
        break;
    case RACK:
        c=(y%8<2 || x<4 || x>27)?4:1;
        if(y%8==4 && x%5==1)c=noise%3?8:11;
        if(y%8==6 && x>6 && x<21)c=3;
        break;
    case PIPE:
        c=y<6?2:y<11?5:y<19?4:y<24?3:1;
        if(x==4 || x==26)c=0;
        if(x==5 || x==27)c=5;
        break;
    case CHARRED:
        c=(noise%7==0)?2:1;
        if(abs(x-y+3)<2 || abs(17-x-y)<2)c=0;
        if(noise%47==0)c=7;
        break;
    case STRIP: c=y<7 || y>24?7:y<14?9:8;break;
    case TOP: c=noise%8?4:3;break;
    case SIDE: c=x%9?2:1;break;
    }
    return edge?0:c;
}
typedef struct {SkinPoint *v;float nx,nz,base,light;} RoomPlane;
typedef struct {PanelPoint p;float nx,nz,scale;Fault fault;unsigned seed;} RoomSource;
static RoomSource room_sources[72];
static struct {int count,broken,lit,fires,leaks,arcs,visible,particles;unsigned signature;} room_stats;
static SkinPoint room_point(RoomPlane r,float x,float y,float depth){
    SkinPoint p=skin_sample(r.v,x,1-y);
    p.x+=r.nx*depth;p.z+=r.nz*depth;
    return p;
}
static void room_quad(SkinPoint a,SkinPoint b,SkinPoint c,SkinPoint d,int tile,float light,float base){
    SkinPoint q[]={a,b,c,d};
    for(int i=0;i<4;i++){
        q[i].u=65+32*(tile%4)+29*(i&1);
        q[i].v=129+32*(tile/4)+29*(i>>1);
    }
    struct ExplodeFace f={.Flags=5};
    skin_project(q,4,-1,&f,(PanelPoint){0},0,0,0,0,0,0,0,light,base);
}
// Hinge around the foot of the cabinet. A failed support lowers one end.
static void fitting(RoomPlane r,float x,float y,float width,float height,float depth,
                    float lean,int tile,float light){
    SkinPoint q[8];
    for(int i=0;i<8;i++){
        float u=(i&1),v=!(i&2);
        q[i]=room_point(r,x+width*u+lean*v*.17f,y+height*v*(1-lean*u*.54f),
                        8+(i<4?depth:0)+lean*29*v);
    }
    room_quad(q[4],q[5],q[0],q[1],TOP,r.light+6,r.base);
    room_quad(q[4],q[0],q[6],q[2],SIDE,r.light,r.base);
    room_quad(q[1],q[5],q[3],q[7],SIDE,r.light,r.base);
    room_quad(q[0],q[1],q[2],q[3],tile,light,r.base);
}
static void room_fittings(RoomPlane r,Fault f,unsigned seed,float fall,int index){
    float bend=f.crush;
    int wreck=bend>.68f;
    float light=r.light;
    // Which bracket lets go changes the final angle of the cabinet.
    float skew=bend*(.49f+.032f*((seed>>20)&15));
    float y=.34f-.11f*skew;
    if(f.empty){y=.09f;}else if(f.kind==3){
        y=.62f;
        fitting(r,.04f,y,.45f,.085f,24,0,PIPE,light+7);
        fitting(r,.49f+.1f*bend,y-.21f*bend,.43f,.085f,24,.35f*bend,PIPE,light+7);
    }else if(f.kind==0 || f.kind==1){
        fitting(r,.08f,.02f,.76f,.26f,47,.48f*skew,wreck?CHARRED:DESK,light);
        fitting(r,.24f,.28f-.115f*skew,.42f,.26f,21,skew,wreck?CHARRED:DISPLAY,
                wreck?light:28+10*f.light);
    }else{
        y=.47f-.15f*skew;
        fitting(r,.16f,.01f,.52f,.66f,42,skew,wreck?CHARRED:RACK,light+7);
    }
    fitting(r,.23f,.84f,.55f,.043f,9,0,STRIP,4+56*f.light);
    room_stats.count++;room_stats.broken+=wreck;room_stats.lit+=f.light>.5f;
    room_stats.fires+=f.heat>0;room_stats.leaks+=f.steam>0;room_stats.arcs+=f.arc>0;
    room_stats.signature^=mix_citizen(seed+index*71u+17*wreck+13*(f.light>.5f)+
                                    5*(f.arc>0)+3*(f.steam>0)+7*(f.heat>0));
    if((!f.arc && !f.steam && !f.heat) || room_stats.visible>=72 || fall>.75f)return;
    SkinPoint p=room_point(r,.50f,y,44);
    PanelPoint c={p.x,p.y,p.z};
    struct ShEnginePoint tip=project_piece(c);
    // Keep the jets on the exposed side of the cutaway.
    if(project_piece((PanelPoint){p.x+100*r.nx,p.y,p.z+100*r.nz}).Y<=tip.Y)return;
    float scale=skin_edge(r.v[0],r.v[1])/230.f;
    room_sources[room_stats.visible++]=(RoomSource){c,r.nx,r.nz,scale,f,seed};
}
static void room_particles(void){
    int before=fx_count;
    for(int i=0;i<room_stats.visible && fx_count<850;i++){
        RoomSource a=room_sources[i];Fault f=a.fault;
        float age=f.age,s=overall_scale*.056f*a.scale;
        struct ShEnginePoint p=project_piece(a.p);
        fx_depth=SDL_clamp(128+p.Depth/48-2,2,254);
        if(f.arc){
            mote(p.X,p.Y,s,s,1,0,0,0x68ceff,.96f);
            float x=p.X,y=p.Y;
            for(int j=1;j<=5;j++){
                unsigned h=mix_citizen(a.seed+59*j+(int)age);
                float ex=p.X+s*((int)(h%31)-15)*.018f,ey=p.Y-.22f*j*s;
                mote(.5f*(x+ex),.5f*(y+ey),.5f*hypotf(ex-x,ey-y)+.5f,1.8f,
                     12,atan2f(ey-y,ex-x),0,0x6abaff,.94f);
                x=ex;y=ey;
            }
            for(int j=0;j<3;j++){
                unsigned h=mix_citizen(a.seed+j+(int)age);
                float t=h%37*.17f;
                mote(p.X+.43f*s*cosf(t),p.Y+.43f*s*sinf(t),s*.39f,1.3f,12,t,0,0xb6edff,.94f);
            }
        }
        if(f.steam){
            for(int j=0;j<8;j++){
                float u=fmodf(age*.066f+j*.125f,1.f);
                float travel=u*(161-68*u),rise=u*u*133;
                struct ShEnginePoint q=project_piece((PanelPoint){a.p.x+a.nx*travel,
                    a.p.y+rise,a.p.z+a.nz*travel});
                float r=s*(.22f+.72f*u);
                mote(q.X+u*s*.17f*sinf(j+age*.28f),q.Y,r,r*1.14f,15,.2f,j+age*.19f,
                     0xd5eafa,.65f*(1-u)*f.steam);
            }
        }
        if(f.heat){
            float heat=f.heat,phase=age*.48f+a.seed%37;
            float width=.67f+.08f*(a.seed%5);
            mote(p.X,p.Y,s*1.76f,s*1.44f,2,0,0,0xff6217,.36f*heat);
            for(int j=-1;j<=1;j++){
                float size=heat*s*width*(j?.7f:1.04f)*(1+.2f*sinf(phase+2*j));
                mote(p.X+j*s*.31f,p.Y-.55f*size,size*.6f,size,16,
                     .18f*sinf(phase+j),phase+j,0xff5d12,.98f);
            }
            for(int j=0;j<3;j++){
                float u=fmodf(age*.06f+j/3.f,1.f);
                mote(p.X+.54f*s*sinf(phase*.4f+j),p.Y-u*s*1.95f,1.2f,2.4f,3,
                     .2f*sinf(phase),0,0xffac43,heat*(1-u));
                mote(p.X+u*s*.46f*sinf(phase*.4f),p.Y-s*(1+u*1.55f),s*(.33f+.45f*u),
                     s*.68f,15,0,phase*.24f+j,0x3f3538,.57f*heat*(1-u));
            }
        }
    }
    room_stats.particles=fx_count-before;fx_depth=0;
}
