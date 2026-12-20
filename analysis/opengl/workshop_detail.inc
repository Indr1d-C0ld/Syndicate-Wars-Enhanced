// Receiver plate, rail mounts, a feed belt and the capacitor's return cable.
    for(int i=0;i<17;i++){
        G(i*6,-9,4,3,36);G(i*6,-9,4,1,44);
        G(5+i*6,17,3,2,i%3?34:43);
    }
    for(int i=0;i<5;i++){
        G(-6+i,-4-i,3,18+i,36+i);
        G(53+i,-2,1,12,43-i);
        G(24+i,19+i,3,1,42);
        G(48,18+i,1,2,43-i);
    }
    G(8,1,29,1,46);G(9,4,23,2,34);G(8,7,32,1,39);
    for(int i=0;i<7;i++)G(10+i*4,4,2,1,42);
    G(58,13,48,2,34);G(58,13,12+(tick%12),1,h+11);
    for(int i=0;i<3;i++){G(104,-3+i*5,4,4,34);G(105,-3+i*5,2,2,46);}
    if(j==1){
        // Drum, ratchet teeth and brass belt driven by the moving receiver.
        for(int v=-16;v<=16;v++)for(int u=-16;u<=16;u++){
            int rr=u*u+v*v;
            if(rr>256)continue;
            int rib=cosf(atan2f(v,u)*12+cycle*.47124f)>0;
            int col=rr>220?17:rr>175?(u+v<0?45:37):rr>58?(rib?40:35):rr>24?43:33;
            G(75+u,24+v+mag,1,1,col);
        }
        G(73,22+mag,4,4,45);G(74,23+mag,2,2,35);
        for(int i=0;i<10;i++){
            int b=17+(i*i)/5+mag/2;
            G(89+i*4,b,4,9,65);G(90+i*4,b,2,8,249);G(90+i*4,b+1,1,6,254);
            G(89+i*4,b+4,4,2,38);
        }
        for(int k=0;k<3;k++){
            int p=139+k*47;
            for(int i=0;i<5;i++)G(p+1,-7+i*6,8,2,34);
            G(p+6,-9,1,30,44);G(p+2,-7+(cycle/2)%21,3,3,46);
        }
        G(167,-12,28,2,41);G(168,-12,26,1,46);
    }
    if(j>=3){
        for(int i=0;i<tip-108;i++){
            int ywire=13+(int)(11*sinf(i*3.14159f/(tip-108)));
            G(95+i,ywire,1,5,17);G(95+i,ywire+1,1,2,h+6);
            if((i-cycle*3+120)%40<8)G(95+i,ywire+1,1,1,h+13);
        }
        for(int i=0;i<j+2;i++){
            int n=120+i*15;
            G(n-1,-8,14,3,39);G(n,-8,12,1,45);
            G(n+3,-6,5,1,h+12);G(n,17,12,2,43);G(n+5,-1,1,14,h+11);
        }
        G(tip-4,-4,6,20,39);G(tip-2,-3,1,18,h+13);
        G(75,22+mag,6,11,h+6);G(76,23+mag,4,9,h+12);
    }
    if(j==2){
        for(int i=0;i<6;i++)G(130+i*12,-1,4,13,36);
        G(165,4,96,1,43);
        for(int i=0;i<25;i++){G(170-i/2,10+i,3,1,43);G(170+i/2,10+i,3,1,37);}
    }
    if(slide && j<3){
        int u=7-slide;
        G(20+u*6,-13-u*3,8,4,247);G(21+u*6,-13-u*3,6,1,255);
        G(26+u*6,-12-u*3,2,3,242);
    }
    if(g.wear>300)for(int k=0;k<g.wear/38;k++){
        unsigned r=mix_citizen(3947u*j+k);
        G(r%100,(int)((r>>10)%19)-4,2,1,(k&1)?44:35);
    }
