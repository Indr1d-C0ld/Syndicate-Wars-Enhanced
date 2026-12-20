// SPDX-License-Identifier: GPL-2.0-or-later
// A failed facade sheds its header, not the native building. Three spans
// share the same thermal history. Sample absolute time even after culling.
typedef struct {
    PanelPoint p;
    float ux,uz,nx,nz,half,depth,thick,run;
    Uint32 start,seed;
    int side,kind,fuel;
} Lintel;
static Lintel headers[36];
static int header_count;
static struct {int bend,fall,hit,rest,flakes,coal,fires; Uint32 anchor;} lintel_stats;

typedef struct {float angle,drop,reach,impact,heat;} BreakPose;
static BreakPose header_pose(float age,float height,int side,int steel){
    float duration=sqrtf(SDL_max(1.f,height)*.36f)+3;
    float t=SDL_clamp(age/duration,0.f,1.f);
    float strain=ease_break((age+11)/11);
    float elapsed=age-duration;
    float rebound=SDL_clamp(elapsed/5,0.f,1.f);
    float swing=side?side:-.48f;
    float tilt=swing*((steel?.28f:.19f)*strain+1.16f*t)*sinf((1-t)*1.57079633f);
    tilt-=swing*.14f*sinf(rebound*3.14159265f);
    float sag=height*.032f*strain;
    float drop=sag+(height-sag)*t*t-42*rebound*(1-rebound);
    float reach=.06f*strain+.85f*t+.09f*ease_break(elapsed/7);
    return (BreakPose){tilt,drop,reach,elapsed,1-ease_break((age+2)/48)};
}
static void shatter_lip(Lintel q,PanelPoint p,float age,float heat){
    if(age<0 || age>=35)return;
    concrete_cloud(p,age/35,q.seed,q.kind,heat);
    if(age<2)lintel_stats.hit++;
    for(int j=0;j<16 && fx_count<802;j++){
        unsigned h=mix_citizen(q.seed+61*j);
        int spark=q.kind==W_METAL?j%3!=0:j%5==0;
        float t=age/(8+(h&15));
        if(t>=1)continue;
        float across=q.half*((int)(h>>24)-128)/96.f;
        float out=(.15f+.85f*t)*(45+((h>>8)&127));
        PanelPoint a={p.x+q.ux*across+q.nx*out,0,p.z+q.uz*across+q.nz*out};
        a.y=ground_height(a.x,a.z)+4+t*(1-t)*(95+((h>>16)&255));
        struct ShEnginePoint b=project_piece(a);
        fx_depth=SDL_clamp(128+b.Depth/48-2,2,254);
        float r=SDL_max(1.2f,overall_scale*(.002f+.001f*(h%4)));
        if(spark)mote(b.X,b.Y,r*2.7f,r*2.2f,1,0,0,0xff8420,heat*(1-t));
        mote(b.X,b.Y,r,spark?1:r*.68f,spark?2:3,h%27+t*11,0,
             spark?0xffbe53:q.kind==W_METAL?0x8795a7:0xaf9982,1-t*t);
        lintel_stats.flakes++;
    }
    fx_depth=0;
}
static void draw_headers(int *count){
    memset(&lintel_stats,0,sizeof lintel_stats);
    for(int i=0;i<header_count && *count<192;i++){
        Lintel q=headers[i];
        float age=(Sint32)(render_anim_turn-q.start)/256.f;
        float tx=q.p.x+q.nx*q.run,tz=q.p.z+q.nz*q.run;
        float floor=ground_height(tx,tz);
        for(int s=-1;s<=1;s+=2)
            floor=SDL_max(floor,ground_height(tx+s*q.ux*q.half,tz+s*q.uz*q.half));
        float height=SDL_max(0.f,q.p.y-floor-q.thick);
        BreakPose k=header_pose(age,height,q.side,q.kind==W_METAL);
        float c=cosf(k.angle),s=sinf(k.angle);
        PanelPoint p={q.p.x+q.nx*q.run*k.reach,q.p.y-k.drop,q.p.z+q.nz*q.run*k.reach};
        p.y=SDL_max(p.y,floor+q.thick*fabsf(c)+q.half*fabsf(s));
        PanelPoint axes[]={{q.ux*q.half*c,q.half*s,q.uz*q.half*c},
            {q.nx*q.depth,0,q.nz*q.depth},{-q.ux*q.thick*s,q.thick*c,-q.uz*q.thick*s}};
        float hot=.22f*k.heat+cast_flash_shadow(p,q.half,q.thick);
        // A handful of chips precedes the loss of each anchorage.
        if(age>-6 && age<12){
            for(int j=0;j<7 && fx_count<805;j++){
                unsigned h=mix_citizen(q.seed+37*j);
                float t=(age+6-j*.81f)/12.f;
                if(t<0 || t>=1)continue;
                float dx=(j&1?1:-1)*q.half*(.78f+(h&31)*.009f);
                float out=q.depth+65*t;
                PanelPoint chip={q.p.x+dx*q.ux+out*q.nx,q.p.y-height*t*t,
                                 q.p.z+dx*q.uz+out*q.nz};
                struct ShEnginePoint b=project_piece(chip);
                fx_depth=SDL_clamp(128+b.Depth/48-1,2,254);
                float r=overall_scale*(.0025f+.001f*(h>>30));
                mote(b.X,b.Y,r,r*.61f,3,t*9+h%17,0,j==1?0xffae42:0x9d8e82,1-t*t);
            }
            fx_depth=0;
        }
        slab_mesh(solids+(*count)++,p,axes,hot,q.seed,q.kind);
        if(age<0)lintel_stats.bend++;
        else if(k.impact<7)lintel_stats.fall++;
        else{
            lintel_stats.rest++;
            lintel_stats.anchor^=mix_citizen(q.seed+37u*lrintf(p.x)+13u*lrintf(p.z)+lrintf(p.y));
        }
        floor_patch(CONTACT,p.x,p.z,q.ux*q.half,q.uz*q.half,q.nx*q.depth,q.nz*q.depth,
                    .72f/(1+(p.y-floor)*.019f));
        shatter_lip(q,(PanelPoint){tx,floor,tz},k.impact,k.heat);
        // Only expelled fuel ignites the contents under the fallen span.
        float burn=k.impact-4;
        float life=wet_street()?14.f:34.f;
        if(q.fuel && burn>0 && burn<life && floor_fire_count<12){
            float heat=ease_break(burn/5)*ease_break((life-burn)/14);
            floor_fires[floor_fire_count++]=(FloorFire){{tx,floor+31,tz},burn,heat*.78f,q.seed};
            lintel_stats.fires++;
        }
        // Embers on the exposed steel cool after ground contact.
        if(k.impact>=0 && k.impact<22 && fx_count<790){
            float f=1-k.impact/22;
            struct ShEnginePoint v=project_piece(p);
            fx_depth=SDL_clamp(128+v.Depth/48-2,2,254);
            float r=overall_scale*.034f;
            mote(v.X,v.Y,r,r*.44f,1,0,0,0xff5414,f*.73f);
            lintel_stats.coal++;
            fx_depth=0;
        }
    }
    if(pressure_test)fprintf(stderr,
        "GL lintel frame=%d bend=%d fall=%d hit=%d rest=%d chips=%d glow=%d anchor=%08x dust=%d fires=%d\n",
        frames,lintel_stats.bend,lintel_stats.fall,lintel_stats.hit,lintel_stats.rest,
        lintel_stats.flakes,lintel_stats.coal,lintel_stats.anchor,pressure_stats.dust,lintel_stats.fires);
}
