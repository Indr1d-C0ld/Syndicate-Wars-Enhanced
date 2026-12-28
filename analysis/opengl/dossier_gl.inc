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
static void arc_present(int width,int height,int menu){
    float scale=SDL_min(width/(float)AW,height/(float)AH);
    if(scale>=1)scale=floorf(scale);
    int w=lrintf(AW*scale),h=lrintf(AH*scale),x=(width-w)/2,y=(height-h)/2;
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
static void arc_panel(int w,int h){
    // Synchronise the squad portrait scan line across verification resolutions.
    arc_tick=verify && frames>=134?(frames>=150?frames-150:frames-134):(int)(SDL_GetTicks()/48);
    arc_frame();
    if(arc_tab==4)draw_workshop();else if(arc_tab==3)draw_clinic();else if(arc_tab==2)draw_career();else if(arc_tab)draw_squad();else draw_awards();
    arc_present(w,h,1);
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
    bench_rows(1);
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
        fprintf(stderr,"GL dossier entries=%d count=%d role=%d\n",BADGES,arc_count(0,BADGES),draft.role);
    }
    if(frames<110){
        // Show both phases of combined service without altering play.
        struct Thing *agent=arc_person(0);
        if(agent && frames>=68 && frames<106){
            int weapon=agent->U.UPerson.CurrentWeapon;
            GunCycle saved=cycle_gun[0][0];
            agent->U.UPerson.CurrentWeapon=bench_types[0];
            cycle_gun[0][0]=frames<88?
                (GunCycle){.reason=VENT_GUN,.period=20,.delay=88-frames,.feed_after_vent=1}:
                (GunCycle){.reason=FEED_GUN,.period=18,.delay=106-frames};
            arc_toast(w,h,60,(frames-60)*64);
            cycle_gun[0][0]=saved;agent->U.UPerson.CurrentWeapon=weapon;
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
            *member(0)=(Career){.alias="VESPERO",.role=4,.module=2,.xp=866,.wins=7,.kills=16,.voices=9};
        }
        if(frames==122)arc_choice=0;
        arc_panel(w,h);
    }
    if(frames<110 || frames==114 || frames==125 || (frames>=142 && frames<=146) || frames>=150){
        SDL_Surface *snap=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(snap){
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,snap->pixels);
            char name[64];snprintf(name,sizeof name,"dossier-%03d.bmp",frames);
            SDL_SaveBMP(snap,name);
            if(frames>=150 && arc_person(0)){
                struct Thing *t=arc_person(0);
                union Mod old=t->U.UPerson.UMod;
                Augment *c=aug+staff_id(0),saved=*c;
                Bus prev=bus[0];
                int tick=frames-150;
                t->U.UPerson.UMod.Mods=0x46db;
                *c=(Augment){.enabled=31};bus[0]=(Bus){.clock=4*tick,.online=31,.priority=4,.reserve_mode=tick<28?0:tick<64?1:2,.stress={5,0,9,15,2}};
                if(tick>=64){bus[0].solo=4;bus[0].online=1<<MODGRP_BRAIN;}
                c->recovery[2]=SDL_max(0,100-4*tick);
                if(tick>=28)bus[0].fault[1]=SDL_max(0,120-4*(tick-28));
                Anatomy old_body=*body_of(0);
                Laboratory old_lab=laboratory;
                *body_of(0)=(Anatomy){.fitted={1,2,1,1,2,1,2,1},.wear={4,37,8,2,15},.trauma={0,1}};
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
        if(bench_rows(0))arc_present(w,h,0);
        return;
    }
    arc_prepare();
    if(!arc_start)arc_start=now;
    arc_toast(w,h,arc_queue[arc_read],now-arc_start);
}
extern int __real_SDL_PollEvent(SDL_Event *);
int __wrap_SDL_PollEvent(SDL_Event *event){
    int ok=__real_SDL_PollEvent(event);
    if(!ok || !event || !context || !window || !frames || event->type!=SDL_KEYDOWN ||
       event->key.keysym.sym!=SDLK_F9 || !(event->key.keysym.mod&KMOD_SHIFT) || event->key.repeat || !arc_active())return ok;
    bench_confirm=0;staff_edit=0;kit_source=0;arc_load();arc_prepare();arc_select();clinic_select();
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
                else arc_key(key);
            }
            if(staff_edit)continue;
            if(event->type==SDL_MOUSEWHEEL)arc_key(event->wheel.y>0?(arc_tab?SDLK_UP:SDLK_q):(arc_tab?SDLK_DOWN:SDLK_e));
            if(event->type==SDL_MOUSEBUTTONDOWN){
                int ww,hh;SDL_GetWindowSize(window,&ww,&hh);
                float s=SDL_min(w/(float)AW,h/(float)AH);
                if(s>=1)s=floorf(s);
                if(!ww || !hh || s<=0)continue;
                int x=(event->button.x*w/(float)ww-w*.5f)/s+320,y=(event->button.y*h/(float)hh-h*.5f)/s+180;
                if(arc_tab==1)kit_click(event->button.button,x,y);
                if(arc_tab==4)bench_click(event->button.button,x,y);
                if(arc_tab==3)scanner_click(event->button.button,x,y);
                if(event->button.button!=SDL_BUTTON_LEFT)continue;
                if(y>7 && y<35 && x>=150 && x<635){arc_tab=(x-150)/97;bench_confirm=0;clinic_select();arc_confirm=0;arc_msg="";}
                if(arc_tab==3 && !clinic_lab && y>=74 && y<209 && x>=230 && x<623){clinic_zone=(y-74)/27;clinic_select();}
                if(!arc_tab && y>=87 && x>=16 && x<170 && y<307)arc_group=(y-87)/20;
                if(arc_tab==3 && clinic_lab && y>=84 && y<212 && x>=230 && x<623){branch=(y-84)/16;clinic_select();}
                if(!arc_tab && y>=87 && y<232 && x>=184 && x<618)arc_choice=(y-87)/75*4+(x-184)/110;
                if(arc_tab==1 && y>=84 && y<106 && x>=16 && x<348)arc_key(SDLK_1+(x-16)/112);
            }
        }
    }
    for(int i=0;i<pending;i++)SDL_PushEvent(&release[i]);
    arc_start=0;return 0;
}
