// SPDX-License-Identifier: GPL-2.0-or-later
// Independent channels for wrist elevation, support hand and receiver.
static int grip;
static double kick;
static double ready=1,service,feed,shock,twist;
static int handling,sidefall;
static double ease(double u){
    u=fmin(1,fmax(0,u));
    return u*u*(3-2*u);
}
static void prepare_move(int n){
    int step=n/8%32;
    handling=1;
    grip=1+n/256;
    kick=service=feed=shock=twist=0;
    ready=ease(step/7.);
    if(step>=8 && step<20){
        double t=(step-8)/11.;
        // The elbow leads on withdrawal, the wrist leads on insertion.
        twist=sin(2*M_PI*t)*sin(M_PI*t);
        service=ease(t*3)*ease((1-t)*3);
        feed=ease((t-.18)*4)*ease((.85-t)*4);
    }
    if(step>=20){
        static const double force[]={.42,.89,1,.65,.27,.08};
        shock=force[(step-20)%6]*(step<26?-1:1);
    }
    if(n>=768){
        grip=0;ready=1;shock=service=feed=0;
        sidefall=n>=864?1:-1;
        double t=(n%96/8)/11.,d=ease(t/.84);
        double fold=sin(M_PI*d);
        torso=sidefall*(1.55*d+.32*fold);
        thigh=sidefall*(1.55*d-.44*fold);
        shin=sidefall*(1.55*d+.48*fold);
        hipz=5+23*cos(thigh)+22*cos(shin)+6*d+2*sin(M_PI*ease((t-.84)/.16));
        offset_z=(50-hipz)*.5;
        spread=12*fold+7*d;lag=9*fold;
        falling=1;
    }
}
