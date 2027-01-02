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
        // A small correction and a goal selection are each one undo step.
        // Moving through the history keeps the live forecast on screen.
        arc_click(SDL_BUTTON_RIGHT,16,335);arc_click(SDL_BUTTON_LEFT,15,335);
        arc_click(SDL_BUTTON_LEFT,112,335);arc_click(SDL_BUTTON_LEFT,16,334);
        arc_click(SDL_BUTTON_LEFT,16,355);
        CHECK(!care_plan.local && care_cursor==care_last);
        arc_click(SDL_BUTTON_LEFT,16,335);
        CHECK(!memcmp(&shown,&care_plan,sizeof shown) && care_last-care_cursor==1);
        arc_key(SDLK_KP_8);
        CHECK(care_plan.forecast && care_plan.local==2 && care_plan.physio==1 &&
              care_plan.ceiling==1500 && care_last-care_cursor==2);
        arc_frame();draw_clinic();
        draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
        CHECK(draft && SDL_SaveBMP(draft,"cure-cronologia.bmp")==0);
        SDL_FreeSurface(draft);
        arc_key(SDLK_RETURN);
        CHECK(clinic_confirm==PLAN_OP && ingame.Credits==2400 && ingame.Expenditure==physio_spent);
        arc_key(SDLK_8);CHECK(care_plan.ceiling==1800);
        arc_key(SDLK_KP_9);CHECK(care_plan.ceiling==1500);
        arc_key(SDLK_4); // No gain from damage here. Keep the redo branch.
        arc_click(SDL_BUTTON_RIGHT,118,335);arc_click(SDL_BUTTON_LEFT,117,335);
        arc_click(SDL_BUTTON_LEFT,214,335);arc_click(SDL_BUTTON_LEFT,118,334);
        arc_click(SDL_BUTTON_LEFT,118,355);
        CHECK(care_last-care_cursor==2);
        arc_click(SDL_BUTTON_LEFT,213,354);
        CHECK(!memcmp(&shown,&care_plan,sizeof shown));
        arc_key(SDLK_9);CHECK(!care_plan.local && clinic_cost(PLAN_OP)==900);
        arc_key(SDLK_8);arc_key(SDLK_2);arc_key(SDLK_9);
        CHECK(care_cursor==care_last && care_plan.local==1 && care_plan.physio==2);
        arc_key(SDLK_KP_3);
        CHECK(!memcmp(&shown,&care_plan,sizeof shown) && !memcmp(bio,&intact,sizeof intact) &&
              ingame.Credits==2400 && ingame.Expenditure==physio_spent && wounds[id]==2);
        arc_key(SDLK_KP_7);CHECK(!care_plan.forecast);
        arc_key(SDLK_7);CHECK(care_plan.forecast);
        arc_click(SDL_BUTTON_LEFT,473,66);CHECK(!care_plan.forecast);
        arc_key(SDLK_7);
        arc_key(SDLK_8);ingame.Credits=1499;arc_key(SDLK_9);arc_key(SDLK_KP_ENTER);
        CHECK(clinic_confirm==PLAN_OP && care_budget()==1499 && care_best(0).gain==6);
        ingame.Credits=2400;arc_key(SDLK_KP_ENTER);
        CHECK(!clinic_confirm && ingame.Credits==900 && ingame.Expenditure==physio_spent+1500);
        CHECK(bio->trauma[0]==2 && wounds[id]==1);
        *bio=intact;wounds[id]=2;ingame.Expenditure=physio_spent;ingame.Credits=2400;
        arc_key(SDLK_p);CHECK(!care_plan.ceiling && !care_plan.forecast);
        arc_key(SDLK_8);arc_key(SDLK_9);
        CHECK(!care_cursor && !care_last && !clinic_cost(PLAN_OP));
        for(int i=0;i<21;i++)arc_key(SDLK_1);
        CHECK(care_cursor==16 && care_last==16);
        for(int i=20;i>=5;i--){
            arc_key(SDLK_8);CHECK(care_plan.local==i%4);
        }
        arc_key(SDLK_8);CHECK(!care_cursor && care_plan.local==1);
        for(int i=6;i<=21;i++){
            arc_key(SDLK_9);CHECK(care_plan.local==i%4);
        }
        arc_key(SDLK_9);CHECK(care_cursor==16 && care_plan.local==1);
        arc_key(SDLK_p);arc_key(SDLK_p);
        CHECK(!care_cursor && !care_last && !clinic_cost(PLAN_OP));
        fprintf(stderr,"GL care plan history=16 undo, redo, branch, limit, forecast and payment checked\n");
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
        bio->trauma[clinic_zone]=2;arc_key(SDLK_4);arc_key(SDLK_7);arc_key(SDLK_8);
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
        arc_key(SDLK_p);arc_key(SDLK_8);arc_key(SDLK_9);
        CHECK(!care_cursor && !care_last && !clinic_cost(PLAN_OP));
        arc_key(SDLK_p);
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
        // The squad estimate counts physio once per patient, even with
        // multiple injuries. Check every possible five-zone diagnosis.
        {
            Anatomy bodies[4];int rest[4],estimates=0,projections=0;
            CHECK(cryo_agents.NumAgents==4);
            for(int i=0;i<4;i++){
                bodies[i]=*body_of(i);rest[i]=wounds[staff_id(i)];
                memset(body_of(i)->trauma,0,5);wounds[staff_id(i)]=0;
            }
            for(int w=0;w<3;w++)for(int mask=0;mask<1024;mask++){
                wounds[id]=w;
                int expected_cost=900*w;
                for(int z=0;z<5;z++){
                    int g=(mask>>(2*z))&3;
                    bio->trauma[z]=g;expected_cost+=600*g;
                }
                CHECK(team_care_cost(0)==expected_cost);estimates++;
                for(int care=1;care<=2;care++){
                    int grades=0,remaining=w>care?w-care:0;
                    for(int z=0;z<5;z++){
                        int severity=(mask>>(2*z))&3;
                        if(severity>care)grades+=severity-care;
                    }
                    CareRemainder q=team_care_estimate(0,care);
                    CHECK(q.grade==grades && q.left==remaining && q.cost==600*grades+900*remaining);
                    projections++;
                }
            }
            *bio=intact;wounds[id]=2;
            body_of(1)->trauma[1]=body_of(1)->trauma[3]=3;
            wounds[staff_id(2)]=1;
            ingame.Credits=4500;
            CHECK(team_care_cost(0)==4800 && team_care_cost(1)==3600 &&
                  team_care_cost(2)==900 && !team_care_cost(3));
            clinic_select();arc_click(SDL_BUTTON_LEFT,382,47);
            CHECK(clinic_board);
            arc_frame();draw_clinic();
            draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
            CHECK(draft && SDL_SaveBMP(draft,"triage.bmp")==0);
            SDL_FreeSurface(draft);
            {
                // Rank every affordable option independently across four
                // patients, including an Infiltrator and equal choices.
                Career prior=*member(0);
                int comparisons=0,offers=0,limits=0,penalties=0,waiting=0,shared=0;
                body_of(3)->trauma[0]=1;body_of(3)->trauma[1]=3;
                for(int veteran=0;veteran<2;veteran++)for(int w=0;w<3;w++){
                    member(0)->role=2;member(0)->xp=veteran?levels[3]:0;
                    wounds[staff_id(3)]=w;
                    int useful[13]={0};
                    for(int step=0;step<=24;step++)for(int damage=0;damage<=1;damage++){
                        int budget=(step+1)/2*300-step%2;
                        ingame.Credits=budget;
                        int best=0,who=-1,local=0,physio=0;
                        for(int a=0;a<4;a++){
                            int score_for_slot=0,price_for_slot=0;
                            int max=body_of(a)->trauma[damage?MODGRP_ARMS:MODGRP_LEGS];
                            for(int l=0;l<=max;l++)for(int f=0;f<=wounds[staff_id(a)];f++){
                                int price=600*l+900*f;
                                if(price>budget)continue;
                                int gain=2*l+(damage?0:f*(!a && veteran?3:6));
                                int score=gain*10000-2*price+l;
                                if(score>best){best=score;who=a;local=l;physio=f;}
                                if(score>score_for_slot){score_for_slot=score;price_for_slot=price;}
                            }
                            if(price_for_slot)useful[price_for_slot/300]=1;
                            TeamGoal offer=team_offer(damage,a);
                            CareChoice c=offer.choice;
                            TeamPenalty loss=team_penalty(a,damage,c);
                            int sessions=damage?0:wounds[staff_id(a)];
                            int rate=!a && veteran?3:6;
                            CHECK(loss.before==max*2+sessions*rate &&
                                  loss.after==(max-c.local)*2+(sessions-c.physio)*rate &&
                                  loss.minimum==(max?600:sessions?900:0) &&
                                  !!c.gain==(loss.minimum>0 && budget>=loss.minimum));
                            penalties++;
                            CHECK(offer.agent==(score_for_slot?a:-1) && c.cost==600*c.local+900*c.physio &&
                                  c.cost<=budget && c.gain*10000-2*c.cost+c.local==score_for_slot);
                            offers++;
                        }
                        TeamGoal g=team_goal(damage);
                        CHECK(g.agent==who && g.choice.local==local && g.choice.physio==physio &&
                              g.choice.gain*10000-2*g.choice.cost+g.choice.local==best);
                        comparisons++;
                        // Independently rank complete treatments by price,
                        // then gain, local grades and first roster slot.
                        arc_key(SDLK_8);arc_key(SDLK_9);
                        int rank=0,slot=-1;
                        int expected[3]={0};
                        for(int a=0;a<4;a++){
                            int grade=body_of(a)->trauma[damage?MODGRP_ARMS:MODGRP_LEGS];
                            int sessions=damage?0:wounds[staff_id(a)];
                            int price=600*grade+900*sessions;
                            for(int j=0;j<3;j++)
                                expected[j]+=600*SDL_max(grade-j,0)+900*SDL_max(sessions-j,0);
                            int gain=2*grade+sessions*(!a && veteran?3:6);
                            if(!step)for(int rest=0;rest<=2;rest++){
                                CareRemainder after=team_after_rest(a,damage,rest);
                                int g=grade>rest?grade-rest:0,f=sessions>rest?sessions-rest:0;
                                CHECK(after.grade==g && after.left==f && after.cost==600*g+900*f);
                                waiting++;
                            }
                            int valid=price && price<=budget;
                            TeamGoal option=team_offer(damage,a);
                            CHECK(valid?(option.agent==a && option.choice.cost==price &&
                                  option.choice.local==grade && option.choice.physio==sessions &&
                                  option.choice.gain==gain):option.agent<0);
                            int value=price*1000-gain*10-grade;
                            if(valid && (slot<0 || value<rank)){rank=value;slot=a;}
                        }
                        TeamWait costs=team_wait_prices();
                        for(int j=0;j<3;j++){
                            CHECK(costs.total[damage][j]==expected[j] && costs.budget==budget);
                            shared++;
                        }
                        CHECK(team_goal(damage).agent==slot);
                        arc_key(SDLK_8);
                    }
                    // Compare both directions against every winning price
                    // from the independent per-slot enumeration above.
                    arc_key(SDLK_8);
                    for(int step=0;step<=24;step++)for(int cap=0;cap<=12;cap++){
                        int funds=(step+1)/2*300-step%2;
                        ingame.Credits=funds;team_limit=cap*300;
                        int limit=cap && cap*300<funds?cap*300:funds;
                        int i=limit/300;
                        while(i && !useful[i])i--;
                        if(i)i--;
                        while(i && !useful[i])i--;
                        int j=limit/300+1;
                        while(j<=12 && !useful[j])j++;
                        CHECK(team_budget()==limit && team_limit_step(-1)==(i?i*300:team_limit) &&
                              team_limit_step(1)==(j*300<funds?j*300:0) && !team_limit_step(0));
                        limits++;
                    }
                    arc_key(SDLK_8);CHECK(!team_limit && team_page==TEAM_INJURIES);
                }
                *member(0)=prior;wounds[staff_id(3)]=0;
                body_of(3)->trauma[0]=body_of(3)->trauma[1]=0;
                ingame.Credits=599;arc_key(SDLK_5);arc_click(SDL_BUTTON_LEFT,260,305);
                CHECK(clinic_board && team_goal(0).agent<0 && team_goal(1).agent<0);
                ingame.Credits=4500;
                arc_click(SDL_BUTTON_RIGHT,16,305);arc_click(SDL_BUTTON_LEFT,15,305);
                arc_click(SDL_BUTTON_LEFT,254,305);arc_click(SDL_BUTTON_LEFT,259,305);
                arc_click(SDL_BUTTON_LEFT,498,305);arc_click(SDL_BUTTON_LEFT,260,304);
                arc_click(SDL_BUTTON_LEFT,260,326);
                CHECK(clinic_board && !clinic_confirm && team_goal(1).agent==1);
                arc_click(SDL_BUTTON_RIGHT,504,328);arc_click(SDL_BUTTON_LEFT,503,328);
                arc_click(SDL_BUTTON_LEFT,504,348);CHECK(team_page==TEAM_INJURIES);
                arc_click(SDL_BUTTON_LEFT,504,328);
                CHECK(team_page==TEAM_OPTIONS && !team_focus);
                arc_key(SDLK_9);
                CHECK(team_limit_step(-1)==1800 && team_goal(0).agent==2 && team_goal(1).agent==1);
                arc_key(SDLK_MINUS);CHECK(team_limit==1800 && team_limit_step(-1)==900);
                arc_key(SDLK_b);arc_key(SDLK_9);
                arc_click(SDL_BUTTON_RIGHT,76,266);arc_click(SDL_BUTTON_LEFT,75,266);
                arc_click(SDL_BUTTON_LEFT,106,266);arc_click(SDL_BUTTON_LEFT,76,286);
                CHECK(!team_limit);
                arc_key(SDLK_MINUS);CHECK(team_limit==3000);
                arc_key(SDLK_KP_MINUS);CHECK(team_limit==2400);
                arc_key(SDLK_EQUALS);CHECK(team_limit==3000);
                arc_key(SDLK_PLUS);CHECK(team_limit==3600);
                arc_click(SDL_BUTTON_LEFT,245,285);CHECK(!team_limit);
                arc_key(SDLK_RIGHT);arc_key(SDLK_1);arc_key(SDLK_RETURN);
                arc_click(SDL_BUTTON_LEFT,16,104);arc_click(SDL_BUTTON_LEFT,382,104);
                arc_click(SDL_BUTTON_RIGHT,146,104);arc_click(SDL_BUTTON_LEFT,146,140);
                CHECK(team_focus && clinic_board && !clinic_confirm && !arc_agent);
                arc_key(SDLK_LEFT);arc_key(SDLK_2);arc_key(SDLK_KP_4);
                ingame.Credits=899;arc_click(SDL_BUTTON_LEFT,146,184);
                CHECK(clinic_board && !clinic_confirm && !team_focus);
                ingame.Credits=4500;
                for(int n=0;n<6;n++)arc_key(SDLK_MINUS);
                CHECK(team_limit==900);
                arc_key(SDLK_9);
                arc_click(SDL_BUTTON_LEFT,381,219);
                CHECK(!clinic_board && arc_agent==2 && !clinic_zone && care_plan.physio==1 &&
                      !care_plan.local && clinic_cost(PLAN_OP)==900 && ingame.Credits==4500 &&
                      care_plan.ceiling==900);
                arc_key(SDLK_8);CHECK(care_plan.ceiling==900 && !clinic_cost(PLAN_OP));
                arc_key(SDLK_b);CHECK(!care_plan.ceiling);
                arc_key(SDLK_d);arc_key(SDLK_8);arc_key(SDLK_7);CHECK(team_page==TEAM_RECOVERY);
                arc_key(SDLK_KP_8);CHECK(team_page==TEAM_OPTIONS && !team_focus);
                arc_click(SDL_BUTTON_LEFT,623,347);CHECK(team_page==TEAM_INJURIES);
                arc_key(SDLK_KP_5);
                CHECK(!clinic_board && !arc_agent && !clinic_zone && care_cursor==1 &&
                      clinic_cost(PLAN_OP)==3600 && care_quote(PLAN_OP).stride==18);
                arc_key(SDLK_8);CHECK(!clinic_cost(PLAN_OP));
                arc_key(SDLK_9);
                for(int n=0;n<7;n++)arc_key(SDLK_5);
                CHECK(care_plan.ceiling==1500);
                arc_key(SDLK_d);arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-priorita.bmp")==0);
                SDL_FreeSurface(draft);
                CHECK(team_goal(0).choice.gain==8 && team_goal(1).choice.gain==4);
                CarePlan original=care_plan;
                int cursor=care_cursor;
                arc_key(SDLK_8);arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-confronto.bmp")==0);
                SDL_FreeSurface(draft);
                arc_click(SDL_BUTTON_RIGHT,16,328);CHECK(!team_zero);
                arc_key(SDLK_KP_9);
                CHECK(team_zero && team_goal(0).agent==2 && team_goal(1).agent<0 && !team_limit_step(-1));
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-zero.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_1);arc_key(SDLK_6);arc_click(SDL_BUTTON_LEFT,146,104);
                CHECK(clinic_board && !memcmp(&care_plan,&original,sizeof original) &&
                      care_cursor==cursor && ingame.Credits==4500);
                arc_click(SDL_BUTTON_RIGHT,402,328);arc_click(SDL_BUTTON_LEFT,496,347);
                CHECK(!team_wait);
                arc_key(SDLK_RIGHT);arc_key(SDLK_v);
                CHECK(team_wait && team_goal(0).agent<0 && team_goal(1).agent<0);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-attesa.bmp")==0);
                SDL_FreeSurface(draft);
                CHECK(team_wait_prices().budget==1500);
                arc_key(SDLK_z);arc_key(SDLK_y);arc_key(SDLK_0);
                arc_click(SDL_BUTTON_LEFT,350,50);arc_click(SDL_BUTTON_LEFT,515,72);
                CHECK(!team_cursor && !team_last && !team_excluded);
                // Force the rolling window to discard older edits, then
                // traverse both ends using a separate sequence of masks.
                unsigned masks[42]={0};
                for(int n=1;n<=41;n++){
                    int slot=(n*3)%4;
                    masks[n]=masks[n-1]^(1u<<slot);
                    arc_key(SDLK_KP_1+slot);
                    CHECK(team_excluded==masks[n] && team_cursor==SDL_min(n,16) && team_last==team_cursor);
                }
                for(int n=40;n>=25;n--){
                    arc_key(SDLK_z);CHECK(team_excluded==masks[n] && team_cursor==n-25 && team_last==16);
                }
                arc_key(SDLK_z);CHECK(team_excluded==masks[25] && !team_cursor);
                for(int n=26;n<=41;n++){
                    arc_key(SDLK_y);CHECK(team_excluded==masks[n] && team_cursor==n-25 && team_last==16);
                }
                arc_key(SDLK_y);CHECK(team_excluded==masks[41] && team_cursor==16);
                arc_key(SDLK_0);CHECK(!team_excluded && team_last==16);
                // Every subset, via top row, keypad and the two edges of
                // each name. Patient quotes must not change with the sum.
                TeamWait all=team_wait_prices();
                int groups=0,combined=0;
                CHECK(!team_excluded && all.occupied==4 && all.included==4);
                for(int input=0;input<3;input++)for(int mask=0;mask<16;mask++){
                    if(input==2)arc_click(SDL_BUTTON_LEFT,393,347);
                    else arc_key(input?SDLK_KP_0:SDLK_0);
                    CHECK(!team_excluded);
                    int count=4;
                    for(int a=0;a<4;a++)if(mask&(1<<a)){
                        if(input==2)arc_click(SDL_BUTTON_LEFT,a%2?139:16,104+40*a+(a%2?35:0));
                        else arc_key((input?SDLK_KP_1:SDLK_1)+a);
                        count--;
                    }
                    TeamWait group=team_wait_prices();
                    CHECK(team_excluded==(unsigned)mask && group.included==count && group.occupied==4 &&
                          group.budget==1500 && !memcmp(group.price,all.price,sizeof group.price));
                    for(int i=0;i<2;i++)for(int j=0;j<3;j++){
                        int price=all.total[i][j];
                        for(int a=0;a<4;a++)if(mask&(1<<a))price-=all.price[a][i][j];
                        CHECK(group.total[i][j]==price);
                        groups++;
                    }
                    // Sum raw injuries independently of the two quote
                    // columns. Count physiotherapy once per patient.
                    for(int rest=0;rest<3;rest++){
                        int price=0;
                        for(int a=0;a<4;a++)if(!(mask&(1<<a))){
                            Anatomy *p=body_of(a);
                            price+=600*SDL_max(0,p->trauma[MODGRP_LEGS]-rest);
                            price+=600*SDL_max(0,p->trauma[MODGRP_ARMS]-rest);
                            price+=900*SDL_max(0,(int)wounds[staff_id(a)]-rest);
                        }
                        const long limits[]={0,600,1500,4500,price,2147483647L};
                        for(unsigned k=0;k<SDL_arraysize(limits);k++){
                            group.budget=limits[k];
                            TeamBill bill=team_wait_both(&group,rest);
                            CHECK(bill.cost==price && bill.balance==limits[k]-price);
                            combined++;
                        }
                    }
                }
                arc_click(SDL_BUTTON_LEFT,306,328);
                arc_click(SDL_BUTTON_RIGHT,16,104);arc_click(SDL_BUTTON_LEFT,140,104);
                arc_click(SDL_BUTTON_LEFT,16,140);arc_click(SDL_BUTTON_LEFT,146,104);
                CHECK(!team_excluded);
                // Reopen the comparison to start a fresh, reproducible
                // history with the same objective and offer column.
                arc_key(SDLK_8);arc_key(SDLK_8);arc_key(SDLK_9);arc_key(SDLK_RIGHT);arc_key(SDLK_v);
                CHECK(!team_cursor && !team_last && team_wait && team_focus && team_zero);
                arc_key(SDLK_KP_1);arc_click(SDL_BUTTON_LEFT,16,224);
                CHECK(team_excluded==9 && !arc_agent && team_wait && team_focus && team_zero);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-gruppo.bmp")==0);
                SDL_FreeSurface(draft);
                // 02 and 03 cost 2700 together. Only 03 fits today. Do
                // not bring the healthy but deliberately excluded 04 back.
                arc_click(SDL_BUTTON_RIGHT,16,328);arc_click(SDL_BUTTON_LEFT,15,328);
                arc_click(SDL_BUTTON_LEFT,152,347);arc_click(SDL_BUTTON_LEFT,151,348);
                CHECK(team_excluded==9);
                arc_key(SDLK_g);CHECK(team_excluded==11 && team_wait_prices().included==1);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-ridotto.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_g);CHECK(team_excluded==11 && team_cursor==3 && team_last==3);
                arc_click(SDL_BUTTON_RIGHT,350,50);arc_click(SDL_BUTTON_LEFT,349,50);
                arc_click(SDL_BUTTON_LEFT,430,72);arc_click(SDL_BUTTON_LEFT,252,50);
                arc_click(SDL_BUTTON_LEFT,350,73);arc_click(SDL_BUTTON_LEFT,435,50);
                CHECK(team_wait && team_cursor==3 && team_excluded==11);
                arc_key(SDLK_RIGHT);arc_click(SDL_BUTTON_LEFT,350,50);
                CHECK(team_excluded==9 && team_cursor==2 && team_last==3 && team_fit_rest==1);
                TeamWait restored=team_wait_prices();
                CHECK(team_wait_both(&restored,1).cost==1200 && team_wait_both(&restored,1).balance==300);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-annulla.bmp")==0);
                SDL_FreeSurface(draft);
                // A no-op trim and a round trip through offers must
                // leave redo available, even after changing the goal.
                arc_key(SDLK_g);arc_key(SDLK_UP);arc_key(SDLK_v);
                arc_key(SDLK_z);arc_key(SDLK_y);
                CHECK(!team_wait && team_cursor==2 && team_last==3 && team_excluded==9);
                arc_key(SDLK_v);arc_click(SDL_BUTTON_LEFT,515,72);
                CHECK(team_excluded==11 && team_fit_rest==1 && team_fit_target==FIT_STRIDE);
                arc_click(SDL_BUTTON_LEFT,429,72);CHECK(team_excluded==9);
                arc_click(SDL_BUTTON_LEFT,436,50);CHECK(team_excluded==11);
                // Change only the spending limit in the offers view.
                // Restoring 02 and 03 now leaves a shortfall of 300.
                arc_key(SDLK_v);arc_key(SDLK_9);arc_key(SDLK_MINUS);arc_key(SDLK_MINUS);
                arc_key(SDLK_v);arc_key(SDLK_z);
                restored=team_wait_prices();
                CHECK(team_fit_rest==1 && team_fit_target==FIT_STRIDE && team_excluded==9 &&
                      restored.budget==900 && team_wait_both(&restored,1).balance==-300);
                arc_key(SDLK_y);arc_key(SDLK_v);arc_key(SDLK_b);arc_key(SDLK_9);arc_key(SDLK_v);
                CHECK(team_excluded==11 && !team_limit && team_zero && team_wait);
                arc_key(SDLK_DOWN);arc_key(SDLK_LEFT);
                arc_key(SDLK_m);CHECK(team_excluded==3);
                arc_key(SDLK_z);CHECK(team_excluded==11);
                arc_key(SDLK_y);CHECK(team_excluded==3);
                arc_key(SDLK_0);arc_key(SDLK_0);arc_key(SDLK_z);
                CHECK(team_excluded==3 && team_cursor==4 && team_last==5);
                arc_key(SDLK_z);arc_key(SDLK_3);arc_key(SDLK_y);
                CHECK(team_excluded==15 && team_cursor==4 && team_last==4);
                arc_key(SDLK_z);
                CHECK(team_excluded==11 && !memcmp(&care_plan,&original,sizeof original) &&
                      care_cursor==cursor && ingame.Credits==4500 && ingame.Expenditure==physio_spent);
                fprintf(stderr,"GL care plan group history=16 edits=41 undo, redo, branch, mouse, goals and draft isolation checked\n");
                arc_key(SDLK_3);arc_key(SDLK_g);CHECK(team_excluded==15);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-vuoto.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_2);arc_key(SDLK_g);arc_click(SDL_BUTTON_LEFT,16,328);
                CHECK(team_excluded==13);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-incapiente.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_3);arc_key(SDLK_RIGHT);arc_key(SDLK_g);
                CHECK(team_fit_rest==1 && team_excluded==9);
                arc_key(SDLK_LEFT);arc_key(SDLK_UP);arc_key(SDLK_g);
                CHECK(team_fit_target==FIT_STRIDE && team_excluded==9);
                arc_key(SDLK_UP);arc_click(SDL_BUTTON_LEFT,151,347);
                CHECK(team_fit_target==FIT_DAMAGE && team_excluded==11);
                arc_key(SDLK_UP);arc_key(SDLK_2);arc_click(SDL_BUTTON_LEFT,16,328);
                CHECK(team_fit_target==FIT_BOTH && team_excluded==11);
                arc_key(SDLK_m);CHECK(team_excluded==3);
                arc_key(SDLK_4);arc_key(SDLK_2);
                CHECK(team_excluded==9 && !arc_agent && team_focus && team_zero &&
                      !memcmp(&care_plan,&original,sizeof original) && care_cursor==cursor &&
                      ingame.Credits==4500 && ingame.Expenditure==physio_spent);
                arc_key(SDLK_v);CHECK(!team_wait && team_goal(0).agent==2);
                arc_key(SDLK_v);CHECK(team_excluded==9 && team_wait_prices().total[0][0]==900);
                arc_click(SDL_BUTTON_LEFT,16,104);arc_key(SDLK_4);CHECK(!team_excluded);
                fprintf(stderr,"GL care plan groups=%d totals, 16 subsets, three inputs, all quotes unchanged\n",groups);
                fprintf(stderr,"GL care plan combined=%d bills, one shared budget, exact fits and maximum credits checked\n",combined);
                // Compare the greedy picker to every subset. Rank first
                // by agent count, then price, then lower roster numbers.
                int fits=0,singles=0;
                for(int sample=0;sample<625;sample++){
                    const int prices[]={-1,0,600,900,1500};
                    const long caps[]={0,599,600,899,900,1499,1500,2100,2147483647L};
                    TeamWait q={0};
                    int due[4],digits=sample;
                    for(int a=0;a<4;a++){
                        due[a]=prices[digits%5];digits/=5;
                        if(due[a]<0)continue;
                        q.roster|=1u<<a;
                        q.price[a][0][0]=due[a]%900==0?due[a]:due[a]-600;
                        q.price[a][1][0]=due[a]-q.price[a][0][0];
                    }
                    for(int t=0;t<FIT_TARGETS;t++)for(unsigned k=0;k<SDL_arraysize(caps);k++){
                        q.budget=caps[k];
                        int size=-1,cost=0,rank=0;
                        unsigned chosen=0;
                        for(unsigned m=0;m<16;m++)if(!(m&~q.roster)){
                            int n=0,price=0,priority=0;
                            for(int a=0;a<4;a++)if(m&(1u<<a)){
                                n++;priority+=8>>a;
                                price+=t==FIT_BOTH?due[a]:q.price[a][t-1][0];
                            }
                            if(price>q.budget || n<size)continue;
                            if(n==size && (price>cost || (price==cost && priority<=rank)))continue;
                            size=n;cost=price;rank=priority;chosen=m;
                        }
                        TeamFit pick=team_affordable(&q,0,t,0);
                        CHECK(pick.count==size && pick.excluded==(q.roster^chosen));
                        if(t==FIT_BOTH)fits++;else singles++;
                    }
                }
                arc_click(SDL_BUTTON_RIGHT,162,328);arc_click(SDL_BUTTON_LEFT,298,347);
                arc_click(SDL_BUTTON_LEFT,161,328);CHECK(!team_excluded);
                arc_key(SDLK_3);arc_key(SDLK_m);
                CHECK(team_excluded==3 && team_wait_prices().included==2);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-massimo.bmp")==0);
                SDL_FreeSurface(draft);
                // Cumulative prices in ascending order, including free patients.
                const long budgets[]={0,599,600,899,900,1199,1200,1499,1500,2699,2700,3299,3300,6299,6300};
                int scenarios=0,trims=0;
                for(unsigned k=0;k<SDL_arraysize(budgets);k++){
                    long cap=budgets[k];
                    TeamWait sample=all;
                    sample.budget=cap;
                    const unsigned skip[]={cap<900?7:cap<2700?3:cap<6300?1:0,
                        cap<1200?3:cap<3300?1:0,cap<600?3:cap<1200?2:0};
                    for(int j=0;j<3;j++){
                        TeamFit pick=team_affordable(&sample,j,FIT_BOTH,0);
                        CHECK(pick.excluded==skip[j] && pick.count==(skip[j]==7?1:skip[j]==3?2:skip[j]?3:4));
                        scenarios++;
                        for(int t=0;t<FIT_TARGETS;t++)for(unsigned omit=0;omit<16;omit++){
                            int best=-1,cheapest=0,rank=0;
                            unsigned chosen=0;
                            for(unsigned m=0;m<16;m++)if(!(m&omit)){
                                int n=0,cost=0,priority=0;
                                for(int a=0;a<4;a++)if(m&(1u<<a)){
                                    int walk=sample.price[a][0][j],hit=sample.price[a][1][j];
                                    cost+=t==FIT_BOTH?walk+hit:t==FIT_STRIDE?walk:hit;
                                    priority+=8>>a;n++;
                                }
                                if(cost>cap || n<best)continue;
                                if(n==best && (cost>cheapest || (cost==cheapest && priority<=rank)))continue;
                                best=n;cheapest=cost;rank=priority;chosen=m;
                            }
                            TeamFit subset=team_affordable(&sample,j,t,omit);
                            CHECK(subset.count==best && subset.excluded==(15u^chosen));
                            trims++;
                        }
                    }
                }
                CHECK(!team_fit_rest && team_excluded==3);
                arc_key(SDLK_RIGHT);CHECK(team_fit_rest==1 && team_excluded==3);
                arc_key(SDLK_m);CHECK(team_excluded==1 && team_wait_prices().included==3);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-vittoria-max.bmp")==0);
                SDL_FreeSurface(draft);
                arc_click(SDL_BUTTON_RIGHT,468,310);arc_click(SDL_BUTTON_LEFT,467,310);
                CHECK(team_fit_rest==1 && team_excluded==1);
                arc_click(SDL_BUTTON_LEFT,468,310);CHECK(team_fit_rest==2 && team_excluded==1);
                arc_key(SDLK_v);arc_key(SDLK_v);CHECK(team_wait && team_fit_rest==2 && team_excluded==1);
                arc_click(SDL_BUTTON_LEFT,162,328);CHECK(!team_excluded && team_wait_prices().included==4);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-supporto-max.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_RIGHT);CHECK(!team_fit_rest);
                arc_key(SDLK_LEFT);CHECK(team_fit_rest==2);
                arc_click(SDL_BUTTON_LEFT,301,323);CHECK(!team_fit_rest && !team_excluded);
                fprintf(stderr,"GL care plan scenarios=%d budgets, preview, wrap, retention and selection checked\n",scenarios);
                fprintf(stderr,"GL care plan trim=%d groups and caps, three goals, three scenarios, mouse and keyboard checked\n",trims);
                // Choosing a target only previews the group. M starts from
                // all occupied slots even if a different filter was active.
                CHECK(team_fit_target==FIT_BOTH && !team_excluded);
                arc_key(SDLK_UP);CHECK(team_fit_target==FIT_STRIDE && !team_excluded);
                arc_key(SDLK_m);CHECK(team_excluded==1 && team_wait_prices().total[0][0]==900);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-passo-max.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_v);arc_key(SDLK_v);
                CHECK(team_fit_target==FIT_STRIDE && !team_fit_rest && team_excluded==1);
                arc_key(SDLK_UP);CHECK(team_fit_target==FIT_DAMAGE && team_excluded==1);
                arc_click(SDL_BUTTON_LEFT,297,347);CHECK(team_excluded==2 && !team_wait_prices().total[1][0]);
                arc_key(SDLK_RIGHT);CHECK(team_fit_rest==1 && team_fit_target==FIT_DAMAGE && team_excluded==2);
                arc_key(SDLK_m);CHECK(!team_excluded && team_wait_prices().total[1][1]==1200);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-danno-max.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_UP);CHECK(team_fit_target==FIT_BOTH);
                arc_key(SDLK_DOWN);CHECK(team_fit_target==FIT_DAMAGE);
                arc_key(SDLK_DOWN);CHECK(team_fit_target==FIT_STRIDE);
                arc_key(SDLK_DOWN);CHECK(team_fit_target==FIT_BOTH);
                arc_click(SDL_BUTTON_RIGHT,150,264);arc_click(SDL_BUTTON_LEFT,149,264);
                arc_click(SDL_BUTTON_LEFT,378,292);arc_click(SDL_BUTTON_LEFT,392,293);
                CHECK(team_fit_target==FIT_BOTH && team_fit_rest==1);
                const unsigned expected_masks[2][3]={{1,1,0},{2,0,0}};
                for(int i=0;i<2;i++)for(int j=0;j<3;j++){
                    int x=150+242*i+76*j;
                    arc_key(SDLK_0);arc_key(SDLK_4);
                    arc_click(SDL_BUTTON_LEFT,x,264);
                    CHECK(team_fit_rest==j && team_fit_target==FIT_STRIDE+i && team_excluded==8);
                    arc_key(SDLK_m);CHECK(team_excluded==expected_masks[i][j]);
                    arc_click(SDL_BUTTON_LEFT,146,310);
                    CHECK(team_fit_target==FIT_BOTH && !team_fit_rest);
                    arc_click(SDL_BUTTON_LEFT,x+75,292);
                    CHECK(team_fit_target==FIT_STRIDE+i && team_fit_rest==j && team_excluded==expected_masks[i][j]);
                }
                arc_click(SDL_BUTTON_LEFT,301,323);
                CHECK(!team_fit_rest && team_fit_target==FIT_BOTH && !team_excluded &&
                      ingame.Credits==4500 && !memcmp(&care_plan,&original,sizeof original) && care_cursor==cursor);
                fprintf(stderr,"GL care plan single=%d budgets, stride and damage, six tiles, preview and retention checked\n",singles);
                arc_key(SDLK_0);arc_click(SDL_BUTTON_LEFT,162,328);CHECK(team_excluded==3);
                arc_key(SDLK_0);arc_click(SDL_BUTTON_LEFT,297,347);CHECK(team_excluded==3);
                arc_key(SDLK_1);arc_key(SDLK_v);arc_key(SDLK_m);
                CHECK(!team_wait && team_excluded==2 && !arc_agent && team_focus && team_zero &&
                      !memcmp(&care_plan,&original,sizeof original) && care_cursor==cursor);
                arc_key(SDLK_v);arc_key(SDLK_0);
                fprintf(stderr,"GL care plan fit=%d rosters and caps, free slots, ties, mouse and keyboard checked\n",fits);
                arc_key(SDLK_3);arc_key(SDLK_5);arc_key(SDLK_LEFT);arc_key(SDLK_RIGHT);arc_key(SDLK_9);arc_key(SDLK_RETURN);
                arc_click(SDL_BUTTON_LEFT,146,184);arc_click(SDL_BUTTON_LEFT,16,305);
                arc_click(SDL_BUTTON_LEFT,152,328);arc_click(SDL_BUTTON_LEFT,76,266);
                CHECK(team_wait && team_excluded==4 && team_focus && team_zero && !team_limit && clinic_board &&
                      !memcmp(&care_plan,&original,sizeof original) && care_cursor==cursor &&
                      ingame.Credits==4500 && ingame.Expenditure==physio_spent);
                arc_click(SDL_BUTTON_LEFT,495,347);CHECK(!team_wait && team_focus && team_zero);
                arc_key(SDLK_LEFT);
                arc_click(SDL_BUTTON_LEFT,147,347);CHECK(!team_zero);
                arc_key(SDLK_PLUS);CHECK(!team_limit && team_ceiling()==1500);
                arc_click(SDL_BUTTON_LEFT,76,266);CHECK(team_limit==1200);
                arc_key(SDLK_MINUS);CHECK(team_limit==900 && team_goal(0).choice.gain==6 &&
                      team_goal(1).choice.gain==2 && care_plan.ceiling==1500);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-riserva.bmp")==0);
                SDL_FreeSurface(draft);
                arc_click(SDL_BUTTON_LEFT,402,328);arc_key(SDLK_b);arc_key(SDLK_PLUS);
                arc_key(SDLK_MINUS);arc_key(SDLK_1);arc_key(SDLK_6);arc_key(SDLK_KP_ENTER);
                CHECK(team_wait && team_excluded==5 && team_limit==900 && clinic_board && !team_zero);
                arc_key(SDLK_0);CHECK(!team_excluded);
                arc_key(SDLK_v);CHECK(!team_wait && team_limit==900 && team_goal(0).choice.cost==900);
                arc_key(SDLK_MINUS);arc_key(SDLK_MINUS);CHECK(team_limit==600);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-soglia.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_v);
                CHECK(team_wait && team_wait_prices().budget==600);
                arc_frame();draw_clinic();
                draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
                CHECK(draft && SDL_SaveBMP(draft,"triage-saldo.bmp")==0);
                SDL_FreeSurface(draft);
                arc_key(SDLK_m);CHECK(team_excluded==7 && team_wait_prices().included==1);
                arc_key(SDLK_0);
                arc_click(SDL_BUTTON_LEFT,154,281);arc_key(SDLK_RETURN);arc_key(SDLK_v);
                CHECK(!team_wait && team_limit==600 && care_plan.ceiling==1500 &&
                      ingame.Credits==4500 && ingame.Expenditure==physio_spent);
                arc_key(SDLK_LEFT);arc_key(SDLK_3);
                arc_click(SDL_BUTTON_LEFT,158,198);arc_click(SDL_BUTTON_LEFT,400,198);
                CHECK(clinic_board && team_page==TEAM_OPTIONS && team_limit==600 &&
                      !memcmp(&care_plan,&original,sizeof original) && care_cursor==cursor &&
                      ingame.Credits==4500 && ingame.Expenditure==physio_spent);
                arc_click(SDL_BUTTON_LEFT,139,285);CHECK(team_limit==900);
                arc_key(SDLK_KP_PLUS);CHECK(team_limit==1200);
                arc_key(SDLK_b);CHECK(!team_limit && team_ceiling()==1500);
                arc_key(SDLK_MINUS);arc_key(SDLK_v);arc_key(SDLK_7);arc_key(SDLK_MINUS);
                CHECK(!team_limit && !team_wait && team_page==TEAM_RECOVERY);
                arc_key(SDLK_8);arc_key(SDLK_MINUS);
                arc_key(SDLK_RETURN);arc_key(SDLK_KP_ENTER);arc_key(SDLK_d);
                CHECK(!clinic_board && !memcmp(&care_plan,&original,sizeof original) &&
                      care_cursor==cursor && ingame.Credits==4500);
                arc_key(SDLK_d);arc_key(SDLK_8);arc_key(SDLK_MINUS);arc_key(SDLK_5);
                CHECK(!clinic_board && care_plan.ceiling==1200 && clinic_cost(PLAN_OP)==900);
                arc_key(SDLK_8);CHECK(!memcmp(&care_plan,&original,sizeof original));
                arc_key(SDLK_d);arc_key(SDLK_MINUS);CHECK(!team_limit);
                arc_click(SDL_BUTTON_LEFT,16,305);
                CHECK(!clinic_board && clinic_cost(PLAN_OP)==1500 && care_plan.ceiling==1500);
                arc_key(SDLK_8);CHECK(clinic_cost(PLAN_OP)==3600 && care_plan.ceiling==1500);
                arc_key(SDLK_d);arc_key(SDLK_KP_8);arc_key(SDLK_RIGHT);arc_key(SDLK_KP_2);
                CHECK(arc_agent==1 && clinic_zone==MODGRP_ARMS && care_plan.ceiling==1500 &&
                      care_cursor==1 && clinic_cost(PLAN_OP)==1200 && ingame.Credits==4500);
                arc_key(SDLK_8);CHECK(!clinic_cost(PLAN_OP) && care_plan.ceiling==1500);
                arc_key(SDLK_d);arc_key(SDLK_8);arc_click(SDL_BUTTON_LEFT,388,144);
                CHECK(!clinic_board && clinic_cost(PLAN_OP)==1200 && ingame.Credits==4500);
                arc_key(SDLK_8);arc_key(SDLK_d);arc_key(SDLK_KP_6);arc_key(SDLK_RETURN);
                CHECK(!clinic_confirm && ingame.Credits==3300 && ingame.Expenditure==physio_spent+1200 &&
                      body_of(1)->trauma[1]==1 && body_of(1)->trauma[3]==3);
                body_of(1)->trauma[1]=3;ingame.Expenditure=physio_spent;ingame.Credits=4500;
                arc_key(SDLK_LEFT);clinic_zone=0;clinic_select();arc_key(SDLK_d);
                CHECK(!arc_agent && clinic_board && !clinic_confirm);
                fprintf(stderr,"GL care plan team limits=%d useful steps, reset, undo, cap transfer and input checked\n",limits);
                fprintf(stderr,"GL care plan wait=%d attribute prices, budget and read-only input checked\n",waiting);
                fprintf(stderr,"GL care plan balances=%d shared budgets for stride and damage checked\n",shared);
                fprintf(stderr,"GL care plan zero=%d complete treatment rankings, caps and blocked input checked\n",comparisons);
                fprintf(stderr,"GL care plan penalties=%d before, after, minimum, veteran and blocked input checked\n",penalties);
                fprintf(stderr,"GL care plan options=%d slots, columns, cap, draft, input and payment checked\n",offers);
                fprintf(stderr,"GL care plan team goals=%d rank, budget, cap transfer, undo, payment and ties checked\n",comparisons);
            }
            arc_click(SDL_BUTTON_RIGHT,108,50);arc_click(SDL_BUTTON_LEFT,107,50);
            arc_click(SDL_BUTTON_LEFT,288,50);arc_click(SDL_BUTTON_LEFT,108,49);
            arc_click(SDL_BUTTON_LEFT,108,73);CHECK(team_page==TEAM_INJURIES);
            arc_click(SDL_BUTTON_LEFT,108,50);CHECK(team_page==TEAM_RECOVERY);
            arc_frame();draw_clinic();
            draft=SDL_CreateRGBSurfaceWithFormatFrom(arc_buf,AW,AH,32,AW*4,SDL_PIXELFORMAT_RGBA32);
            CHECK(draft && SDL_SaveBMP(draft,"triage-vittoria.bmp")==0);
            SDL_FreeSurface(draft);
            arc_key(SDLK_5);arc_key(SDLK_6);arc_click(SDL_BUTTON_LEFT,16,305);
            CHECK(clinic_board && team_page==TEAM_RECOVERY && team_goal(0).agent<0);
            arc_key(SDLK_KP_ENTER);arc_key(SDLK_RETURN);
            arc_click(SDL_BUTTON_LEFT,146,104);arc_click(SDL_BUTTON_LEFT,332,144);
            CHECK(team_page==TEAM_RECOVERY && clinic_board && !arc_agent && !clinic_confirm);
            arc_click(SDL_BUTTON_LEFT,287,72);CHECK(team_page==TEAM_INJURIES);
            arc_key(SDLK_KP_7);CHECK(team_page==TEAM_RECOVERY);
            arc_key(SDLK_7);CHECK(team_page==TEAM_INJURIES);
            // Check the whole board against the actual victory settlement
            // including reserve patients and the veteran rank threshold.
            {
                PlayerInfo sortie={0};
                struct Thing medic={.Type=TT_PERSON,.Health=100};
                medic.U.UPerson.MaxHealth=100;sortie.MyAgent[0]=&medic;
                Career prior=*member(0);
                member(0)->role=3;
                for(int care=1;care<=2;care++){
                    member(0)->xp=levels[3]-(care==1);
                    CHECK(squad_care(&sortie)==care);
                    Anatomy patients[4];int sessions[4];unsigned hit[4];
                    CareRemainder forecast[4];
                    for(int a=0;a<4;a++){
                        patients[a]=*body_of(a);sessions[a]=wounds[staff_id(a)];
                        hit[a]=bus[a].injured;bus[a].injured=0;
                        forecast[a]=team_care_estimate(a,care);
                    }
                    TeamWait before=team_wait_prices();
                    recovery_step(&sortie);
                    TeamWait settled=team_wait_prices();
                    for(int i=0;i<2;i++)CHECK(before.total[i][care]==settled.total[i][0]);
                    TeamBill due=team_wait_both(&settled,0);
                    CHECK(due.cost==(care==1?3300:1200) && due.cost==team_wait_both(&before,care).cost);
                    int total=0;
                    for(int a=0;a<4;a++){
                        int price=team_care_cost(a);
                        CHECK(price==forecast[a].cost && wounds[staff_id(a)]==forecast[a].left);
                        total+=price;
                        *body_of(a)=patients[a];wounds[staff_id(a)]=sessions[a];bus[a].injured=hit[a];
                    }
                    CHECK(total==(care==1?5100:1800));
                }
                *member(0)=prior;
            }
            arc_key(SDLK_RETURN);arc_key(SDLK_KP_ENTER);arc_key(SDLK_RIGHT);
            arc_key(SDLK_4);arc_click(SDL_BUTTON_LEFT,16,224);
            arc_click(SDL_BUTTON_LEFT,140,104);arc_click(SDL_BUTTON_LEFT,16,140);
            arc_click(SDL_BUTTON_LEFT,204,104);arc_click(SDL_BUTTON_LEFT,208,104);
            arc_click(SDL_BUTTON_RIGHT,146,104);arc_click(SDL_BUTTON_LEFT,410,242);
            CHECK(clinic_board && !arc_agent && !clinic_confirm && ingame.Credits==4500);
            arc_click(SDL_BUTTON_LEFT,327,139);
            CHECK(!clinic_board && clinic_zone==MODGRP_CHEST && clinic_confirm==PLAN_OP &&
                  !clinic_cost(PLAN_OP) && care_plan.grade==2);
            arc_key(SDLK_1);arc_key(SDLK_5);arc_key(SDLK_7);arc_key(SDLK_d);
            CarePlan pending=care_plan;
            arc_key(SDLK_7);CHECK(team_page==TEAM_RECOVERY && care_plan.forecast);
            arc_key(SDLK_RETURN);arc_key(SDLK_8);arc_click(SDL_BUTTON_LEFT,623,72);
            CHECK(!clinic_board && !memcmp(&pending,&care_plan,sizeof pending) && care_cursor==2);
            arc_key(SDLK_d);CHECK(team_page==TEAM_INJURIES);arc_click(SDL_BUTTON_LEFT,270,104);
            CHECK(!clinic_board && care_cursor==2 && !memcmp(&pending,&care_plan,sizeof pending));
            arc_key(SDLK_d);arc_key(SDLK_7);arc_key(SDLK_KP_2);
            CHECK(!clinic_board && arc_agent==1 && clinic_zone==MODGRP_ARMS &&
                  !care_cursor && !care_plan.ceiling && !care_plan.forecast && !clinic_cost(PLAN_OP));
            arc_key(SDLK_d);arc_click(SDL_BUTTON_LEFT,332,144);
            CHECK(arc_agent==1 && clinic_zone==MODGRP_BRAIN && care_plan.grade==3);
            arc_key(SDLK_d);arc_key(SDLK_7);arc_click(SDL_BUTTON_LEFT,16,184);
            CHECK(!clinic_board && arc_agent==2 && !care_plan.grade && care_plan.left==1);
            arc_key(SDLK_d);arc_click(SDL_BUTTON_LEFT,16,104);
            CHECK(!arc_agent && clinic_zone==0 && clinic_confirm==PLAN_OP);
            arc_key(SDLK_p);arc_key(SDLK_t);CHECK(clinic_confirm==LOCAL_OP);
            arc_key(SDLK_d);CHECK(!clinic_confirm && clinic_board);
            cryo_agents.NumAgents=1;CHECK(team_goal(1).agent<0);
            arc_key(SDLK_8);arc_key(SDLK_3);arc_click(SDL_BUTTON_LEFT,388,144);
            CHECK(clinic_board && team_page==TEAM_OPTIONS && team_offer(1,1).agent<0);
            arc_key(SDLK_v);arc_key(SDLK_2);arc_click(SDL_BUTTON_LEFT,16,184);
            CHECK(!team_cursor && !team_last && !team_excluded && team_wait_prices().included==1 && team_wait_prices().occupied==1);
            arc_key(SDLK_1);arc_key(SDLK_g);CHECK(team_excluded==1 && !team_wait_prices().included);
            arc_key(SDLK_m);CHECK(!(team_excluded&~1u) && team_wait_prices().occupied==1);
            arc_key(SDLK_LEFT);arc_key(SDLK_DOWN);CHECK(team_fit_rest==2 && team_fit_target==FIT_DAMAGE);
            arc_key(SDLK_8);
            CHECK(!team_cursor && !team_last && !team_excluded && !team_wait && !team_fit_rest && team_fit_target==FIT_BOTH);
            cryo_agents.NumAgents=2;
            arc_key(SDLK_7);CHECK(!team_care_estimate(2,1).cost);
            arc_key(SDLK_3);arc_click(SDL_BUTTON_LEFT,16,184);
            CHECK(clinic_board && !team_care_cost(2));
            cryo_agents.NumAgents=4;
            arc_key(SDLK_TAB);CHECK(!clinic_board && arc_tab==4);
            arc_keydown(SDLK_TAB,KMOD_LSHIFT);CHECK(arc_tab==3 && !clinic_board);
            screentype=SCRT_EQUIP;arc_key(SDLK_d);CHECK(!clinic_board);
            screentype=SCRT_CRYO;arc_key(SDLK_l);arc_key(SDLK_d);
            CHECK(clinic_lab && clinic_board);
            arc_key(SDLK_1);CHECK(!clinic_lab && !clinic_board && clinic_zone==0);
            CHECK(ingame.Credits==4500 && ingame.Expenditure==physio_spent &&
                  !memcmp(bio,&intact,sizeof intact) && wounds[id]==2);
            for(int i=0;i<4;i++){*body_of(i)=bodies[i];wounds[staff_id(i)]=rest[i];}
            ingame.Credits=900;
            fprintf(stderr,"GL care plan squad=%d forecasts, recovery, veteran rank, reserve, draft and hidden cells checked\n",projections);
            fprintf(stderr,"GL care plan triage=%d estimates, cells, ties, draft, vacancies and blocked payment checked\n",estimates);
        }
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
