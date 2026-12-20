// SPDX-License-Identifier: GPL-2.0-or-later
// Project an observed endpoint onto a collected world-space triangle.
// Material lookup has no effect on the game's collision or damage logic.
static float contact_distance(PanelPoint p,const SampleVertex *v,PanelPoint *point){
    float aa=0,ab=0,bb=0,ap=0,bp=0;
    float a[3],b[3],d[]={p.x,p.y,p.z};
    for(int k=0;k<3;k++){
        a[k]=v[1].world[k]-v->world[k];b[k]=v[2].world[k]-v->world[k];
        d[k]-=v->world[k];
        aa+=a[k]*a[k];ab+=a[k]*b[k];bb+=b[k]*b[k];
        ap+=a[k]*d[k];bp+=b[k]*d[k];
    }
    float det=aa*bb-ab*ab;
    if(det<1)return INFINITY;
    float u=(ap*bb-bp*ab)/det,w=(bp*aa-ap*ab)/det;
    if(u<-.002f || w<-.002f || u+w>1.002f)return INFINITY;
    float dist=0;
    for(int k=0;k<3;k++){
        float r=d[k]-a[k]*u-b[k]*w;
        dist+=r*r;
    }
    if(point)*point=(PanelPoint){v->world[0]+u*a[0]+w*b[0],v->world[1]+u*a[1]+w*b[1],v->world[2]+u*a[2]+w*b[2]};
    return dist;
}
static const SampleVertex *contact_face(PanelPoint p,PanelPoint *point){
    const SampleVertex *kind=NULL;
    float best=48*48;
    if(!ssaa || !hi_vertices)return kind;
    for(int i=0;i<triangles;i++){
        const SampleVertex *v=hi_vertices+3*i;
        if(!v->world[3] || v->kind<W_GLASS || v->kind>W_BOARD)continue;
        PanelPoint projected;float d=contact_distance(p,v,&projected);
        if(d<best){best=d;kind=v;if(point)*point=projected;}
    }
    return kind;
}
static int shot_material(PanelPoint p){
    const SampleVertex *v=contact_face(p,NULL);
    return v?(int)v->kind:W_AUTO;
}
// Reflect the direction of the visual trace about the contacted triangle.
// The length is only a projection baseline. No second projectile is spawned.
static PanelPoint reflected_tip(PanelPoint from,PanelPoint hit,const SampleVertex *v){
    float a[3],b[3],n[3],d[]={hit.x-from.x,hit.y-from.y,hit.z-from.z};
    for(int k=0;k<3;k++){
        a[k]=v[1].world[k]-v->world[k];
        b[k]=v[2].world[k]-v->world[k];
    }
    float nn=0,dn=0,dd=0;
    for(int k=0;k<3;k++){
        int i=(k+1)%3,j=(k+2)%3;
        n[k]=a[i]*b[j]-a[j]*b[i];
        nn+=n[k]*n[k];dn+=d[k]*n[k];dd+=d[k]*d[k];
    }
    if(nn<1 || dd<1)return hit;
    for(int k=0;k<3;k++)d[k]=(d[k]-2*dn/nn*n[k])*128/sqrtf(dd);
    return (PanelPoint){hit.x+d[0],hit.y+d[1],hit.z+d[2]};
}
static int shot_surface(PanelPoint from,PanelPoint to,float *angle){
    PanelPoint site;
    const SampleVertex *v=contact_face(to,&site);
    if(!v)return W_AUTO;
    struct ShEnginePoint p=project_piece(site),q=project_piece(reflected_tip(from,site,v));
    if(p.X!=q.X || p.Y!=q.Y)*angle=atan2f(q.Y-p.Y,q.X-p.X);
    return (int)v->kind;
}
