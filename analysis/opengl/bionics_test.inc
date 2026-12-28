// The career fixture has just installed a level-one chest and enabled its circuit.
{
    Laboratory before=laboratory;
    long credits=ingame.Credits,spent=ingame.Expenditure;
    laboratory=(Laboratory){.parts=6};
    ResearchPlan plan=research_plan(CORE,3);
    CHECK(plan.first==1 && plan.total==9 && plan.missing==3);
    CHECK(!laboratory.plans && laboratory.parts==6 && ingame.Credits==credits);
    CHECK(prototype_faction(CORE,3)==0 && prototype_faction(SHELL,3)==1 && prototype_faction(EYES,3)==-1);
    arc_key(SDLK_l);CHECK(clinic_lab && branch==0);
    arc_key(SDLK_DOWN);arc_key(SDLK_DOWN);
    CHECK(branch==CORE && clinic_zone==MODGRP_CHEST);
    arc_key(SDLK_PLUS);arc_key(SDLK_e);CHECK(!clinic_confirm && laboratory.parts==6);
    arc_key(SDLK_MINUS);arc_key(SDLK_e);CHECK(clinic_confirm==RESEARCH_OP);
    arc_key(SDLK_RETURN);CHECK(laboratory.parts==5 && laboratory.plans==design_bit(CORE,1));
    plan=research_plan(CORE,3);
    CHECK(plan.first==2 && plan.total==8 && plan.missing==3);
    plan=research_plan(CORE,2);
    CHECK(plan.first==2 && plan.total==3 && !plan.missing);
    plan=research_plan(CORE,1);
    CHECK(!plan.first && !plan.total && !plan.missing);
    CHECK(research_plan(EYES,3).total==9);
    arc_key(SDLK_RETURN);CHECK(clinic_confirm==FIT_OP && ingame.Credits==credits);
    arc_key(SDLK_RIGHT);CHECK(!clinic_confirm && arc_agent==1);
    arc_key(SDLK_LEFT);CHECK(arc_agent==0);
    arc_key(SDLK_RETURN);arc_key(SDLK_RETURN);
    CHECK(body_of(0)->fitted[CORE]==1 && ingame.Credits==credits-820 && ingame.Expenditure==spent+820);
    CHECK(!body_of(1)->fitted[CORE] && aug[staff_id(0)].recovery[2]==96);
    Anatomy *bio=body_of(0);
    CHECK(circuit_cost(0,2,1)==12 && circuit_preview(0,2,1,CORE,0)==8);
    CHECK(circuit_preview(0,2,2,CORE,2)==10 && circuit_preview(0,2,1,BLOOD,1)==17);
    CHECK(circuit_preview(0,2,1,SPINE,1)==14 && circuit_preview(0,2,1,EYES,1)==12);
    CHECK(circuit_cost(0,3,0)==0 && circuit_preview(0,3,1,EYES,1)==7);
    CHECK(bio->fitted[CORE]==1 && !bio->fitted[BLOOD] && ingame.Credits==credits-820);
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
    wounds[staff_id(0)]=1;
    ingame.Credits=600;
    long prior=ingame.Expenditure;
    arc_key(SDLK_t);CHECK(clinic_confirm==LOCAL_OP && bio->trauma[2]==2 && ingame.Credits==600);
    arc_key(SDLK_RIGHT);CHECK(!clinic_confirm && bio->trauma[2]==2);
    arc_key(SDLK_LEFT);clinic_zone=2;
    arc_key(SDLK_t);ingame.Credits=599;arc_key(SDLK_RETURN);
    CHECK(!clinic_confirm && ingame.Expenditure==prior && bio->trauma[2]==2);
    ingame.Credits=600;arc_key(SDLK_t);arc_key(SDLK_RETURN);
    CHECK(bio->trauma[2]==1 && wounds[staff_id(0)]==1 && bio->scars==4);
    CHECK(ingame.Credits==0 && ingame.Expenditure==prior+600 && clinic_cost(REHAB_OP)==1500);
    ingame.Credits=1500;arc_key(SDLK_h);arc_key(SDLK_RETURN);
    CHECK(!wounds[staff_id(0)]);
    arc_key(SDLK_t);CHECK(!clinic_confirm && !clinic_cost(LOCAL_OP));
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
