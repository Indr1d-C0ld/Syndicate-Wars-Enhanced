// SPDX-License-Identifier: GPL-2.0-or-later
// Only the brief discharge tracks the visible joint. Debris leaves it once.
static void draw_impact(const ImpactPoint *h){
    int x=h->pixel%hi_w,y=h->pixel/hi_w;
    float t=h->age/12.f,f=1-t,r=hi_h*.045f;
    release_scraps(h);
    int hot=h->type==DMG_LASER || h->type==DMG_BEAM;
    int arc=h->type==DMG_ELLASER || h->type==DMG_ELSTRAND;
    int rgb=arc?(h->type==DMG_ELSTRAND?0xaf8aff:0x62dcff):
            hot?(h->type==DMG_BEAM?0x58faff:0xff4924):0xffb358;
    float heading=atan2f(h->dy,h->dx);
    if(h->type==DMG_RAP)
        mote(x,y,r*(.28f+t),r*(.2f+t),0,t,h->seed%71,0x948579,.52f*f);
    if(h->metal || hot || arc){
        radiant(x,y,r,0,rgb,.82f*f*f,h->seed%71,0);
        mote(x,y,r*.2f,r*.2f,27,0,1,0xeaffff,f);
    }
    if(hot) mote(x+r*t*h->dx*.32f,y-r*t,r*(.18f+.36f*t),r*.48f,0,t,h->seed%71,0x645558,.58f*f);
    if(arc && h->metal){
        for(int i=0;i<3;i++){
            float a=heading+(i-1)*1.95f,px=x,py=y;
            for(int j=1;j<=4;j++){
                float d=r*(.16f+.15f*t)*j;
                float z=((int)(mix_citizen(h->seed+i*7+j+h->age/2)&255)-128)*r*.0011f;
                float xx=x+d*cosf(a)-z*sinf(a),yy=y+d*sinf(a)+z*cosf(a);
                mote((px+xx)*.5f,(py+yy)*.5f,hypotf(xx-px,yy-py)*.73f,1.8f,2,
                     atan2f(yy-py,xx-px),0,rgb,f);
                px=xx;py=yy;
            }
        }
    }
}
