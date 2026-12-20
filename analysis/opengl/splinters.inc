// SPDX-License-Identifier: GPL-2.0-or-later
// Fast secondary spray follows the reflected ray. The slower primary
// fragments retain their separate gravity and bounce path.
static void secondary_spray(int mat,float x,float y,float s,float t,float fade,unsigned seed,float angle){
    if(t>=.83f || fx_count>=816)return;
    int stone=mat==W_STONE,metal=mat==W_METAL,glass=mat==W_GLASS;
    float u=t/.83f,f=fade*(1-u),reach=s*(metal?1.36f:stone?.44f:.82f);
    int rgb=metal?0xffab43:glass?0x9deaff:stone?0xb7a994:mat==W_NEON?0xff55bd:0x74ffce;
    for(int i=0;i<(metal?9:6);i++){
        unsigned h=mix_citizen(seed+103u*i);
        float a=angle+((h&255)-127.f)*(metal?.0028f:.0065f);
        float v=reach*(.45f+.55f*(h>>24)/255.f),d=v*u;
        float px=x+d*cosf(a),py=y+d*sinf(a)+s*.27f*u*u;
        float heading=atan2f(v*sinf(a)+s*.54f*u,v*cosf(a));
        if(stone){
            float r=s*(.035f+.15f*u);
            mote(px+wind_x*u*s*.11f,py-s*.16f*u,r,r*.79f,15,a,h%47+u,rgb,.54f*f);
        }else if(glass){
            float r=s*(.026f+.009f*(h>>30));
            mote(px,py,r,r*(.22f+.4f*fabsf(cosf(16*u+i))),24,a+8*u,h%13,rgb,f);
            if(sinf(18*u+i)>.88f)mote(px,py,r*1.6f,1.3f,2,a+8*u,0,0xf4ffff,f);
        }else{
            float l=SDL_min(v*u*.46f,s*(metal?.16f:.082f)*(1-u));
            if(l>1)mote(px-l*cosf(heading),py-l*sinf(heading),l,1.65f,metal?2:12,heading,0,rgb,f);
            mote(px,py,2.2f,2.2f,1,heading,0,metal?0xffedbb:rgb,f);
        }
    }
}
