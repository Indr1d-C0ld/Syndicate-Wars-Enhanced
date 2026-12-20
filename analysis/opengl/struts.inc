// SPDX-License-Identifier: GPL-2.0-or-later
// Two steel braces remain attached to the jambs. Once heated through,
// the centre joint tears and each half swings about its own outer pin.
typedef struct {
    PanelPoint centre;
    float ux,uz,nx,nz,width,height,age,burn;
    unsigned seed;
} Strut;
static Strut struts[32];
static int strut_count;
static struct {int exposed,torn,flakes,haze,dropped;} fracture_stats;
static float strut_release(float burn){
    return SDL_clamp((burn-14.f)/9.f,0.f,1.f);
}
static PanelPoint strut_pin(Strut q,int side){
    return (PanelPoint){q.centre.x+side*q.width*q.ux,q.centre.y+.31f*q.height,
                        q.centre.z+side*q.width*q.uz};
}
static PanelPoint strut_end(Strut q,int side){
    float t=strut_release(q.burn);
    float swing=SDL_max(0.f,q.burn-23.f);
    float ring=.17f*sinf(1.15f*swing)*expf(-.28f*swing);
    float bow=.06f*sinf(q.age*1.1f)*expf(-.21f*q.age);
    float start=atan2f(.44f*q.height,q.width);
    float stop=1.09f+.58f*((q.seed>>(side>0?8:16))&255)/255.f;
    float angle=start+(stop-start)*t*t+ring+bow;
    float len=hypotf(q.width,.44f*q.height);
    float reach=len*cosf(angle),out=t*.45f*side;
    PanelPoint p=strut_pin(q,side);
    p.x+=reach*(-side*q.ux*cosf(out)+q.nx*fabsf(sinf(out)));
    p.z+=reach*(-side*q.uz*cosf(out)+q.nz*fabsf(sinf(out)));
    p.y-=len*sinf(angle);
    return p;
}
