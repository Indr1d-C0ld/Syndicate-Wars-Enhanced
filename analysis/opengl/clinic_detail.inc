// SPDX-License-Identifier: GPL-2.0-or-later
// Final 192 x 240 pixel pass over the articulated diagnostic rig.
static void clinic_detail(int tick,int lift,int scan,const int lamp[5],const int tier[5]){
    const int ox=22,oy=68;
    // Bevel individual plates with the original indexed ramp.
    for(int y=3;y<77;y++)for(int x=11;x<53;x++){
        int u=ox+3*x,v=oy+3*y;
        Uint32 rgb=arc_buf[v+1][u+1];
        if(rgb==arc_rgb[17] || rgb==arc_rgb[18])continue;
        int n=vga_index[vga_key((Uint8 *)&rgb)],base=n&240;
        if(!n || n==15)continue;
        int bright=base+SDL_min(15,(n&15)+3),dark=base+SDL_max(1,(n&15)-3);
        if(arc_buf[v-2][u+1]!=rgb)ink(u,v,3,1,bright);
        if(arc_buf[v+1][u-2]!=rgb)ink(u,v,1,3,bright);
        if(arc_buf[v+1][u+4]!=rgb)ink(u+2,v,1,3,dark);
        if(arc_buf[v+4][u+1]!=rgb)ink(u,v+2,3,1,dark);
    }
    int head=3*(3+lift),rise=3*lift;
    for(int side=0;side<2;side++){
#define D(X,Y,W,H,C) ink(ox+(side?192-(X)-(W):(X)),oy+(Y),W,H,C)
        int h=lamp[3]&240,m=lamp[2]&240;
        // Segmented temples, retracting lens shutters and jaw vents.
        D(76,head+8,5,18,34);D(77,head+9,1,15,45);
        for(int i=0;i<4;i++){D(79,head+10+3*i,4,1,h+11);D(87,head+28+i*2,7-i,1,41);}
        D(80,head+16,16,8,16);D(81,head+17,14,1,h+9);
        D(82,head+19,12,2,lamp[3]);D(82+tick%12,head+19,2,2,15);
        for(int j=0;j<3;j++)D(86+j*3,head+4,1,6,h+4);
        for(int y=0;y<10;y++){D(78+y,head+24+y,2,1,36);D(79+y,head+24+y,1,1,45);}
        for(int j=0;j<4;j++)D(85,head+38+2*j,10,1,44);
        // Bundled optical fibres from the neck to the shoulder.
        for(int i=0;i<24;i++){
            int y=54+rise-(int)(4*sinf(i*.135f));
            D(61+i,y,1,5,33);D(61+i,y+1,1,1,m+10);D(61+i,y+3,1,1,43);
            if((tick+i)%24<3)D(61+i,y+1,1,1,15);
        }
        // Layered pectoral armour, lock pins and floating ribs.
        for(int j=0;j<6;j++){
            D(60+j,76+rise+j,24-j,1,m+8-j);
            D(62+j,61+rise+j,1,12-j,m+10-j);
            D(86-j,67+rise+j,1,8,m+4);
        }
        for(int i=0;i<3;i++){
            int y=88+9*i+rise/2;
            D(67+3*i,y,19-2*i,6,34);D(68+3*i,y,18-2*i,1,44);
            D(69+3*i,y+2,15-2*i,2,i<tier[2]?lamp[2]:40);
            for(int j=0;j<4;j++)D(70+i*3+j*3,y+1,1,4,36);
        }
        for(int j=0;j<6;j++)D(89,91+j*4,5,2,j==tick/3%6?15:41);
        D(66,118,23,10,34);D(68,119,20,2,44);D(71,122,12,4,39);
        for(int j=0;j<4;j++)D(72+j*3,122,1,4,46);
        // Twin pistons, service collars and small ratchet teeth.
        for(int i=0;i<3;i++){
            int x=i==0?47:i==1?77:71,y=i==0?76:i==1?135:185;
            int slide=(int)(2+2*sinf(.15708f*tick+side*3.14f+i));
            D(x,y,7,24,33);D(x+1,y,4,22,40);D(x+2,y,1,22,47);
            D(x-1,y+4+slide,9,10,35);D(x,y+5+slide,7,2,44);
            for(int j=0;j<3;j++)D(x,y+8+slide+2*j,7,1,41);
        }
        for(int j=0;j<4;j++){
            int x=(int[]){53,48,80,78}[j],y=(int[]){67+rise,105,131,175}[j];
            int b=lamp[j<2?1:0]&240;
            for(int v=-7;v<=7;v++)for(int u=-7;u<=7;u++){
                int r=u*u+v*v;
                if(r<=49)D(x+u,y+v,1,1,r>37?17:r>25?(u+v<0?46:37):r>10?b+6:r>4?18:b+13);
            }
            D(x-3,y-4,2,1,15);D(x+3,y+3,2,1,42);
        }
        for(int j=0;j<4;j++){
            D(37+j*4,149,3,8+(j==1),35);D(37+j*4,150,1,6,44);D(38+j*4,153,2,1,42);
            D(62+j*5,223,2,5,44);D(62+j*5,229,3,2,34);
        }
        for(int j=0;j<3;j++){
            D(38,118+j*6,1,3,46);D(66,190+j*6,2,4,44);
            D(84,143+j*6,2,3,tier[4]>j?lamp[4]:39);
        }
#undef D
    }
    // Concentric chest turbine. The rotor is independent of breathing.
    for(int v=-12;v<=12;v++)for(int u=-12;u<=12;u++){
        int r=u*u+v*v;
        if(r>144)continue;
        float phase=atan2f(v,u)*6+tick*.471239f;
        int col=r>117?18:r>91?(u+v<0?46:37):r>60?34:r>15?(sinf(phase)>0?lamp[2]:39):r>8?17:15;
        if(r>60 && r<=91 && cosf(phase)>.25f)col=lamp[2];
        ink(ox+95+u,oy+77+rise+v,1,1,col);
    }
    for(int j=0;j<3;j++){
        int y=oy+scan*3+j;
        for(int x=ox+30;x<ox+162;x++){
            Uint32 p=arc_buf[y][x];
            if(p!=arc_rgb[17] && p!=arc_rgb[18])ink(x,y,1,1,j==1?143:136);
        }
    }
}
