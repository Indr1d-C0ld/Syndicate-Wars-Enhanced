// SPDX-License-Identifier: GPL-2.0-or-later
// Indexed six-face cabinets rotate around the centre of mass. Project the
// lowest corner onto the contact plane, even while the body rolls.
static void spill_furniture(void){
    spill_boxes=0;
    for(int i=0;i<SPILL_CAP;i++){
        const Spill *s=spills+i;
        float age=(Sint32)(render_anim_turn-s->born)/256.f;
        if(!s->size || s->type<SPL_MONITOR || age<0 || age>300)continue;
        SpillPose q=spill_pose(s,age);
        PanelPoint p=q.pos;
        if(fabsf(p.x-engn_xc)>9500 || fabsf(p.z-engn_zc)>9500)continue;
        int rack=s->type==SPL_RACK;
        float w=s->size,h=w*(rack?1.48f:.83f),d=w*.56f;
        float yaw=atan2f(s->uz,s->ux)+1.5708f+q.turn*(.4f+(s->seed%9)*.13f);
        float ux=cosf(yaw),uz=sinf(yaw);
        float angle=q.turn*(rack?4.712389f:7.853982f);
        float c=cosf(angle),sn=sinf(angle);
        p.y+=fabsf(c)*h+fabsf(sn)*d;
        SkinPoint v[8];
        for(int k=0;k<8;k++){
            float x=k&1?w:-w,y=k&2?-h:h,z=k&4?-d:d;
            float across=z*c-y*sn;
            v[k]=(SkinPoint){p.x+ux*x-uz*across,p.y+y*c+z*sn,p.z+uz*x+ux*across,0,0};
        }
        static const int sides[6][4]={{0,1,2,3},{4,5,6,7},{0,1,4,5},{2,3,6,7},{0,2,4,6},{1,3,5,7}};
        int before=skin_stats.count;
        for(int j=0;j<6;j++){
            const int *m=sides[j];
            int tile=!j?(rack?RACK:DISPLAY):j==1?CHARRED:j==2?TOP:SIDE;
            room_quad(v[m[0]],v[m[1]],v[m[2]],v[m[3]],tile,j==0?44:28,q.ground);
        }
        spill_boxes+=skin_stats.count>before;
    }
}
