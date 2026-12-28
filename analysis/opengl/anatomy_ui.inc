// SPDX-License-Identifier: GPL-2.0-or-later
// Cylindrical sections with indexed highlights. Coordinates are local to the scanner.
static void fibre(int x,int y,int u,int v,int r,int color){
    int len=SDL_max(abs(u-x),abs(v-y));
    if(!len)len=1;
    for(int k=0;k<=len;k++){
        int px=22+x+(u-x)*k/len,py=68+y+(v-y)*k/len;
        for(int j=-r;j<=r;j++){
            int w=(int)sqrtf(r*r-j*j);
            ink(px-w,py+j,2*w+1,1,color+(j<0?2:0));
        }
    }
}
static void bearing(int x,int y,int r,int c){
    fibre(x,y,x,y,r,17);fibre(x,y,x,y,r-2,c+3);
    fibre(x,y,x,y,r-4,c+8);ink(x+20,y+67,5,2,c+13);
}
static void anatomy_model(int a,int tick){
    int side=clinic_view==2,back=clinic_view==1,lift=tick<20 || tick>=60;
    int skeleton=clinic_layer==1,muscle=clinic_layer==2,wires=clinic_layer==3;
    int base=skeleton?40:muscle?197:wires?34:38;
    ink(22,68,192,240,17);
    for(int y=0;y<240;y+=8)ink(22,68+y,192,1,18);
    for(int x=0;x<192;x+=8)ink(22+x,68,1,240,18);
    for(int y=0;y<240;y+=6)ink(24,68+y,y%30?3:7,1,38);
    // Pelvis, spine, articulated cervical column and rib cage.
    int spine=side?85:96;
    fibre(96,128,spine,48,5,35);
    for(int j=0;j<17;j++){
        int x=spine+(side?j/2:0),y=48+5*j;
        ink(22+x-5,68+y,11,4,base);ink(22+x-4,68+y,9,1,46);
        if(back || wires)ink(22+x-1,68+y,3,2,(tick/2+j)%8?139:15);
    }
    for(int s=-1;s<=1;s+=2){
        if(side && s<0)continue;
        int shoulder=side?94:96+s*39,elbow=side?87:96+s*48,wrist=side?105:96+s*55;
        int hip=side?95:96+s*14,knee=side?101:96+s*17,ankle=side?91:96+s*21;
        int zone[]={1,1,0,0},xs[]={shoulder,elbow,hip,knee},xe[]={elbow,wrist,knee,ankle};
        int ys[]={64+lift,102,127,171},ye[]={102,144,171,214};
        for(int i=0;i<7;i++){
            int y=61+i*6+lift,x=side?114:96+s*(32-i*2);
            fibre(spine,y,x,y+3,2,base);
            fibre(x,y+3,x-s*6,y+7,2,base);
            if(!skeleton)fibre(spine,y+1,x,y+4,0,wires?141:45);
            if(!clinic_layer)fibre(spine+s*5,y,x,y+3,3,clinic_color(a,2)+5);
        }
        fibre(spine,54,shoulder,64+lift,3,base);
        fibre(96,119,hip,127,6,base);
        for(int i=0;i<4;i++){
            int c=clinic_color(a,zone[i]),x=xs[i],u=xe[i],y=ys[i],v=ye[i];
            int radius=skeleton?3:wires?4:i==2?10:7;
            fibre(x,y,u,v,radius,clinic_layer?base:c+5);
            for(int j=-2;j<=2;j++){
                int offset=j*(radius-1)/2;
                int col=muscle?201+j:wires?c+10+j:skeleton?42+j:c+8+j;
                fibre(x+offset,y+5,u+offset,v-5,0,col);
            }
            if(wires || !clinic_layer){
                int f=(tick+13*i)%32;
                ink(21+x+(u-x)*f/32,68+y+f,3,3,15);
                for(int j=0;j<3;j++)ink(19+u,68+v-7-j*3,7,1,43);
            }
            bearing(x,y,8,c);
        }
        bearing(ankle,214,6,32);
        fibre(ankle,220,ankle+s*14,224,5,base);
        for(int f=0;f<4;f++)fibre(wrist-5+3*f,145,wrist-6+4*f,152+f%3,1,base);
        if(!side && (back || wires)){
            fibre(96,50,shoulder,62,1,138);fibre(96,110,hip,125,1,138);
            for(int j=0;j<4;j++)fibre(96+s*10,66+j*6,96+s*24,62+j*6,1,45);
        }
    }
    int head=clinic_color(a,3),cx=side?100:96;
    fibre(cx,26+lift,cx,33+lift,16,skeleton?41:head+5);
    fibre(cx,33+lift,cx+(side?6:0),43+lift,9,base);
    if(back){
        bearing(cx,31,11,head);
        for(int j=-1;j<=1;j++)fibre(cx+j*5,38,cx+j*5,51,1,138);
    }else{
        int x=side?107:81;
        ink(22+x,94+lift,side?11:30,8,16);
        ink(23+x,96+lift,side?9:28,3,head+12);
        ink(24+x+tick%(side?6:24),96+lift,2,3,15);
        for(int j=0;j<4;j++)ink(22+cx+(side?6:-5),107+lift+2*j,10,1,35);
    }
    if(!skeleton){
        bearing(spine,81+lift,10,clinic_color(a,2));
        if(tick%16<5)ink(20+spine,147+lift,5,4,15);
    }
    int scan=tick*3;
    for(int x=6;x<186;x+=4)ink(22+x,68+scan,2,1,137);
}
// Shared logical coordinates for drawing and picking, before the 2x crop.
static const int scan_y[]={174,103,79,29,143};
static int scan_x(int z){
    static const int anchor[]={114,145,96,96,114};
    return clinic_view==2?99:anchor[z];
}
static int scan_focus_y(void){
    if(clinic_lab && branch==BLOOD)return 87;
    if(clinic_lab && branch==SPINE)return 100;
    return scan_y[clinic_zone];
}
static int scan_left(void){return SDL_clamp(scan_x(clinic_zone)-48,0,96);}
static int scan_top(void){return SDL_clamp(scan_focus_y()-60,0,120);}
static void scanner_click(int button,int x,int y){
    if(x<22 || x>=214 || y<68 || y>=308 || !arc_roster(arc_agent))return;
    if(button==SDL_BUTTON_LEFT){clinic_key(SDLK_z);return;}
    if(button!=SDL_BUTTON_RIGHT)return;
    x-=22;y-=68;
    if(clinic_zoom){x=x/2+scan_left();y=y/2+scan_top();}
    int best=-1,distance=24*24+1;
    for(int z=0;z<5;z++){
        int dx=abs(x-scan_x(z)),dy=y-scan_y[z];
        if(clinic_view!=2 && (z==0 || z==1 || z==4))
            dx=SDL_min(dx,abs(x-(192-scan_x(z))));
        int d=dx*dx+dy*dy;
        if(d<distance){best=z;distance=d;}
    }
    if(best<0)return;
    if(clinic_lab && socket_for[branch]!=best)branch=best;
    clinic_zone=best;
    clinic_select();
}
static void scanner(int a){
    int tick=arc_tick%80,z=clinic_zone;
    if(!clinic_view && !clinic_layer)clinic_body(a);
    else anatomy_model(a,tick);
    int x=scan_x(z),y=scan_focus_y();
    Anatomy *p=body_of(a);
    for(int i=0;i<5;i++)if(p->wear[i] || p->trauma[i]){
        int u=22+scan_x(i),v=68+scan_y[i];
        edge(u-7,v-7,15,15,p->wear[i]>=75 || p->trauma[i]?222:251);
    }
    if(clinic_zoom){
        Uint32 detail[120][96];
        int left=scan_left(),top=scan_top();
        for(int j=0;j<120;j++)memcpy(detail[j],&arc_buf[68+top+j][22+left],sizeof detail[j]);
        for(int j=0;j<240;j++)for(int i=0;i<192;i++)arc_buf[68+j][22+i]=detail[j/2][i/2];
        x=(x-left)*2;y=(y-top)*2;
    }
    int color=p->trauma[z] || p->wear[z]>=75?222:142;
    for(int k=-1;k<=1;k+=2)for(int j=-1;j<=1;j+=2){
        ink(22+x+k*17-(k>0?5:0),68+y+j*15,6,1,color);
        ink(22+x+k*17,68+y+j*15-(j>0?5:0),1,6,color);
    }
    Uint32 elapsed=SDL_GetTicks()-surgery_at;
    if(staff_id(a)==surgery_id && surgery_zone==z && elapsed<1800){
        int gap=SDL_max(4,58-((int)SDL_min(elapsed,1800-elapsed))/14);
        for(int k=-1;k<=1;k+=2){
            int tip=22+x+k*gap,stop=k<0?23:212;
            if(tip<23 || tip>212)continue;
            ink(SDL_min(stop,tip),y+65,abs(stop-tip),6,39);
            ink(SDL_min(stop,tip),y+66,abs(stop-tip),1,46);
            ink(tip-2,64+y,4,8,142);
            if(gap==4)ink(19+x,65+y,6,6,tick%2?15:254);
        }
    }
    edge(20,66,196,244,40);
    static const char *views[]={"FRONTE","DORSO","PROFILO"};
    static const char *layers[]={"CORAZZA","SCHELETRO","MUSCOLI","CIRCUITI"};
    label(23,313,1,142,"%s / %s / %s",views[clinic_view],layers[clinic_layer],clinic_zoom?"2X":"1X");
}
