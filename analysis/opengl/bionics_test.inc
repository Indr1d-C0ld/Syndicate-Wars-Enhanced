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
    wounds[staff_id(0)]=2;
    ingame.Credits=900;
    long physio_spent=ingame.Expenditure;
    clinic_zone=0;bio->trauma[0]=3;clinic_select();
    arc_key(SDLK_t);arc_key(SDLK_q);arc_key(SDLK_RETURN);
    CHECK(clinic_compare && !clinic_confirm && ingame.Credits==900 && ingame.Expenditure==physio_spent);
    CareQuote q=care_quote(LOCAL_OP);
    CHECK(q.cost==600 && q.balance==300 && q.stride==2 && !q.damage);
    q=care_quote(PHYSIO_OP);
    CHECK(q.cost==900 && !q.balance && q.stride==6 && !q.damage);
    q=care_quote(REHAB_OP);
    CHECK(q.cost==3600 && q.balance==-2700 && q.stride==18 && !q.damage);
    arc_frame();draw_clinic();
    SDL_Surface *care=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
    CHECK(care && SDL_SaveBMP(care,"confronto-cure.bmp")==0);
    SDL_FreeSurface(care);
    {
        int id=staff_id(0),cases=0,choices=0,caps=0,forecasts=0;
        Career original=*member(0);
        Anatomy intact=*bio;
        // All legal combinations, including empty plans and diagnostic zones.
        for(int veteran=0;veteran<2;veteran++)for(int z=0;z<5;z++){
            member(0)->role=2;member(0)->xp=veteran?levels[3]:0;
            clinic_zone=z;
            for(int g=0;g<=3;g++)for(int w=0;w<=2;w++){
                bio->trauma[z]=g;wounds[id]=w;
                care_plan=care_start(0,z);
                for(int l=0;l<=g;l++)for(int f=0;f<=w;f++){
                    care_plan.local=l;care_plan.physio=f;
                    CareQuote mix=care_quote(PLAN_OP);
                    CHECK(care_matches(0,z) && mix.cost==600*l+900*f && mix.balance==900-mix.cost);
                    CHECK(mix.stride==f*(veteran?3:6)+(z==MODGRP_LEGS?2*l:0));
                    CHECK(mix.damage==(z==MODGRP_ARMS?2*l:0));
                    for(int rest=1;rest<=2;rest++)for(int apply=0;apply<2;apply++){
                        CareRemainder result=care_after_win(care_plan,apply,rest);
                        int grades=g,sessions=w;
                        if(apply){grades-=l;sessions-=f;}
                        for(int i=0;i<rest;i++){
                            if(grades)grades--;
                            if(sessions)sessions--;
                        }
                        CHECK(result.grade==grades && result.left==sessions &&
                              result.cost==600*grades+900*sessions);
                        forecasts++;
                    }
                    cases++;
                }
                // Every price threshold and one credit below. Rank the
                // options independently by gain, savings and local grades.
                clinic_confirm=PLAN_OP;
                for(int limit=0;limit<=24;limit++)for(int damage=0;damage<2;damage++){
                    int budget=((limit+1)/2)*300-limit%2;
                    ingame.Credits=budget;
                    int best=0,local=0,physio=0;
                    for(int f=w;f>=0;f--)for(int l=g;l>=0;l--){
                        int price=600*l+900*f;
                        if(price>budget)continue;
                        int points=damage?(z==MODGRP_ARMS?2*l:0):
                            f*(veteran?3:6)+(z==MODGRP_LEGS?2*l:0);
                        int score=10000*points-2*price+l;
                        if(score>best){best=score;local=l;physio=f;}
                    }
                    CareChoice pick=care_best(damage);
                    CHECK(pick.local==local && pick.physio==physio &&
                          pick.cost==600*local+900*physio && 10000*pick.gain-2*pick.cost+local==best);
                    choices++;
                    // The same affordable set must give the same result
                    // when the binding constraint is a personal limit.
                    if(budget>=600 && budget%300==0){
                        care_plan.ceiling=budget;ingame.Credits=5000;
                        CareChoice capped=care_best(damage);
                        CHECK(capped.local==local && capped.physio==physio &&
                              capped.cost==pick.cost && capped.gain==pick.gain);
                        care_plan.ceiling=0;caps++;
                    }
                }
                clinic_confirm=0;ingame.Credits=900;
            }
        }
        CHECK(cases==600 && forecasts==2400);
        CHECK(choices==6000 && caps==2640 && ingame.Expenditure==physio_spent);
        *member(0)=original;*bio=intact;wounds[id]=2;clinic_zone=0;
        arc_click(SDL_BUTTON_LEFT,235,290);arc_click(SDL_BUTTON_LEFT,333,290);
        arc_click(SDL_BUTTON_LEFT,236,289);arc_click(SDL_BUTTON_LEFT,236,306);
        CHECK(clinic_compare && !clinic_confirm);
        arc_click(SDL_BUTTON_LEFT,332,305);
        CHECK(!clinic_compare && clinic_confirm==PLAN_OP && !clinic_cost(PLAN_OP));
        arc_key(SDLK_RETURN);
        CHECK(clinic_confirm==PLAN_OP && ingame.Credits==900);
        arc_click(SDL_BUTTON_LEFT,409,242);arc_click(SDL_BUTTON_LEFT,434,242);
        arc_click(SDL_BUTTON_LEFT,410,258);arc_click(SDL_BUTTON_RIGHT,410,242);
        arc_click(SDL_BUTTON_LEFT,356,242);
        CHECK(!clinic_cost(PLAN_OP));
        arc_key(SDLK_1);arc_key(SDLK_KP_1);arc_key(SDLK_1);arc_key(SDLK_1);
        arc_key(SDLK_2);arc_key(SDLK_KP_2);arc_key(SDLK_2);
        CHECK(!clinic_cost(PLAN_OP));
        arc_click(SDL_BUTTON_LEFT,410,242);arc_click(SDL_BUTTON_LEFT,433,257);
        arc_click(SDL_BUTTON_LEFT,410,260);arc_click(SDL_BUTTON_LEFT,433,275);
        CHECK(care_plan.local==2 && care_plan.physio==2);
        arc_click(SDL_BUTTON_LEFT,379,275);arc_key(SDLK_RETURN);
        CHECK(clinic_confirm==PLAN_OP && !memcmp(bio,&intact,sizeof intact) && wounds[id]==2);
        CHECK(ingame.Expenditure==physio_spent && ingame.Credits==900);
        ingame.Credits=2400;
        arc_frame();draw_clinic();
        SDL_Surface *draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
        CHECK(draft && SDL_SaveBMP(draft,"piano-cure.bmp")==0);
        SDL_FreeSurface(draft);
        // A cap edits the budget only. Both payment paths must reject
        // the original draft until it fits again.
        arc_click(SDL_BUTTON_LEFT,289,312);arc_click(SDL_BUTTON_LEFT,324,312);
        arc_click(SDL_BUTTON_LEFT,290,311);arc_click(SDL_BUTTON_LEFT,323,327);
        arc_click(SDL_BUTTON_RIGHT,290,312);arc_key(SDLK_KP_6);
        CHECK(!care_plan.ceiling && care_budget()==2400);
        arc_click(SDL_BUTTON_LEFT,290,312);CHECK(care_plan.ceiling==2100);
        arc_key(SDLK_KP_5);arc_key(SDLK_5);
        CHECK(care_plan.ceiling==1500 && clinic_cost(PLAN_OP)==2100 && care_budget()==1500);
        CHECK(lab_order(PLAN_OP,1) && clinic_confirm==PLAN_OP);
        arc_key(SDLK_RETURN);
        CHECK(clinic_confirm==PLAN_OP && !memcmp(bio,&intact,sizeof intact) &&
              ingame.Expenditure==physio_spent && ingame.Credits==2400 && wounds[id]==2);
        for(int i=0;i<2;i++){
            if(i)arc_key(SDLK_3);
            arc_frame();draw_clinic();
            draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
            CHECK(draft && SDL_SaveBMP(draft,i?"cure-limite.bmp":"cure-eccesso.bmp")==0);
            SDL_FreeSurface(draft);
        }
        CHECK(care_plan.local==1 && care_plan.physio==1 && care_quote(PLAN_OP).stride==8);
        arc_click(SDL_BUTTON_LEFT,381,47);arc_click(SDL_BUTTON_LEFT,474,47);
        arc_click(SDL_BUTTON_LEFT,382,46);arc_click(SDL_BUTTON_LEFT,382,67);
        arc_click(SDL_BUTTON_RIGHT,382,47);CHECK(!care_plan.forecast);
        arc_click(SDL_BUTTON_LEFT,382,47);CHECK(care_plan.forecast);
        arc_click(SDL_BUTTON_LEFT,320,135);arc_click(SDL_BUTTON_RIGHT,320,168);
        CHECK(clinic_confirm==PLAN_OP && !clinic_compare && clinic_zone==0);
        CarePlan shown=care_plan;
        for(int i=0;i<2;i++){
            if(i)arc_click(SDL_BUTTON_LEFT,356,242);
            arc_frame();draw_clinic();
            draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
            CHECK(draft && SDL_SaveBMP(draft,i?"cure-attesa.bmp":"cure-previsione.bmp")==0);
            SDL_FreeSurface(draft);
        }
        CHECK(care_plan.forecast && !care_plan.local && clinic_cost(PLAN_OP)==900);
        arc_key(SDLK_KP_3);
        CHECK(!memcmp(&shown,&care_plan,sizeof shown) && !memcmp(bio,&intact,sizeof intact) &&
              ingame.Credits==2400 && ingame.Expenditure==physio_spent && wounds[id]==2);
        arc_key(SDLK_KP_7);CHECK(!care_plan.forecast);
        arc_key(SDLK_7);CHECK(care_plan.forecast);
        arc_click(SDL_BUTTON_LEFT,473,66);CHECK(!care_plan.forecast);
        arc_key(SDLK_7);
        ingame.Credits=1499;arc_key(SDLK_KP_ENTER);
        CHECK(clinic_confirm==PLAN_OP && care_budget()==1499 && care_best(0).gain==6);
        ingame.Credits=2400;arc_key(SDLK_KP_ENTER);
        CHECK(!clinic_confirm && ingame.Credits==900 && ingame.Expenditure==physio_spent+1500);
        CHECK(bio->trauma[0]==2 && wounds[id]==1);
        *bio=intact;wounds[id]=2;ingame.Expenditure=physio_spent;ingame.Credits=2400;
        arc_key(SDLK_p);CHECK(!care_plan.ceiling && !care_plan.forecast);
        fprintf(stderr,"GL care plan forecasts=%d wait, pay, veteran support, live edit and hidden rows checked\n",forecasts);
        arc_key(SDLK_5);arc_click(SDL_BUTTON_LEFT,426,326);CHECK(care_plan.ceiling==2400);
        arc_key(SDLK_5);arc_key(SDLK_6);CHECK(care_plan.ceiling==2400);
        arc_click(SDL_BUTTON_LEFT,502,326);CHECK(!care_plan.ceiling);
        ingame.Credits=5000;
        const int prices[]={3600,3000,2700,2400,2100,1800,1500,1200,900,600,600};
        for(unsigned i=0;i<SDL_arraysize(prices);i++){
            arc_key(SDLK_5);CHECK(care_plan.ceiling==prices[i]);
        }
        arc_key(SDLK_KP_6);CHECK(care_plan.ceiling==900);
        arc_key(SDLK_p);arc_key(SDLK_p);CHECK(!care_plan.ceiling);
        arc_key(SDLK_5);arc_key(SDLK_b);CHECK(!care_plan.ceiling);
        ingame.Credits=2400;
        fprintf(stderr,"GL care plan caps=%d reachable prices, reset, shortfall and protected payment checked\n",caps);
        arc_key(SDLK_3);
        CHECK(care_plan.local==1 && care_plan.physio==2 && care_quote(PLAN_OP).stride==14);
        arc_key(SDLK_KP_4); // No damage gain from treating legs.
        CHECK(care_plan.local==1 && care_plan.physio==2 && ingame.Credits==2400);
        ingame.Credits=599;arc_key(SDLK_KP_3);
        CHECK(care_plan.local==1 && care_plan.physio==2 && clinic_confirm==PLAN_OP);
        ingame.Credits=1800;member(0)->role=2;member(0)->xp=levels[3];
        arc_key(SDLK_KP_3);
        CHECK(care_plan.local==3 && !care_plan.physio && care_quote(PLAN_OP).stride==6);
        *member(0)=original;
        clinic_zone=MODGRP_ARMS;bio->trauma[clinic_zone]=3;clinic_select();
        ingame.Credits=1500;arc_key(SDLK_p);
        arc_click(SDL_BUTTON_LEFT,235,292);arc_click(SDL_BUTTON_LEFT,332,292);
        arc_click(SDL_BUTTON_LEFT,335,292);arc_click(SDL_BUTTON_LEFT,432,292);
        arc_click(SDL_BUTTON_LEFT,336,291);arc_click(SDL_BUTTON_LEFT,236,308);
        arc_click(SDL_BUTTON_RIGHT,336,292);
        CHECK(clinic_confirm==PLAN_OP && !clinic_cost(PLAN_OP));
        for(int i=0;i<2;i++){
            arc_click(SDL_BUTTON_LEFT,i?431:236,i?307:292);
            CareQuote result=care_quote(PLAN_OP);
            CHECK(result.cost==(i?1200:900) && result.stride==(i?0:6) && result.damage==(i?4:0));
            arc_frame();draw_clinic();
            draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
            CHECK(draft && SDL_SaveBMP(draft,i?"cure-danno.bmp":"cure-passo.bmp")==0);
            SDL_FreeSurface(draft);
        }
        arc_key(SDLK_KP_3);arc_key(SDLK_4);arc_key(SDLK_1);
        CHECK(care_plan.local==3 && !care_plan.physio && clinic_cost(PLAN_OP)==1800);
        bio->trauma[clinic_zone]=2;arc_key(SDLK_4);arc_key(SDLK_7);
        CHECK(!care_plan.forecast);
        CHECK(care_plan.local==3 && !care_best(0).gain && !care_best(1).gain);
        bio->trauma[clinic_zone]=3;
        CHECK(ingame.Credits==1500 && ingame.Expenditure==physio_spent && wounds[id]==2);
        arc_key(SDLK_4);arc_key(SDLK_RETURN);
        CHECK(!clinic_confirm && bio->trauma[clinic_zone]==1 && wounds[id]==2 &&
              ingame.Expenditure==physio_spent+1200 && ingame.Credits==300);
        *bio=intact;ingame.Expenditure=physio_spent;ingame.Credits=2400;
        clinic_zone=0;clinic_select();arc_key(SDLK_p);
        fprintf(stderr,"GL care plan goals=%d stride, damage, prices, ties, edit, diagnosis and payment checked\n",choices);
        arc_key(SDLK_p);CHECK(!clinic_confirm && ingame.Credits==2400);
        arc_key(SDLK_l);arc_key(SDLK_p);arc_key(SDLK_7);
        int old_branch=branch;
        arc_click(SDL_BUTTON_LEFT,302,170);arc_click(SDL_BUTTON_RIGHT,242,138);
        CHECK(clinic_lab && care_plan.forecast && clinic_confirm==PLAN_OP && branch==old_branch);
        arc_key(SDLK_p);arc_key(SDLK_l);clinic_zone=0;clinic_select();
        arc_key(SDLK_p);arc_key(SDLK_2);arc_key(SDLK_7);arc_key(SDLK_RIGHT);
        CHECK(!clinic_confirm && arc_agent==1 && wounds[id]==2);
        arc_key(SDLK_LEFT);clinic_zone=0;clinic_select();
        arc_key(SDLK_p);arc_key(SDLK_1);arc_key(SDLK_q);arc_key(SDLK_RETURN);
        CHECK(clinic_compare && !clinic_confirm && ingame.Credits==2400);
        arc_key(SDLK_p);arc_key(SDLK_1);
        bio->trauma[0]=2;arc_key(SDLK_RETURN);
        CHECK(!clinic_confirm && ingame.Credits==2400 && bio->trauma[0]==2);
        bio->trauma[0]=3;arc_key(SDLK_p);arc_key(SDLK_1);arc_key(SDLK_1);arc_key(SDLK_2);
        ingame.Credits=2099;arc_key(SDLK_RETURN);
        CHECK(clinic_confirm==PLAN_OP && ingame.Expenditure==physio_spent && ingame.Credits==2099);
        ingame.Credits=2100;arc_key(SDLK_KP_ENTER);
        Anatomy expected=intact;expected.trauma[0]=1;
        CHECK(!clinic_confirm && !ingame.Credits && ingame.Expenditure==physio_spent+2100);
        CHECK(!memcmp(bio,&expected,sizeof expected) && wounds[id]==1);
        CHECK(lab_order(PLAN_OP,1) && ingame.Expenditure==physio_spent+2100);
        *bio=intact;wounds[id]=2;ingame.Expenditure=physio_spent;ingame.Credits=900;
        clinic_select();arc_key(SDLK_q);
        fprintf(stderr,"GL care plan quotes=%d mixed payment, budget, controls, cancellation and diagnosis checked\n",cases);
    }
    clinic_click(SDL_BUTTON_LEFT,236,273);
    clinic_click(SDL_BUTTON_LEFT,235,246);
    clinic_click(SDL_BUTTON_LEFT,621,246);
    clinic_click(SDL_BUTTON_LEFT,236,245);
    clinic_click(SDL_BUTTON_LEFT,236,258);clinic_click(SDL_BUTTON_LEFT,236,259);
    clinic_click(SDL_BUTTON_LEFT,620,272);
    CHECK(clinic_compare && !clinic_confirm);
    clinic_click(SDL_BUTTON_LEFT,236,246);
    CHECK(!clinic_compare && clinic_confirm==LOCAL_OP);
    clinic_click(SDL_BUTTON_LEFT,236,246);
    CHECK(clinic_confirm==LOCAL_OP && ingame.Credits==900);
    clinic_click(SDL_BUTTON_RIGHT,229,74);clinic_click(SDL_BUTTON_RIGHT,230,98);
    CHECK(clinic_confirm==LOCAL_OP && !clinic_compare);
    clinic_click(SDL_BUTTON_RIGHT,230,74);
    CHECK(clinic_compare && !clinic_confirm && clinic_zone==0);
    clinic_click(SDL_BUTTON_LEFT,620,271);
    CHECK(clinic_confirm==PHYSIO_OP && !clinic_compare);
    clinic_click(SDL_BUTTON_RIGHT,622,101);
    clinic_click(SDL_BUTTON_LEFT,240,250);
    CHECK(clinic_compare && !clinic_confirm && clinic_zone==1);
    clinic_click(SDL_BUTTON_LEFT,240,286);
    CHECK(clinic_compare && !clinic_confirm && clinic_cost(REHAB_OP)==1800);
    ingame.Credits=1800;clinic_click(SDL_BUTTON_LEFT,240,286);
    CHECK(clinic_compare && !clinic_confirm);
    clinic_click(SDL_BUTTON_LEFT,240,285);
    CHECK(!clinic_compare && clinic_confirm==REHAB_OP && ingame.Credits==1800);
    ingame.Credits=900;
    arc_key(SDLK_l);clinic_click(SDL_BUTTON_RIGHT,230,84+16*EYES);
    CHECK(clinic_lab && branch==EYES && clinic_zone==socket_for[EYES] && clinic_compare);
    arc_key(SDLK_l);clinic_click(SDL_BUTTON_RIGHT,230,74);
    CHECK(!clinic_lab && clinic_compare && !clinic_zone && ingame.Expenditure==physio_spent);
    arc_key(SDLK_DOWN);CHECK(!clinic_compare && clinic_zone==1);
    CHECK(!care_quote(LOCAL_OP).cost && !care_quote(LOCAL_OP).stride);
    bio->trauma[1]=2;q=care_quote(REHAB_OP);
    CHECK(q.stride==12 && q.damage==4 && q.cost==3000);
    arc_key(SDLK_q);arc_key(SDLK_t);CHECK(!clinic_compare && clinic_confirm==LOCAL_OP);
    CHECK(bio->trauma[0]==3 && bio->trauma[1]==2 && wounds[staff_id(0)]==2);
    bio->trauma[0]=bio->trauma[1]=0;clinic_zone=2;clinic_select();
    CHECK(care_quote(REHAB_OP).stride==12 && !care_quote(REHAB_OP).damage);
    arc_key(SDLK_f);CHECK(clinic_confirm==PHYSIO_OP && wounds[staff_id(0)]==2);
    arc_key(SDLK_RIGHT);CHECK(!clinic_confirm && ingame.Credits==900);
    arc_key(SDLK_LEFT);clinic_zone=2;clinic_select();
    arc_key(SDLK_f);ingame.Credits=899;arc_key(SDLK_RETURN);
    CHECK(!clinic_confirm && wounds[staff_id(0)]==2 && ingame.Expenditure==physio_spent);
    ingame.Credits=900;arc_key(SDLK_f);
    CHECK(clinic_confirm==PHYSIO_OP && clinic_cost(PHYSIO_OP)==900);
    arc_frame();draw_clinic();
    SDL_Surface *physio=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
    CHECK(physio && SDL_SaveBMP(physio,"fisioterapia.bmp")==0);
    SDL_FreeSurface(physio);
    int prior_penalty=stride_penalty(0);
    arc_key(SDLK_KP_ENTER);
    CHECK(!clinic_confirm && !ingame.Credits && ingame.Expenditure==physio_spent+900);
    CHECK(wounds[staff_id(0)]==1 && 2*stride_penalty(0)==prior_penalty);
    CHECK(bio->trauma[2]==2 && bio->scars==4 && clinic_cost(REHAB_OP)==2100);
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
    ingame.Credits=900;arc_key(SDLK_f);
    CHECK(!clinic_confirm && !clinic_cost(PHYSIO_OP) && ingame.Credits==900);
    ingame.Credits=0;
    arc_key(SDLK_t);CHECK(!clinic_confirm && !clinic_cost(LOCAL_OP));
    CHECK(!bio->trauma[2] && bio->scars==4 && ingame.Credits==0);
    arc_key(SDLK_g);CHECK(arc_agent==0 && clinic_zone==2 && !clinic_confirm);
    bio->trauma[3]=1;bio->trauma[0]=1;body_of(1)->trauma[4]=3;
    arc_key(SDLK_l);arc_key(SDLK_g);
    CHECK(!clinic_lab && arc_agent==1 && clinic_zone==4);
    ingame.Credits=600;arc_key(SDLK_t);CHECK(clinic_confirm==LOCAL_OP);
    arc_key(SDLK_g);CHECK(!clinic_confirm && arc_agent==0 && clinic_zone==0);
    arc_key(SDLK_g);CHECK(arc_agent==0 && clinic_zone==3);
    arc_key(SDLK_g);CHECK(arc_agent==1 && clinic_zone==4);
    CHECK(body_of(1)->trauma[4]==3 && bio->trauma[0]==1 && bio->trauma[3]==1 && ingame.Credits==600);
    ingame.Credits=0;
    body_of(1)->trauma[4]=0;bio->trauma[0]=0;
    arc_key(SDLK_g);CHECK(arc_agent==0 && clinic_zone==3);
    bio->trauma[3]=0;clinic_zone=2;clinic_select();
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
