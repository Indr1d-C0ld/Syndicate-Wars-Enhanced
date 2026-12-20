// SPDX-License-Identifier: GPL-2.0-or-later
// Sample a top hinge from absolute animation time. At release the falling
// piece inherits both the centre and the orientation of the last sample.
static PanelPiece hanging[48];
static int hanging_count;
static float hinge_angle(float progress,int kind,int trailing){
    float p=SDL_clamp(progress,0.f,1.f);
    float bend=p*p*(3-2*p);
    float swing=sinf(p*10.4f+trailing*.75f)*sinf(p*3.14159265f);
    float flex=kind==W_METAL?.91f:kind==W_STONE?.48f:.72f;
    return flex*(bend*(trailing?.76f:1.f)+.31f*swing);
}
static PanelPoint hinge_centre(PanelPoint pos,float nx,float nz,float h,float angle){
    float out=h*sinf(angle);
    return (PanelPoint){pos.x+nx*out,pos.y+h*(1-cosf(angle)),pos.z+nz*out};
}
static float hinge_lag(int kind){
    return kind==W_METAL?4.2f:kind==W_STONE?3.f:2.1f;
}
