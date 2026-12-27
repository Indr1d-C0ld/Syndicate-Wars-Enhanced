// The career fixture has just installed a level-one chest and enabled its circuit.
{
    Laboratory before=laboratory;
    long credits=ingame.Credits,spent=ingame.Expenditure;
    laboratory=(Laboratory){.parts=6};
    arc_key(SDLK_l);CHECK(clinic_lab && branch==0);
    arc_key(SDLK_DOWN);arc_key(SDLK_DOWN);
    CHECK(branch==CORE && clinic_zone==MODGRP_CHEST);
    arc_key(SDLK_PLUS);arc_key(SDLK_e);CHECK(!clinic_confirm && laboratory.parts==6);
    arc_key(SDLK_MINUS);arc_key(SDLK_e);CHECK(clinic_confirm==RESEARCH_OP);
    arc_key(SDLK_RETURN);CHECK(laboratory.parts==5 && laboratory.plans==design_bit(CORE,1));
    arc_key(SDLK_RETURN);CHECK(clinic_confirm==FIT_OP && ingame.Credits==credits);
    arc_key(SDLK_RIGHT);CHECK(!clinic_confirm && arc_agent==1);
    arc_key(SDLK_LEFT);CHECK(arc_agent==0);
    arc_key(SDLK_RETURN);arc_key(SDLK_RETURN);
    CHECK(body_of(0)->fitted[CORE]==1 && ingame.Credits==credits-820 && ingame.Expenditure==spent+820);
    CHECK(!body_of(1)->fitted[CORE] && aug[staff_id(0)].recovery[2]==96);
    Anatomy *bio=body_of(0);
    bio->wear[2]=100;bio->trauma[2]=2;bio->scars=4;
    CHECK(drive_state(0,2)==6);
    career_file(6,1);career_file(6,0);
    CHECK(!staff_fault && bio->wear[2]==100 && bio->trauma[2]==2 && bio->scars==4 && bio->fitted[CORE]==1);
    CHECK(laboratory.parts==5 && laboratory.plans==design_bit(CORE,1));
    clinic_zone=2;clinic_select();
    ingame.Credits=1199;arc_key(SDLK_r);arc_key(SDLK_RETURN);
    CHECK(bio->wear[2]==100 && ingame.Credits==1199);
    ingame.Credits=2400;arc_key(SDLK_r);arc_key(SDLK_RETURN);
    CHECK(!bio->wear[2] && ingame.Credits==1200);
    arc_key(SDLK_h);arc_key(SDLK_RETURN);
    CHECK(!bio->trauma[2] && bio->scars==4 && ingame.Credits==0);
    arc_key(SDLK_l);branch=CORE;clinic_select();arc_key(SDLK_MINUS);
    arc_key(SDLK_RETURN);arc_key(SDLK_RETURN);
    CHECK(!bio->fitted[CORE] && ingame.Credits==0);
    for(int b=0;b<BRANCHES;b++){
        branch=b;clinic_select();
        for(int n=1;n<=branch_count(b);n++){
            choice=n;laboratory.parts=50;
            int blocked=n==3 && ((b==CORE && background_type!=0) || (b==SHELL && background_type!=1));
            if(laboratory.plans&design_bit(b,n))continue;
            CHECK(!!lab_order(RESEARCH_OP,1)==blocked);
        }
    }
    arc_key(SDLK_l);CHECK(!clinic_lab);
    *bio=(Anatomy){0};laboratory=before;ingame.Credits=credits;ingame.Expenditure=spent;
    branch=0;clinic_zone=2;clinic_select();surgery_id=-1;
    fprintf(stderr,"GL bionics development, installation, cancellation, service, therapy and persistence checked\n");
}
