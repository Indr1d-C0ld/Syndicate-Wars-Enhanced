// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include "renderer.c"
u32 render_anim_turn;
int main(void){
    assert(collapse_age(34*256,0)==0);
    assert(eject_progress(.28f)==0 && eject_progress(1.f)==1.f);
    Ruin tower={.box.levels=6,.seed=108};
    plan_floors(&tower,2,NULL);
    assert(tower.release[0][2]==0 && tower.release[0][1]==38);
    for(int level=0;level<6;level++)for(int j=0;j<4;j++){
        float start=tower.release[level][j];
        assert(floor_progress(&tower,start,level,j)==0);
        assert(floor_progress(&tower,start+13+level,level,j)==1);
        for(int tick=0;tick<260;tick++){
            float age=tick*.5f,t=floor_progress(&tower,age,level,j);
            assert(t>=0 && t<=1 && t<=floor_progress(&tower,age+.5f,level,j));
            if(level)assert(t<=floor_progress(&tower,age,level-1,j));
        }
    }
    for(int hit=0;hit<4;hit++){
        Ruin model={.box={1000,1000,300,300,1200,6},.seed=108};
        plan_topple(&model,hit,NULL);
        assert(model.release[0][hit]==0 && model.release[0][hit^3]>30);
        assert((model.lean.x>0)==!!(hit&1) && (model.lean.z>0)==!!(hit&2));
        assert(lean_at(&model,0)==0 && lean_at(&model,34)<lean_at(&model,72));
        PanelPoint roof=tipped((PanelPoint){0,1200,0},model.lean,model.angle);
        assert(fabsf(hypotf(hypotf(roof.x,roof.z),roof.y)-1200)<.01f);
        assert(roof.x*model.lean.x+roof.z*model.lean.z>230);
        assert(throw_run(&model,4,hit,10)>throw_run(&model,4,hit^3,10));
        for(int j=0;j<4;j++){
            PanelPoint d=throw_axis(&model,5,j);
            assert(fabsf(hypotf(d.x,d.z)-1)<.0001f);
        }
    }
    // All hit sectors, including a hit on an already absent wing.
    unsigned char heated[6]={70,60,45,20,10,0};
    for(int missing=0;missing<=4;missing++)for(int hit=0;hit<4;hit++){
        Ruin model={.box.levels=6,.missing=missing,.seed=73};
        plan_topple(&model,hit,heated);
        int first=0;
        for(int j=0;j<4;j++)if(wing_part(&model,j)){
            first+=model.release[0][j]==0;
            for(int k=0;k<j;k++)if(wing_part(&model,k))
                assert(fabsf(model.release[0][j]-model.release[0][k])>=8.f);
            for(int l=1;l<6;l++)
                assert(floor_landing(&model,l,j)>floor_landing(&model,l-1,j));
        }
        assert(first==1);
    }
    puts("PASS all 20 impact and support configurations under heat");
    Ruin stressed={.box.levels=6,.missing=1};
    for(int i=6;i<36;i+=6)for(int k=0;k<3;k++)stressed.fire.failed[i+k]=1;
    plan_topple(&stressed,0,NULL);
    assert(stressed.release[0][2]==0 && stressed.release[0][1]>0);
    puts("PASS opposite hits, rigid lean, biased ejection and unsupported wing");
    Wing wing={.body=tower};
    wing.body.solo=3;
    damage_contents(&wing,570,1000);
    Ruin saved=wing.body;
    render_anim_turn=140*256;
    damage_contents(&wing,250,1000);
    int unchanged=0,added=0;
    for(int i=0;i<36;i++){
        if(saved.damage[i]){
            assert(wing.body.damage[i]==saved.damage[i]);
            unchanged++;
        }else{
            assert(wing.body.damage[i]>140*1.35f);
            added++;
        }
    }
    assert(unchanged && added);
    assert(room_fault(30,40,0).crush==0);
    assert(room_fault(65,40,0).heat>0);
    assert(room_fault(65,40,3<<12).steam>0);
    Fault old=room_fault(300,40,0);
    assert(old.crush==1 && !old.heat && !old.arc && !old.steam);
    render_anim_turn=0;
    tower.box.x=tower.box.z=1000;tower.box.rx=tower.box.rz=300;
    for(int j=0;j<4;j++)for(int l=0;l<6;l++){
        PanelPoint start=ruin_piece(&tower,l,j,0);
        assert((start.x>1000)==!!(j&1) && (start.z>1000)==!!(j&2));
    }
    FloorBay bay={.site={900,20,800},.height=400,.start=1000,.internal=2600};
    render_anim_turn=2000;
    pulses[0]=(Pulse){BURST_FX,1,900,220,800,900,0,1800}; // Before damage
    pulses[1]=(Pulse){BURST_FX,2,900,720,800,1700,0,1800}; // Too high
    pulses[2]=(Pulse){BURST_FX,3,900,220,800,1300,0,600}; // Expired
    pulses[3]=(Pulse){FIRE_FX,4,900,220,800,1500,0,1800};
    check_splice(&bay);
    assert(!bay.failed);
    FloorBay interior=bay;
    pulses[4]=(Pulse){BURST_FX,5,940,220,810,1900,0,1800};
    pulses[5]=(Pulse){BURST_FX,6,940,220,810,1750,0,1800};
    check_splice(&bay);
    assert(bay.failed==1750);
    memset(pulses,0,sizeof pulses);
    render_anim_turn=2900;
    check_splice(&bay);
    check_splice(&interior);
    assert(bay.failed==1750 && interior.failed==2600);
    // A passing wave cannot kick a chip that lands behind its front.
    LooseChip chip={0};
    FlashSite wave={{0,0,0},1,1};
    PanelPoint where={236,0,0};
    assert(!kick_chip(&chip,where,wave,7,10));
    wave.turns=3;
    assert(!kick_chip(&chip,where,wave,7,.25f));
    assert(!kick_chip(&chip,(PanelPoint){900,0,0},wave,7,10));
    assert(kick_chip(&chip,where,wave,7,10));
    assert(chip.dx>0 && chip.dz==0 && chip.height>0 && chip.hit==render_anim_turn-256);
    assert(!kick_chip(&chip,where,wave,7,10));
    render_anim_turn+=20*256;
    assert(kick_chip(&chip,where,wave,7,10));
    return 0;
}
