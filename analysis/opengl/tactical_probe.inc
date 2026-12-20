// SPDX-License-Identifier: GPL-2.0-or-later
// Probe the original map list on a copy of the actor. Preserve door globals.
// Only installed in the hidden London regression at the beginning of a turn.
extern short do_move_colide(struct Thing *,int,int,struct MyMapElement *);
extern short word_1AA38E,word_1AA390,word_1AA392,word_1AA394;
static void test_london_passages(void){
    if(!brace_test || !verify || !getenv("SWFX_TACTICAL_TEST") || env_tick!=3 ||
       !game_col_vects_list || !game_col_vects || gap_count || !arc_person(0))return;
    short saved[]={word_1AA38E,word_1AA390,word_1AA392,word_1AA394};
    struct Thing actor=*arc_person(0);
    int scanned=0,crossed=0,protected=0,other=0;
    unsigned char seen[65536]={0};
    for(int k=1;k<next_vects_list && scanned<12;k++){
        struct ColVectList link=game_col_vects_list[k];
        int id=link.Object,v=link.Vect;
        if(!v || seen[v] || v>=next_col_vect || id<=0 || id>=THINGS_LIMIT || things[id].Type!=TT_BUILDING ||
           things[id].SubType==SubTT_BLD_GATE || (link.NextColList&0x8000))continue;
        struct ColVect c=game_col_vects[v];
        if(c.Face<0 && (-c.Face>=next_object_face4 || (game_object_faces4[-c.Face].GFlags&FGFlg_Unkn10)))continue;
        float len=hypotf(c.X2-c.X1,c.Z2-c.Z1);
        if(len<450)continue;
        float ux=(c.X2-c.X1)/len,uz=(c.Z2-c.Z1)/len;
        float x=(c.X1+c.X2)*.5f,z=(c.Z1+c.Z2)*.5f;
        int cell=city_index(x,z);
        if(!cell || abs(ground_height(x,z)-c.Y1)>100)continue;
        actor.X=lrintf(x+uz*12)*256;actor.Z=lrintf(z-ux*12)*256;actor.Y=c.Y1*32;
        int dx=lrintf(-uz*24*256),dz=lrintf(ux*24*256);
        if(do_move_colide(&actor,dx,dz,game_my_big_map+cell)!=v)continue;
        Gap g={.owner=id,.key=things[id].U.UObject.Object,.face=c.Face,.vector=v};
        WeakSpot a={v,c.Face,100,{x-40*ux,c.Y1+104,z-40*uz}};
        WeakSpot b={v,c.Face,100,{x+40*ux,c.Y1+104,z+40*uz}};
        if(!gap_pair(&g,&a,&b,c,c.Y1))continue;
        seen[v]=1;scanned++;
        gaps[0]=g;gap_count=1;
        int blocker=do_move_colide(&actor,dx,dz,game_my_big_map+cell);
        crossed+=blocker==0;
        other+=blocker>0 && blocker!=v;
        protected+=!tactical_pass(&actor,v,id,dx>>7,dz>>7) ? 0 :
            !gap_cut(&g,(actor.X>>8)+185*ux,(actor.Z>>8)+185*uz,dx>>7,dz>>7,actor.Radius);
        gap_count=0;gaps[0]=(Gap){0};
    }
    word_1AA38E=saved[0];word_1AA390=saved[1];word_1AA392=saved[2];word_1AA394=saved[3];
    fprintf(stderr,"GL London walls=%d pass=%d flank=%d other=%d\n",scanned,crossed,protected,other);
}
