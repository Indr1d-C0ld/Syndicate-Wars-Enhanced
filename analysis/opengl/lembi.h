// SPDX-License-Identifier: GPL-2.0-or-later
// Four inextensible strips per side, integrated offline in the actor frame.
// A periodic warmup makes phase 11 join phase 0 without a velocity jump.
typedef struct {double x,y,rise;} Hem;
static int shock_frame=-1;
static void coat_strip(Hem strip[61],int side,double pace,double swing,double turn,double drag){
    double x[5]={0},y[5]={0},vx[5]={0},vy[5]={0};
    int steps=shock_frame>=0?4*(shock_frame+1):192;
    for(int t=1;t<=steps;t++){
        double phase=swing+(t-steps)*M_PI/24;
        double pulse=shock_frame<0?0:copysign(1,shock)*sin(M_PI*fmin(1,t/9.));
        for(int i=1;i<=4;i++){
            double f=i*.25;
            double air=pace*(2.5+1.6*side*sin(phase-.85*f));
            double cross=pulse*(side*shock>0?4.6:6.4);
            double ax=side*air-turn*3.1-cross;
            double ay=side*pace*4.6*cos(phase)-pace*3.2-drag*.26-fabs(pulse)*3;
            vx[i]=.63*vx[i]+.18*(x[i-1]+f*ax-x[i]);
            vy[i]=.63*vy[i]+.18*(y[i-1]+f*ay-y[i]);
            x[i]+=vx[i];y[i]+=vy[i];
            double d=hypot(x[i]-x[i-1],y[i]-y[i-1]);
            if(d>7.5){
                x[i]=x[i-1]+(x[i]-x[i-1])*7.5/d;
                y[i]=y[i-1]+(y[i]-y[i-1])*7.5/d;
            }
        }
    }
    double rise[5]={0};
    for(int i=1;i<=4;i++){
        double d=hypot(x[i]-x[i-1],y[i]-y[i-1]);
        rise[i]=rise[i-1]+8.5-sqrt(8.5*8.5-d*d);
    }
    for(int j=0;j<=60;j++){
        double u=fmax(0,(34-j)/8.5);
        int k=u>=4?3:(int)u;
        double a=u-k;
        strip[j]=(Hem){x[k]+a*(x[k+1]-x[k]),y[k]+a*(y[k+1]-y[k]),rise[k]+a*(rise[k+1]-rise[k])};
    }
}

// Scan the actual thigh, shin and boot ellipsoids before projection.
// Samples describe a pair of enclosing contours in the pelvis frame.
typedef struct {double outer,front,back;} Clearance;
static Clearance legs[2][80];
static int leg_pass;
static void leg_section(double x,double y,double z,double a,double b,double c){
    for(int k=fmax(0,floor(z-c-1));k<=z+c+1 && k<80;k++){
        double t=fmax(0,fabs(k-z)-1)/c;
        double r=sqrt(fmax(0,1-t*t));
        Clearance *q=&legs[leg_pass-1][k];
        q->outer=fmax(q->outer,fabs(x)+r*a);
        q->front=fmax(q->front,y+r*b);
        q->back=fmax(q->back,-y+r*b);
    }
}
// Keep the centre back seam joined. Allow the front opening to widen
// around the raised knee. Air drag pulls slack fabric only.
static void fit_skirt(int s,double h,double f,double u,double v,double fold,
                      double *x,double *y,double *z){
    if(*z>h+12 || falling)return;
    double right=0,front=0,back=0,centre=0;
    int side=s>0,k=(int)lrint(*z);
    for(int j=k-10;j<=k+10;j++){
        if(j<0 || j>=80)continue;
        double taper=(j>k?.018:.062)*(j-k)*(j-k);
        Clearance r=legs[side][j];
        right=fmax(right,r.outer-taper);
        front=fmax(front,r.front-taper);
        back=fmax(back,r.back-taper);
        centre=fmax(centre,legs[!side][j].back-taper);
    }
    double weight=ease((h+12-*z)/6);
    // Rounded corners instead of a circular section that cuts the knees.
    double edge=fmax(right+1.9,14+4*f)+.52*fold;
    double gap=f*f*(v>0?4+.28*front:.8);
    double lateral=fmin(1,u*1.35);
    double travel=fmin(1,fabs(v)*1.35);
    double open=gap*(1-lateral);
    double sideX=edge*(.73*lateral+.27*u)+open;
    double limit=v>0?front:back;
    if(v<0)limit+=fmax(0,centre-back)*(1-ease(u*2.7));
    double extent=fmax(limit+2.2,8.7+2.1*f)+.48*fold;
    double sideY=copysign(extent*(.73*travel+.27*fabs(v)),v);
    double extra=fmin(3.2,fmax(0,s*(*x)-sideX));
    sideX+=extra*u*.63;
    sideY-=fmin(6,fmax(0,sideY-*y))*(v<0?.61:.10)*u;
    *x+=weight*(s*sideX-*x);
    *y+=weight*(sideY-*y);
}
