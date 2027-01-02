// SPDX-License-Identifier: GPL-2.0-or-later
static void arc_prepare(void);
static void arc_present(int,int,int);
#include "dossier_ui.inc"
static void arc_prepare(void){
    if(arc_program)return;
    arc_program=program(vert,"#version 330 core\nuniform sampler2D canvas;uniform vec4 rect;out vec4 colour;"
        "void main(){vec2 uv=(gl_FragCoord.xy-rect.xy)/rect.zw;"
        "colour=texture(canvas,vec2(uv.x,1.-uv.y));if(colour.a<.5)discard;}",0);
    glGenTextures(1,&arc_texture);
    vga_colors();
    for(int i=0;i<256;i++)arc_rgb[i]=0xff000000u|vga_palette[i][0]|(vga_palette[i][1]<<8)|(vga_palette[i][2]<<16);
}
static SDL_Rect arc_viewport(int width,int height){
    float scale=SDL_min(width/(float)AW,height/(float)AH);
    if(scale>=1)scale=floorf(scale);
    int w=lrintf(AW*scale),h=lrintf(AH*scale);
    return (SDL_Rect){(width-w)/2,(height-h)/2,w,h};
}
// SDL points start at the top. OpenGL leaves the extra pixel above odd viewports.
static int arc_pointer(SDL_Point *p,int mx,int my,int ww,int wh,int width,int height){
    if(ww<=0 || wh<=0 || width<=0 || height<=0)return 0;
    SDL_Rect r=arc_viewport(width,height);
    double x=(mx+.5)*width/ww-r.x,y=(my+.5)*height/wh-(height-r.y-r.h);
    if(x<0 || y<0 || x>=r.w || y>=r.h)return 0;
    p->x=(int)(x*AW/r.w);p->y=(int)(y*AH/r.h);
    return 1;
}
static void arc_present(int width,int height,int menu){
    SDL_Rect r=arc_viewport(width,height);
    int w=r.w,h=r.h,x=r.x,y=r.y;
    if(menu){glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
    else {x=width-w;y=height-h;}
    glViewport(x,y,w,h);
    glUseProgram(arc_program);glBindVertexArray(vao);
    GLint old=0,unit=0,pitch=0;
    glGetIntegerv(GL_ACTIVE_TEXTURE,&unit);glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);glGetIntegerv(GL_UNPACK_ROW_LENGTH,&pitch);
    bind2(0,arc_texture);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,AW,AH,0,GL_RGBA,GL_UNSIGNED_BYTE,arc_buf);
    glUniform4f(glGetUniformLocation(arc_program,"rect"),x,y,w,h);
    glDrawArrays(GL_TRIANGLES,0,3);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,pitch);glBindTexture(GL_TEXTURE_2D,old);glActiveTexture(unit);
    glViewport(0,0,width,height);
}
static void arc_draw(void){
    arc_frame();
    if(arc_tab==4)draw_workshop();else if(arc_tab==3)draw_clinic();else if(arc_tab==2)draw_career();else if(arc_tab)draw_squad();else draw_awards();
}
static void arc_panel(int w,int h){
    // Hidden captures need matching badge reflections and portrait animations.
    arc_tick=(int)(SDL_GetTicks()/48);
    if(verify && frames>=110 && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_DOSSIER_TEST"))
        arc_tick=frames-(frames>=150?150:frames>=134?134:110);
    arc_draw();
    arc_present(w,h,1);
}
// Independent of the pinned implant forecast. Always follow direct control.
static int draw_weapon_monitor(int y,int occupied){
    if(!weapon_monitor)return 0;
    int a=controlled_agent();
    if(a<0)return 0;
    int j=bench_in_hand(a);
    if(j<0)return 0;
    const GunCycle *s=&cycle_gun[a][j];
    int cap=mag_size(j,*tuning(a,j)),left=SDL_clamp(cap-s->used,0,cap);
    int color=s->heat>=850?222:s->heat>=VENT_MIN_HEAT?254:142;
    if(!occupied){arc_prepare();memset(arc_buf,0,sizeof arc_buf);}
    ink(399,y,234,36,17);ink(399,y,2,36,color);
    label(405,y+3,1,15,"%02d %s",a+1,gun_titles[j]);
    label(502,y+3,1,15,"%2d/%2d",left,cap);
    label(563,y+3,1,color,"CAL. %3d%%",s->heat/10);
    for(int i=0;i<cap;i++){
        int x=405+135*i/cap;
        ink(x,y+14,405+135*(i+1)/cap-x-1,5,i<left?142:36);
    }
    ink(546,y+14,80,5,36);ink(546,y+14,80*s->heat/1000,5,color);
    int mark=546+80*VENT_MIN_HEAT/1000;
    ink(mark,y+12,1,2,15);ink(mark,y+19,1,2,15);
    int charge=shot_charge(arc_person(a)),queue=can_queue_reload(a,j);
    if(charge>=0)label(405,y+24,1,254,"CARICA %2d/15",charge);
    else if(s->delay)label(405,y+24,1,15,"DOPO %2d COLPI",after_service(a,j).burst.shots);
    else label(405,y+24,1,15,"RAFFICA %2d",burst_estimate(a,j).shots);
    label(493,y+24,1,service_error(a,j,1)?43:142,"MAIUSC F5");
    label(557,y+24,1,queue || !service_error(a,j,0)?142:43,"MAIUSC F6%s",
        queue?(s->feed_after_vent?" -":" +"):"");
    return 1;
}
static void draw_route_report(int y,int a,RouteReport report){
    static const char *names[]={"VIA INVARIATA","ALTRO LATO","NUOVO VARCO","ALTERNATIVA","SCARTATA"};
    static const char *pending[]={[REQUEST_OTHER]="ALTERNATIVA",[REQUEST_QUIETER]="MENO CODA",
        [REQUEST_CLEANER]="MENO DETRITI",[REQUEST_FASTER]="MENO TEMPO",[REQUEST_PREVIEW]="STIMA"};
    int state=report.state;
    int preview=state==ROUTE_PREVIEW_FLANK || state==ROUTE_PREVIEW_GATE;
    int color=(state==ROUTE_QUEUED || preview)?254:
        (state==ROUTE_OPENING || state==ROUTE_FLANK || state==ROUTE_QUIETER || state==ROUTE_CLEANER)?142:222;
    if(state==ROUTE_CANCELLED)color=15;
    ink(399,y,234,16,17);ink(399,y,2,16,color);
    ink(405,y+2,18,11,20);label(408,y+4,1,15,"%02d",a+1);
    if(preview && guide_focus==a+1)edge(405,y+2,18,11,15);
    const char *estimate=report.revised?"ORA":"STIMA";
    if(state==ROUTE_QUEUED){
        int kind=report.request;
        label(430,y+4,1,color,"%s",kind>0 && kind<=REQUEST_PREVIEW?pending[kind]:"ALTERNATIVA");
        label(557,y+4,1,color,"IN CODA");
        return;
    }
    if(state==ROUTE_PREVIEW_GATE){
        int change=report.peers_after-report.peers_before;
        label(430,y+4,1,color,"%s V",estimate);
        label(report.revised?466:478,y+4,1,change>0?222:change<0?142:15,
              "%d>%d",report.peers_before,report.peers_after);
    }else if(state==ROUTE_PREVIEW_FLANK)label(430,y+4,1,color,"%s LATO",estimate);
    else if(state==ROUTE_QUIETER)label(430,y+4,1,color,"VARCO %d>%d",report.peers_before,report.peers_after);
    // Leave four clear pixels on each side of the twelve-letter label.
    else if(state==ROUTE_CLEANER)label(427,y+4,1,color,"MENO DETRITI");
    else if(state==ROUTE_NOT_CLEANER)label(430,y+4,1,color,"SCARTATA");
    else if(state==ROUTE_CANCELLED)label(430,y+4,1,color,"RICERCA");
    else if(state==ROUTE_BUSY)label(430,y+4,1,color,"CODA %d>%d",report.peers_before,report.peers_after);
    else label(430,y+4,1,color,"%s",names[state]);
    if(state==ROUTE_CANCELLED)label(557,y+4,1,color,"ANNULLATA");
    else if(state==ROUTE_UNCHANGED)label(569,y+4,1,15,"%5d U",report.after);
    else{
        int pct=report.time_pct;
        if(pct>999)label(502,y+4,1,222,"T>999%%");
        else if(pct)label(502,y+4,1,pct>0?222:142,"T%+d%%",pct);
        else label(502,y+4,1,15,"T 0%%");
        if((preview && guide_surface) || report.request==REQUEST_CLEANER){
            int before=report.rough_before,after=report.rough_after;
            label(540,y+4,1,after<before?142:after>before?222:15,"%5d > %5d M",before,after);
        }else label(540,y+4,1,15,"%5d > %5d U",report.before,report.after);
    }
    unsigned age=env_tick-report.tick;
    if(age<REPORT_TURNS)ink(402,y+14,229*(REPORT_TURNS-age)/REPORT_TURNS,1,color);
}
static int route_rows(int y,int occupied){
    if(!guide_enabled)return 0;
    int count=0;
    for(int a=0;a<4;a++){
        RouteReport report;
        if(!guide_report(a,&report))continue;
        if(!occupied && !count){arc_prepare();memset(arc_buf,0,sizeof arc_buf);}
        draw_route_report(y+18*count++,a,report);
    }
    return count;
}
// Keep slots in place even in single view. A dash never implies that
// another agent has moved into an empty slot.
static void draw_fire_watch(int y,int mode,int guided,int orders,int previews){
    ink(399,y,234,16,17);ink(399,y,2,16,mode==1?254:222);
    label(405,y+4,1,15,mode==1?"FUOCO":"URGENZE");
    label(454,y+4,1,142,"%dT",FIRE_HORIZON);
    if(!guided){
        label(482,y+4,1,222,"FIAMMA");
        label(531,y+4,1,254,"RISCHIO");
        label(588,y+4,1,142,"SPENTO");
        return;
    }
    label(482,y+4,1,222,"ORDINI");
    label(563,y+4,1,254,"STIME");
    for(int a=0;a<4;a++){
        int live=orders&(1<<a),estimate=previews&(1<<a);
        label(524+6*a,y+4,1,live?222:15,"%c",live?'1'+a:'-');
        label(599+6*a,y+4,1,estimate?254:15,"%c",estimate?'1'+a:'-');
    }
}
// Stack timers, implant forecast and weapon below any medal.
static int field_rows(int toast){
    int rows=bench_rows(toast);
    if(ingame.DisplayMode!=DpM_ENGINEPLY || !execute_commands)return rows;
    int y=(toast?82:32)+18*rows;
    int a=monitored_agent();
    if(a>=0){
        const Bus *b=bus+a;
        const struct Thing *t=arc_person(a);
        if(!rows && !toast){arc_prepare();memset(arc_buf,0,sizeof arc_buf);}
        int ticks=ticks_to_pulse(a);
        PulsePlan p=plan_after_ticks(a,t,ticks);
        int color=!p.demand?43:!p.cost?222:p.cost<p.demand?254:142;
        ink(399,y,234,28,17);ink(399,y,2,28,color);
        label(405,y+3,1,15,"%02d %s",a+1,b->one_pulse?"SINGOLO":b->standby?"SOSPESO":"INNESTI");
        label(474,y+3,1,15,"%2d T",ticks);
        label(506,y+3,1,color,"%2d/%d",p.cost,p.demand);
        label(555,y+3,1,15,"DOPO %5d",t->U.UPerson.Energy-p.cost);
        const char *names[]={"GAM","BRA","TOR","NEU","PEL"};
        for(int z=0;z<5;z++){
            int x=405+45*z,live=p.mask&(1<<z);
            int requested=(aug[staff_id(a)].enabled&(1<<z)) && implant_level(a,z);
            ink(x,y+13,42,11,live?131:20);
            label(x+6,y+15,1,live?142:requested?222:43,"%s %s",live?"+":requested?"-":" ",names[z]);
        }
        ink(402,y+26,229*(17-ticks)/16,1,color);
        y+=30;rows++;
    }
    if(draw_weapon_monitor(y,toast || rows)){y+=38;rows++;}
    int reports=route_rows(y,toast || rows);
    rows+=reports;
    int orders=0,previews=0,mode=fire_watch_status(&orders,&previews);
    if(mode){
        if(!rows && !toast){arc_prepare();memset(arc_buf,0,sizeof arc_buf);}
        draw_fire_watch(y+18*reports,mode,guide_enabled,orders,previews);
        rows++;
    }
    return rows;
}
static void arc_toast(int w,int h,int id,unsigned elapsed){
    memset(arc_buf,0,sizeof arc_buf);arc_tick=elapsed/40;
    float t=SDL_min(1.f,SDL_min(elapsed/280.f,(3200.f-elapsed)/350.f));
    int x=399+lrintf(242*(1-t)*(1-t)),y=28,hue=hues[id/8]*16;
    ink(x,y,234,50,17);edge(x,y,234,50,hue+10);ink(x,y,3,50,hue+13);
    badge(x+10,y+8,1,id,1);
    label(x+50,y+8,1,hue+14,"TRAGUARDO SBLOCCATO");
    label(x+50,y+21,1,15,"%s",titles[id]);
    label(x+50,y+35,1,43,"SHIFT F9  DOSSIER  %02d / %02d",arc_count(0,BADGES),BADGES);
    ink(x+1,y+48,232*(3200-elapsed)/3200,1,hue+14);
    field_rows(1);
    arc_present(w,h,0);
}
#include "dossier_test.inc"
static void arc_capture(int w,int h){
    if(frames==230){
        SDL_Event test={.type=SDL_KEYDOWN};test.key.keysym.sym=SDLK_F9;test.key.keysym.mod=KMOD_SHIFT;
        SDL_PushEvent(&test);
    }
    if(frames<60 || frames>229)return;
    arc_load();arc_prepare();
    if(frames==60){
        arc_selftest();
        for(int i=0;i<80;i++)if(i%3==0 || i==10 || i==11)award(i,1);
        arc_group=4;arc_choice=1;
        arc_select();
        arc_key(SDLK_TAB);arc_key(SDLK_r);arc_key(SDLK_p);arc_key(SDLK_s);arc_key(SDLK_TAB);
        // The example unlocks share a fixed local date, even across a midnight run.
        struct tm example={.tm_year=126,.tm_mon=11,.tm_mday=28,.tm_hour=12,.tm_isdst=-1};
        Uint32 stamp=(Uint32)mktime(&example);
        for(int i=0;i<BADGES;i++)if(archive.date[i])archive.date[i]=stamp;
        fprintf(stderr,"GL dossier entries=%d count=%d role=%d\n",BADGES,arc_count(0,BADGES),kit_edit()->plan.role);
    }
    if(frames<110){
        // Replay the two live shortcuts on a disposable standard Uzi.
        // One displayed frame represents one service step in this drill.
        struct Thing *agent=arc_person(0);
        if(agent && frames>=64 && frames<106){
            int was_monitor=weapon_monitor;
            weapon_monitor=1;
            int weapon=agent->U.UPerson.CurrentWeapon;
            unsigned carried=agent->U.UPerson.WeaponsCarried;
            PlayerInfo *player=players+local_player_no;
            int direct=player->DirectControl[0];
            GunCycle saved=cycle_gun[0][0];
            Tuning original=*tuning(0,0);
            *tuning(0,0)=(Tuning){0};
            player->DirectControl[0]=agent->ThingOffset;
            agent->U.UPerson.CurrentWeapon=bench_types[0];
            agent->U.UPerson.WeaponsCarried|=GUN(bench_types[0]);
            GunCycle *gun=cycle_gun[0];
            *gun=(GunCycle){.heat=690,.used=2};
            SDL_KeyboardEvent key={.type=SDL_KEYDOWN,.keysym={.sym=SDLK_F5,.mod=KMOD_LSHIFT}};
            if(frames>=68)field_service_key(&key);
            for(int step=1;step<=frames-68;step++){
                service_step(gun,0,*tuning(0,0),cooling_rate(0,0,*tuning(0,0)));
                if(step==6){key.keysym.sym=SDLK_F6;field_service_key(&key);}
            }
            if(frames==68 || frames==74 || frames==88)
                fprintf(stderr,"GL workshop shortcut frame=%d phase=%d queued=%d total=%d\n",
                    frames,gun->reason,gun->feed_after_vent,burst_estimate(0,0).steps);
            // Show the same emergency pair as the clinic example, only in this capture.
            union Mod mods=agent->U.UPerson.UMod;
            int energy=agent->U.UPerson.Energy,capacity=agent->U.UPerson.MaxEnergy;
            Anatomy body=*body_of(0);
            Augment requests=aug[staff_id(0)];
            Bus previous=bus[0];
            agent->U.UPerson.UMod.Mods=0x46db;
            agent->U.UPerson.Energy=119;agent->U.UPerson.MaxEnergy=1000;
            *body_of(0)=(Anatomy){0};
            body_of(0)->fitted[CORE]=2;body_of(0)->fitted[EYES]=2;
            aug[staff_id(0)]=(Augment){.enabled=31};
            bus[0]=(Bus){.clock=SDL_max(0,frames-68),.monitor=1,.priority=3,.secondary=4};
            // Reconstruct the same command sequence on a disposable bus.
            // At frame 100 the HUD shows one step left before the pulse.
            if(frames>=85){key.keysym.sym=SDLK_F2;field_power_key(&key);}
            if(frames>=91){key.keysym.sym=SDLK_F3;field_power_key(&key);}
            if(frames>=101)drive_pulse(0,agent);
            if(frames==85 || frames==91 || frames==101)
                fprintf(stderr,"GL cyber remote frame=%d standby=%d queued=%d mask=%d energy=%d\n",
                    frames,bus[0].standby,bus[0].one_pulse,bus[0].online,agent->U.UPerson.Energy);
            arc_toast(w,h,60,(frames-60)*64);
            weapon_monitor=was_monitor;
            bus[0]=previous;aug[staff_id(0)]=requests;*body_of(0)=body;
            agent->U.UPerson.UMod=mods;
            agent->U.UPerson.Energy=energy;agent->U.UPerson.MaxEnergy=capacity;
            cycle_gun[0][0]=saved;agent->U.UPerson.CurrentWeapon=weapon;
            agent->U.UPerson.WeaponsCarried=carried;*tuning(0,0)=original;
            player->DirectControl[0]=direct;
        }else arc_toast(w,h,60,(frames-60)*64);
    }
    else {
        arc_tab=frames>=150?2:frames>=134;
        if(frames>=143 && frames<=146){
            static const char *names[]={"VESPERO","LYRA","AXIOM","IRIS"};
            arc_tab=2;arc_agent=frames-143;
            Career *demo=member(arc_agent);
            *demo=(Career){.role=arc_agent+1,.face=arc_agent,.module=arc_agent%4,.tint=arc_agent,
                .xp=145u+arc_agent*342u,.wins=1u+arc_agent*3u,.kills=arc_agent*4u,.voices=arc_agent+4u};
            strcpy(demo->alias,names[arc_agent]);
        }
        if(frames==147)arc_agent=0;
        if(frames==150){
            duty[0]=(Sortie){.kills=2,.voices=1,.recruits=1};
            *member(0)=(Career){.alias="VESPERO",.role=4,.module=2,.xp=974,.wins=7,.kills=16,.voices=9};
        }
        if(frames==190)arc_key(SDLK_d);
        if(frames==122)arc_choice=0;
        if(frames==134){
            // Return to the saved plan after leaving an unsaved alternative on profile 2.
            arc_key(SDLK_2);arc_key(SDLK_r);arc_key(SDLK_r);arc_key(SDLK_p);arc_key(SDLK_1);
        }
        arc_panel(w,h);
    }
    if(frames<110 || frames==114 || frames==125 || (frames>=142 && frames<=146) || frames>=150){
        SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(snap){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
            char name[64];snprintf(name,sizeof name,"dossier-%03d.bmp",frames);
            SDL_SaveBMP(snap,name);
            if(frames==83){
                // Exercise all four states beneath a medal and both monitors.
                // Distances come from the fire and two-breach tactical tests.
                RouteReport example[]={{.state=ROUTE_QUEUED,.tick=env_tick,.request=REQUEST_OTHER},
                    {.state=ROUTE_FLANK,.before=1168,.after=1168,.tick=env_tick-4,.time_pct=-7},
                    {.state=ROUTE_OPENING,.before=1452,.after=1507,.tick=env_tick-8,.time_pct=4},
                    {.state=ROUTE_UNCHANGED,.before=1452,.after=1452,.tick=env_tick-12}};
                for(int a=0;a<4;a++)draw_route_report(168+18*a,a,example[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-percorso.bmp");
                const int requests[]={REQUEST_PREVIEW,REQUEST_FASTER,REQUEST_QUIETER,REQUEST_CLEANER};
                for(int a=0;a<4;a++)draw_route_report(168+18*a,a,
                    (RouteReport){.state=ROUTE_QUEUED,.tick=env_tick,.request=requests[a]});
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-richieste.bmp");
                // Time comparisons on the same pair of tactical fixtures.
                RouteReport speed[]={{.state=ROUTE_FLANK,.before=1168,.after=1168,.tick=env_tick,.time_pct=-7},
                    {.state=ROUTE_DECLINED,.before=1168,.after=1168,.tick=env_tick},
                    {.state=ROUTE_DECLINED,.before=1452,.after=1507,.tick=env_tick-1,.time_pct=4},
                    {.state=ROUTE_OPENING,.before=1507,.after=1452,.tick=env_tick-1,.time_pct=-4}};
                for(int a=0;a<4;a++)draw_route_report(168+18*a,a,speed[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-tempo.bmp");
                // Two agents already split across the openings.
                RouteReport pair[]={{.state=ROUTE_DECLINED,.before=1452,.after=1507,.tick=env_tick,.time_pct=4},
                    {.state=ROUTE_BUSY,.before=1507,.after=1452,.tick=env_tick,.time_pct=-4,.peers_after=1}};
                for(int a=0;a<2;a++)draw_route_report(168+18*a,a,pair[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-varchi.bmp");
                RouteReport forecast[4]={{.state=ROUTE_PREVIEW_GATE,.before=1452,.after=1507,.tick=env_tick,.time_pct=4,.peers_after=1},
                    {.state=ROUTE_PREVIEW_GATE,.before=1507,.after=1452,.tick=env_tick,.time_pct=-4,.peers_after=1},
                    {.state=ROUTE_PREVIEW_FLANK,.before=1168,.after=1168,.tick=env_tick-1,.time_pct=-7}};
                for(int a=0;a<3;a++)draw_route_report(168+18*a,a,forecast[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-stima.bmp");
                int saved_focus=guide_focus;
                int saved_surface=guide_surface;
                // Compare the same two 1168-unit flanks as in the fire test.
                // The rough tile moves between approaches without a new order.
                RouteReport terrain[4]={
                    {.state=ROUTE_PREVIEW_FLANK,.tick=env_tick,.time_pct=7,.rough_after=256},
                    {.state=ROUTE_PREVIEW_FLANK,.tick=env_tick,.rough_before=256,.rough_after=256},
                    {.state=ROUTE_PREVIEW_FLANK,.tick=env_tick-1,.time_pct=-7,.rough_before=256}};
                guide_surface=1;
                for(int pass=0;pass<3;pass++){
                    guide_focus=pass==1?cleaner_sketch(terrain):0;
                    if(pass==2){
                        for(int a=0;a<3;a++){
                            terrain[a].request=REQUEST_CLEANER;
                            terrain[a].state=a==2?ROUTE_CLEANER:ROUTE_NOT_CLEANER;
                        }
                    }
                    for(int a=0;a<3;a++)draw_route_report(168+18*a,a,terrain[a]);
                    arc_present(w,h,0);
                    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                    SDL_SaveBMP(snap,pass==0?"esiti-macerie.bmp":pass==1?"esiti-filtro.bmp":"esiti-pulito.bmp");
                }
                guide_surface=saved_surface;
                guide_focus=best_sketch(forecast);
                for(int a=0;a<3;a++)draw_route_report(168+18*a,a,forecast[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-vantaggio.bmp");
                // Two walkers share the short approach. Reducing the queue
                // would cost both 4% in walking time. The first slot wins.
                RouteReport less_busy[4]={forecast[0],forecast[0],forecast[2]};
                for(int a=0;a<2;a++){
                    less_busy[a].peers_before=1;
                    less_busy[a].peers_after=0;
                }
                guide_focus=quieter_sketch(less_busy);
                for(int a=0;a<3;a++)draw_route_report(168+18*a,a,less_busy[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-coda.bmp");
                // One turn later 01 takes the quieter breach. The second
                // walker now has the original crossing to themselves.
                guide_focus=0;
                less_busy[0].state=ROUTE_QUIETER;
                less_busy[1].peers_before=0;
                less_busy[1].peers_after=1;
                less_busy[1].revised=1;
                less_busy[1].tick--;
                less_busy[2].tick--;
                for(int a=0;a<3;a++)draw_route_report(168+18*a,a,less_busy[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-separa.bmp");
                // Two searches completed this turn. Withdrawing the third
                // leaves their estimates and deadlines untouched.
                for(int a=0;a<2;a++)draw_route_report(168+18*a,a,forecast[a]);
                draw_route_report(204,2,(RouteReport){.state=ROUTE_CANCELLED,.tick=env_tick});
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-annulla.bmp");
                guide_focus=2;
                for(int a=0;a<3;a++)draw_route_report(168+18*a,a,forecast[a]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-scelta.bmp");
                guide_focus=saved_focus;
                // Only 02 asked for a faster route. The shorter breach
                // would add a queue. The other previews retain their ages.
                RouteReport targeted=forecast[1];
                targeted.state=ROUTE_BUSY;
                draw_route_report(186,1,targeted);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-mirato.bmp");
                // Three instants of the same two-flank comparison. The
                // terrain fixtures and percentages are checked in test-navigation.
                RouteReport road=forecast[2];
                for(int i=0;i<3;i++){
                    road.tick=env_tick-8*i;
                    road.time_pct=7*(i-1);
                    road.revised=i!=0;
                    draw_route_report(168+18*i,2,road);
                }
                forecast[0].revised=1;
                forecast[0].time_pct=0;
                draw_route_report(222,0,forecast[0]);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-fondo.bmp");
                // Same second agent, same savings. A teammate clears
                // the other breach, then a different one joins our side.
                RouteReport traffic=forecast[1];
                for(int i=0;i<4;i++){
                    traffic.tick=env_tick-8*i;
                    traffic.peers_before=i==2;
                    traffic.peers_after=i==0?1:i==3?3:0;
                    traffic.revised=i!=0;
                    draw_route_report(168+18*i,1,traffic);
                }
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-flusso.bmp");
                // Four examples of the same single-row fire monitor.
                draw_fire_watch(168,1,0,0,0);
                draw_fire_watch(186,1,1,5,10);
                draw_fire_watch(204,2,1,10,5);
                draw_fire_watch(222,2,1,0,0);
                arc_present(w,h,0);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                SDL_SaveBMP(snap,"esiti-fuoco.bmp");
            }
            if(frames>=150 && arc_person(0)){
                struct Thing *t=arc_person(0);
                union Mod old=t->U.UPerson.UMod;
                Augment *c=aug+staff_id(0),saved=*c;
                Bus prev=bus[0];
                int tick=frames-150;
                t->U.UPerson.UMod.Mods=0x46db;
                *c=(Augment){.enabled=31};bus[0]=(Bus){.clock=4*tick,.online=31,.priority=4,.reserve_mode=tick<28?0:tick<64?1:2,.stress={5,0,9,15,2}};
                bus[0].plain_view=tick>=24 && tick<32;
                if(tick>=12 && tick<20){bus[0].standby=1;bus[0].one_pulse=tick>=17;bus[0].online=0;}
                if(tick>=64){bus[0].solo=4;bus[0].online=1<<MODGRP_BRAIN;}
                c->recovery[2]=SDL_max(0,100-4*tick);
                if(tick>=28)bus[0].fault[1]=SDL_max(0,120-4*(tick-28));
                Anatomy old_body=*body_of(0);
                Laboratory old_lab=laboratory;
                *body_of(0)=(Anatomy){.fitted={1,2,1,1,2,1,2,1},.wear={4,37,8,2,15},.trauma={2,1,0,0,3}};
                laboratory=(Laboratory){.parts=9,.plans=0xffffff};
                clinic_zone=tick<28?2:tick<60?1:3;arc_tab=3;
                clinic_lab=tick>=40 && tick<64;
                branch=tick<52?ARMS:EYES;choice=tick<52?2:1;
                if(clinic_lab && tick>=56){
                    choice=3;laboratory.parts=5;
                    laboratory.plans&=~(design_bit(EYES,2)|design_bit(EYES,3));
                }
                if(clinic_lab)clinic_zone=socket_for[branch];
                clinic_view=tick<20?0:tick<40?1:tick<60?2:0;
                clinic_layer=tick<20?0:tick<40?3:tick<60?1:2;
                clinic_zoom=tick>=68;
                arc_panel(w,h);
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                snprintf(name,sizeof name,"clinica-%03d.bmp",tick);
                SDL_SaveBMP(snap,name);
                *body_of(0)=old_body;laboratory=old_lab;
                clinic_layer=clinic_view=clinic_zoom=clinic_lab=branch=0;choice=1;
                int j=bench_cursor=tick<40?1:3;
                Tuning *config=tuning(0,j),original=*config;
                GunCycle oldcycle=cycle_gun[0][j];
                *config=(Tuning){.fitting=j==1?1:3,.load=j==1?1:2,.wear=230};
                cycle_gun[0][j]=(GunCycle){.heat=690,.used=2};
                // Demonstrate a partial magazine, then the actual field command.
                struct Thing previous_agent=*t;
                {
                    t->U.UPerson.WeaponsCarried|=GUN(bench_types[j]);
                    t->U.UPerson.CurrentWeapon=bench_types[j];
                    if(tick>=70)bench_key(SDLK_c);
                    else if(tick>=60)bench_key(SDLK_v);
                    else if(tick>=20 && j==1)bench_key(SDLK_f);
                }
                arc_tab=4;arc_panel(w,h);
                *t=previous_agent;
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
                snprintf(name,sizeof name,"officina-%03d.bmp",tick);
                SDL_SaveBMP(snap,name);
                *config=original;cycle_gun[0][j]=oldcycle;
                t->U.UPerson.UMod=old;*c=saved;bus[0]=prev;arc_tab=2;
            }
            SDL_FreeSurface(snap);
        }
    }
}
static void arc_render(int w,int h){
    if(verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_DOSSIER_TEST")){arc_capture(w,h);return;}
    if(verify || getenv("SWFX_GL_HIDDEN") || !arc_active())return;
    if(frames%8==0)arc_scan();
    Uint32 now=SDL_GetTicks();
    if(arc_read<arc_write && arc_start && now-arc_start>=3200){
        arc_read++;arc_start=0;
    }
    if(arc_read==arc_write){
        if(field_rows(0))arc_present(w,h,0);
        return;
    }
    arc_prepare();
    if(!arc_start)arc_start=now;
    arc_toast(w,h,arc_queue[arc_read],now-arc_start);
}
extern int __real_SDL_PollEvent(SDL_Event *);
int __wrap_SDL_PollEvent(SDL_Event *event){
    int ok=__real_SDL_PollEvent(event);
    while(ok && event && context && window && frames && event->type==SDL_KEYDOWN &&
          (field_visor_key(&event->key) || guide_key(&event->key) ||
           field_power_key(&event->key) || field_service_key(&event->key)))
        ok=__real_SDL_PollEvent(event);
    if(!ok || !event || !context || !window || !frames || event->type!=SDL_KEYDOWN ||
       event->key.keysym.sym!=SDLK_F9 || !(event->key.keysym.mod&KMOD_SHIFT) || event->key.repeat || !arc_active())return ok;
    bench_confirm=0;staff_edit=staff_damage=0;arc_load();arc_prepare();kit_begin();clinic_select();
    if(!arc_program)return ok;
    if(arc_read<arc_write){arc_tab=0;arc_group=arc_queue[arc_read]/8;arc_choice=arc_queue[arc_read]%8;}
    int open=1;
    SDL_Event release[32];int pending=0;
    while(open){
        int w,h;SDL_GL_GetDrawableSize(window,&w,&h);
        if(w && h){glBindFramebuffer(GL_FRAMEBUFFER,0);arc_panel(w,h);SDL_GL_SwapWindow(window);}
        if(verify && getenv("SWFX_GL_HIDDEN") && getenv("SWFX_DOSSIER_TEST")){
            fprintf(stderr,"GL dossier modal=1\n");break;
        }
        SDL_Delay(24);
        while(open && __real_SDL_PollEvent(event)){
            if(event->type==SDL_QUIT || (event->type==SDL_WINDOWEVENT && event->window.event==SDL_WINDOWEVENT_CLOSE))return 1;
            if((event->type==SDL_KEYUP || event->type==SDL_MOUSEBUTTONUP) && pending<32)release[pending++]=*event;
            if(event->type==SDL_KEYDOWN){
                SDL_Keycode key=event->key.keysym.sym;
                if(event->key.repeat && key!=SDLK_UP && key!=SDLK_DOWN)continue;
                if(!staff_edit && (key==SDLK_ESCAPE || key==SDLK_F9))open=0;
                else arc_keydown(key,event->key.keysym.mod);
            }
            if(event->type==SDL_MOUSEWHEEL)arc_wheel(event->wheel.y);
            if(event->type==SDL_MOUSEBUTTONDOWN){
                int ww,hh;SDL_GetWindowSize(window,&ww,&hh);
                SDL_GL_GetDrawableSize(window,&w,&h);
                SDL_Point p;
                if(arc_pointer(&p,event->button.x,event->button.y,ww,hh,w,h))
                    arc_click(event->button.button,p.x,p.y);
            }
        }
    }
    for(int i=0;i<pending;i++)SDL_PushEvent(&release[i]);
    arc_start=0;return 0;
}
