// SPDX-License-Identifier: GPL-2.0-or-later
static void draw_struts(void){
    for(int k=0;k<strut_count && fx_count<774;k++){
        Strut q=struts[k];
        float age=q.burn-14.f;
        float heat=ease_break(q.burn/12)*(1-ease_break((q.burn-22)/18));
        fracture_stats.exposed++;
        fracture_stats.torn+=age>=9;
        for(int side=-1;side<=1;side+=2){
            PanelPoint a=strut_pin(q,side),b=strut_end(q,side);
            // The weaker wall anchor pulls free after the centre joint.
            // Sample the rigid half from absolute time, including on re-entry.
            float wait=25.f+((q.seed>>4)&3);
            int weak=(q.seed&1)?1:-1;
            if(side==weak && q.burn>wait){
                Strut frozen=q;
                frozen.age-=q.burn-wait;
                frozen.burn=wait;
                PanelPoint end=strut_end(frozen,side);
                float dx=end.x-a.x,dz=end.z-a.z,dy=end.y-a.y;
                float length=hypotf(hypotf(dx,dz),dy);
                float duration=5+sqrtf(.27f*SDL_max(0.f,a.y-ground_height(a.x,a.z)));
                float t=SDL_min(1.f,(q.burn-wait)/duration);
                float angle=atan2f(-dy,hypotf(dx,dz))*(1-t)+t*3.14159265f;
                float yaw=atan2f(dz,dx)+side*t*(.65f+.07f*(q.seed%11));
                float rx=length*cosf(angle)*cosf(yaw),rz=length*cosf(angle)*sinf(yaw);
                float ry=-length*sinf(angle);
                float reach=48+(q.seed%71);
                float x=a.x+q.nx*reach*t,z=a.z+q.nz*reach*t;
                float floor=SDL_max(ground_height(x,z),ground_height(x+rx,z+rz))+4;
                float after=q.burn-wait-duration;
                float rebound=SDL_clamp(after*.25f,0.f,1.f);
                float y=SDL_max(a.y+(floor-a.y)*t*t,floor-ry)+42*rebound*(1-rebound);
                a=(PanelPoint){x,y,z};b=(PanelPoint){x+rx,y+ry,z+rz};
                if(after>=0){
                    fracture_stats.dropped++;
                    if(after<28)concrete_cloud(b,after/28,q.seed,W_METAL,heat);
                }
            }
            girder_line(a,b,heat);
            struct ShEnginePoint tip=project_piece(b);
            fx_depth=SDL_clamp(128+tip.Depth/48-2,2,254);
            float radius=SDL_max(1.3f,overall_scale*.0033f);
            mote(tip.X,tip.Y,radius*1.25f,radius,3,side*.4f,0,heat>.4f?0xffab49:0x9ca5ac,1);
        }
        // Oxide flakes leave the connection at the instant of separation.
        if(age<0 || age>15)continue;
        for(int i=0;i<11;i++){
            unsigned h=mix_citizen(q.seed+73*i);
            float t=(age-(h&7)*.4f)/12.f;
            if(t<0 || t>=1)continue;
            float drift=((int)((h>>8)&255)-128)*t,travel=(45+(h>>24)*.56f)*t;
            PanelPoint p={q.centre.x+q.ux*drift+q.nx*travel,
                q.centre.y-.13f*q.height+65*t-350*t*t,
                q.centre.z+q.uz*drift+q.nz*travel};
            if(p.y<ground_height(p.x,p.z))continue;
            struct ShEnginePoint v=project_piece(p);
            fx_depth=SDL_clamp(128+v.Depth/48-2,2,254);
            float r=overall_scale*(.0017f+.00055f*(h>>30));
            int before=fx_count;
            mote(v.X,v.Y,r,r*.49f,3,h%57+t*12,0,t<.32f?0xffc366:0x9b6244,1-t*t);
            fracture_stats.flakes+=fx_count>before;
        }
    }
    fx_depth=0;
}
