// SPDX-License-Identifier: GPL-2.0-or-later
// Four load paths. Missing bays have no column to fail, but move the
// centre of support and increase the load on their two neighbours.
static void plan_topple(Ruin *r,int hit,const unsigned char *heat){
    int lost=r->missing-1;
    int weakness[4]={0},order[4],n=0;
    for(int j=0;j<4;j++){
        if(j==lost)continue;
        int d=j^hit;
        weakness[j]=d==0?44:d==3?0:13;
        if(lost>=0 && (lost^j)!=3){
            int side=(lost^j)==1;
            weakness[j]+=18;
            for(int i=side*3;i<6*r->box.levels;i+=6)
                for(int k=i;k<i+3;k++)
                    weakness[j]+=r->fire.failed[k]?3:r->fire.stress[k]/42;
        }
        int a=n++;
        while(a && weakness[order[a-1]]<weakness[j]){
            order[a]=order[a-1];a--;
        }
        order[a]=j;
    }
    int first=order[0];
    float x=(first&1?1:-1),z=(first&2?1:-1);
    if(lost>=0){x+=lost&1?.68f:-.68f;z+=lost&2?.68f:-.68f;}
    else{x+=order[1]&1?.25f:-.25f;z+=order[1]&2?.25f:-.25f;}
    float len=hypotf(x,z);
    r->lean=(PanelPoint){x/len,0,z/len};
    r->angle=.19f+.001f*SDL_min(85,weakness[first]);
    plan_floors(r,first,heat);
    for(int a=0;a<n;a++){
        int j=order[a];
        float lag=a*(n==3?17.f:12.f)+SDL_min(4.f,.07f*(weakness[first]-weakness[j]));
        float shift=lag-r->release[0][j];
        for(int l=0;l<r->box.levels;l++)r->release[l][j]+=shift;
    }
}
// Rigid rotation toward the lost support. Positions use the base as
// origin, while slab axes are passed directly as vectors.
static PanelPoint tipped(PanelPoint v,PanelPoint dir,float angle){
    float c=cosf(angle),s=sinf(angle),u=v.x*dir.x+v.z*dir.z;
    float shift=u*(c-1)+v.y*s;
    return (PanelPoint){v.x+dir.x*shift,v.y*c-u*s,v.z+dir.z*shift};
}
static float lean_at(const Ruin *r,float age){
    return r->angle*ease_break((age-3)/68);
}
static PanelPoint throw_axis(const Ruin *r,int l,int j){
    PanelPoint d=side_vector(j);
    float k=.40f+.46f*(l+1)/r->box.levels;
    float x=d.x+k*r->lean.x,z=d.z+k*r->lean.z;
    float len=hypotf(x,z);
    return (PanelPoint){x/len,0,z/len};
}
static float throw_run(const Ruin *r,int l,int j,unsigned seed){
    PanelPoint d=side_vector(j);
    float alignment=d.x*r->lean.x+d.z*r->lean.z;
    return (245+((seed>>9)&255)+l*32)*(1+.46f*alignment);
}
