// SPDX-License-Identifier: GPL-2.0-or-later
static double rotor_angle;
// Material 6 is reserved for weapon parts. Its four upper bits locate
// the moving highlight, the bolt race, the coils and the muzzle jacket.
static void mechanism(double x,double y,double z,double cy,double slope,double len,double radius){
    int model=response?(int)(response-responses):-1;
    double phase=rotor_angle;
    int count=grip==1?3:4;
    for(int j=0;j<count;j++){
        double t=(grip==1?1.5:3.3)*j+1;
        region=6+8*(grip==3?9+j:1+j);
        if(grip==3){
            part(x,y+t*cy,z+t*slope,radius+1.3,1.3,radius+1.4,0x498198);
        }else{
            part(x,y+t*cy,z+t*slope+radius*.8,radius*.91,grip==1?1.1:1.9,1.7,0x747e8f);
        }
    }
    region=0;
    if(model==AIM_UZI || model==AIM_RIFLE || model==AIM_RAP){
        // Reciprocating slider follows the receiver on the recoil rig.
        double t=(model==AIM_UZI?4:9)-(model==AIM_UZI?4:7)*fmax(0,kick);
        part(x-1,y+t*cy,z+radius+2+t*slope,1.5,2.1,1.1,0xc1bdac);
    }
    if(model==AIM_RIFLE){
        for(int j=-5;j<10;j++)
            part(x,y+j*cy,z+8+j*slope,2.1,1.2,2.1,j<8?0x232e41:0x96a6a7);
        part(x,y+3,z+6,1.6,2.3,3,0x364359);
        part(x,y+10*cy,z+8+10*slope,1.6,1.1,1.6,0xc95b38);
    }
    if(model==AIM_RAP || model==AIM_FIRE){
        int tank=model==AIM_FIRE;
        part(x,y+9*cy,z-6+9*slope,5,6,4.2,tank?0x99492c:0x57613e);
        part(x,y+10*cy,z-7+10*slope,5.6,1.3,4.5,0xa7a596);
    }
    if(model==AIM_Q || model==AIM_ELECTRIC || model==AIM_BEAM){
        for(int s=-1;s<=1;s+=2){
            double reach=model==AIM_Q?6:model==AIM_BEAM?3.5:4.7;
            for(int j=10;j<=len-2;j++){
                double off=reach*(model==AIM_ELECTRIC?.65+.35*cos(j*.65):1);
                region=j%7==0?6+8*(9+j%4):0;
                part(x+s*off,y+j*cy,z+j*slope,1.5,1.4,1.8,j>len-6?0x8c9daf:0x414863);
            }
        }
    }
    if(grip==2 && (model<0 || model==AIM_MINI)){
        for(int j=0;j<4;j++){
            double a=phase+j*M_PI*.5,dx=3.3*cos(a),dz=3.3*sin(a);
            region=6+8*(5+j);
            link3(x+dx,y+12*cy,z+12*slope+dz,x+dx,y+len*cy,z+len*slope+dz,1.7,1.5,0x8491a4);
        }
    }
    region=6+8*13;
    for(int j=0;j<3;j++){
        double t=len-3+j;
        part(x,y+t*cy,z+t*slope,radius*.9,1.1,radius*.9,0x7d8691);
    }
    region=0;
}
