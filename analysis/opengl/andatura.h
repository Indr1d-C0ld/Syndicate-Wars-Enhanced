// SPDX-License-Identifier: GPL-2.0-or-later
// Independent full-body poses. Each texel resolves a 3x3 area of the 3D rig.
// Contiguous ranges can be generated independently.
static int stride_set(int batch){
    static unsigned char sheet[384][384][4],regions[384][384];
    static const double recoil[]={0,.48,1,.28};
    int first=batch<3?batch*320:960,last=batch<3?first+320:2112;
    if(batch>3){first=2112+(batch-4)*384;last=first+384;}
    if(batch==11)last=first+960;
    if(batch==12){first=5760;last=first+72;}
    if(batch==13){first=5832;last=first+96;}
    if(batch>=14){first=CROSS_BASE+(batch-14)*576;last=first+576;}
    if(batch==23){first=ROTOR_BASE;last=first+512;}
    if(batch==24){first=SERVICE_BASE;last=first+864;}
    if(batch>=25 && batch<34){first=SPRINT_BASE+(batch-25)*384;last=first+384;}
    if(batch>=34){first=STRAFE_BASE+(batch-34)*576;last=first+576;}
    char name[80];
    snprintf(name,sizeof name,"andatura-%d.txt",batch);
    FILE *f=fopen(name,"w");
    if(!f)return 1;
    kinetic=1;
    for(int n=first;n<last;n++){
        int armed=n>=960,slot=armed?(n-960)%96:n%320;
        int stage=armed?12+(n-960)/96:slot/8;
        if(batch>3)stage=batch<=6?(n-2112)/96:(n-960)/96;
        grip=armed?1+slot/32:0;
        kick=armed?recoil[slot/8%4]:0;
        memset(rgb,0,sizeof rgb);memset(zone,0,sizeof zone);
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)depth[j][i]=1000;
        muzzle=breech=(V){N/2,N/2,0};
        if(batch==11 || batch==13){
            int move=n-first+(batch==13?160:0);
            prepare_move(move);stage=-1;
            shock_frame=shock?(move/8%32-20)%6:-1;
            if(batch==13)grip=0;
        }
        if(batch==12){handling=1;grip=1+(n-first)/24;kick=recoil[1+(n-first)%24/8];stage=-1;}
        if(batch>=24){
            int index=(n-first)/8;
            int p=batch==24?index/12:batch<34?batch-25:batch-34;
            response=responses+p;
            grip=response->grip;
            if(batch==24){
                int step=index%12;
                prepare_move((grip-1)*256+(8+step)*8);
                load_shift=response->mass;
                stage=-1;
                // Draw the magazine, drum, fuel line or cell at different speeds.
                double t=step/11.;
                static const double peak[]={.42,.58,.52,.39,.61,.48,.56,.45,.63};
                double u=t<peak[p]?t/peak[p]:(1-t)/(1-peak[p]);
                feed=ease((u-.29)*1.64);
                twist=sin(M_PI*t*2)*service*(.53+.62*load_shift);
            }else{
                stage=12+index%12;
                kick=recoil[index/12% (batch<34?4:3)];
                if(batch>=34)hips=(index<36?-1:1)*M_PI/4;
                if(p==AIM_MINI)rotor_angle=(index%12)*M_PI/8;
            }
        }else if(batch>=14){
            int index=(n-first)/8;
            stage=index%24;
            grip=1+index/24;
            kick=0;
            if(batch<=19){
                hips=(batch<=16?-1:1)*M_PI/4;
                kick=recoil[(batch-14)%3];
            }else if(batch<=21){
                lifting=1;ready=batch==20?.32:.73;
            }else{
                if(batch==23){rotor_angle=(index/8)*M_PI/16;index=8+index%8;}
                response=responses+index/8;
                grip=response->grip;
                load_shift=response->mass;
                kick=response->curve[index%8];
                handling=1;stage=-1;
            }
        }
        draw(n%8,stage);
        if(sidefall)muzzle.y+=offset_z*4.6*up;
        if(!armed && batch)sidearm(batch-1);
        for(int y=0;y<192;y++)for(int x=0;x<192;x++){
            int u=x+(n%2)*192,v=y+(n/2%2)*192;
            int sum[4]={0};
            for(int j=3*y;j<3*y+3;j++)for(int i=3*x;i<3*x+3;i++){
                if(!rgb[j][i][3])continue;
                for(int c=0;c<4;c++)sum[c]+=rgb[j][i][c];
            }
            for(int c=0;c<4;c++)sheet[v][u][c]=(sum[c]+4)/9;
            regions[v][u]=zone[3*y+1][3*x+1];
            if((x==0 || y==0 || x==191 || y==191) && sum[3]){
                fprintf(stderr,"Clipped gait %d at %d,%d\n",n,x,y);return 2;
            }
        }
        fprintf(f,"%d %.7f %.7f %.7f %.7f %.7f\n",n,muzzle.x/N,muzzle.y/N,
            atan2(muzzle.y-breech.y,muzzle.x-breech.x),breech.x/N,breech.y/N);
        if(n%4!=3)continue;
        png_image im={0};im.version=PNG_IMAGE_VERSION;im.width=im.height=384;
        snprintf(name,sizeof name,"andatura-%03d.png",n/4);im.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&im,name,0,sheet,0,NULL))return 1;
        snprintf(name,sizeof name,"zone-andatura-%03d.png",n/4);im.format=PNG_FORMAT_GRAY;
        if(!png_image_write_to_file(&im,name,0,regions,0,NULL))return 1;
    }
    return fclose(f)!=0;
}
