// SPDX-License-Identifier: GPL-2.0-or-later
#include "game_speed.h"
#include "mira.h"
// Texture layers 256..351 contain the colour poses, 352..447 their regions.
// Identities reserve bit 26 for those layers. The first byte is pose + 1.
enum { COMBAT_FIRST=256, COMBAT_COUNT=96, COMBAT_BIT=1<<26 };
typedef struct {float x,y,angle,portx,porty;} Barrel;
typedef struct {Barrel tip;int id,uid,weapon,pose,slot,size,lit;} GunDraw;
enum { STEP_FIRST=1536, HANDLE_FIRST=STEP_FIRST+4800, SIDE_FIRST=HANDLE_FIRST+768, KICK_FIRST=SIDE_FIRST+192, BRACE_FIRST=STEP_FIRST+5832, STEP_COUNT=AIM_COUNT, STEP_AIM=STEP_FIRST+960, POSE_LIMIT=STEP_FIRST+STEP_COUNT };
static Barrel tips[POSE_LIMIT];
// Coarse alpha coverage keeps transparent margins out of the sprite map.
// A one-cell border retains the antialiased edge at gameplay zoom.
static Uint8 coverage[POSE_LIMIT][64][64];
enum { IDLE_ZONE=56+POSE_LIMIT };
static Uint8 body_zones[IDLE_ZONE+128][64][64];
static void save_zones(int index,const Uint8 *src,int stride){
    for(int y=0;y<64;y++)for(int x=0;x<64;x++)
        body_zones[index][y][x]=src[(stride*y+stride/2)*256+stride*x+stride/2]&135;
}
#include "motion.inc"
#include "stride_cache.inc"
static GunDraw guns[127];
static GLint spill[128];
static int ballistic_test,aim_test;
static int ballistic_tick(int slot){
    int tick=frames-100;
    if(tick<0 || tick>=72)return -1;
    int period=slot==2?12:slot==4?36:24;
    return tick%period;
}
static int gun_count,combat_on,combat_test;
static int step_on,step_test;
#include "wear.inc"
static struct {Uint32 turn;int uid,weapon,burst;} recoil[THINGS_LIMIT];
static int aim_profile(int);
static void heat_shot(int,int,int,Uint32);
static void fire_kick(const struct Thing *t){
    int id=t->ThingOffset;
    if(!combat_on || id<=0 || id>=THINGS_LIMIT || t->Type!=TT_PERSON)return;
    heat_shot(id,t->U.UPerson.UniqueID,aim_profile(t->U.UPerson.CurrentWeapon),render_anim_turn);
    if(recoil[id].turn!=render_anim_turn || !recoil[id].burst){
        int repeat=recoil[id].uid==t->U.UPerson.UniqueID &&
            recoil[id].weapon==t->U.UPerson.CurrentWeapon && render_anim_turn-recoil[id].turn<=2048;
        recoil[id].burst=repeat?SDL_min(3,recoil[id].burst+1):1;
    }
    recoil[id].turn=render_anim_turn;
    recoil[id].uid=t->U.UPerson.UniqueID;
    recoil[id].weapon=t->U.UPerson.CurrentWeapon;
}
static int load_combat(const char *dir,Uint8 *buf){
    char path[4096];
    snprintf(path,sizeof path,"%s/impermeabile-vga/tiro.txt",dir);
    FILE *f=fopen(path,"r");
    if(!f)return 0;
    memset(coverage,0,sizeof coverage);
    int ok=1;
    for(int k=0;k<COMBAT_COUNT && ok;k++){
        int id;
        Barrel *b=tips+k;
        ok=fscanf(f,"%d%f%f%f",&id,&b->x,&b->y,&b->angle)==4 && id==k &&
            b->x>0 && b->x<1 && b->y>0 && b->y<1 && fabsf(b->angle)<3.15f;
        for(int map=0;map<2 && ok;map++){
            snprintf(path,sizeof path,"%s/impermeabile-vga/%s-%d.png",dir,map?"settori":"tiro",k);
            png_image im={0};im.version=PNG_IMAGE_VERSION;
            ok=png_image_begin_read_from_file(&im,path);
            im.format=map?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
            ok=ok && im.width==256 && im.height==256 && png_image_finish_read(&im,NULL,buf,0,NULL);
            png_image_free(&im);
            if(ok && !map){
                for(int y=0;y<256;y++)for(int x=0;x<256;x++)if(buf[4*(y*256+x)+3]){
                    for(int j=SDL_max(0,y/4-1);j<=SDL_min(63,y/4+1);j++)
                        for(int i=SDL_max(0,x/4-1);i<=SDL_min(63,x/4+1);i++)
                            coverage[k][j][i]=1;
                }
            }
            if(ok && map)save_zones(56+k,buf,4);
            if(ok)glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,COMBAT_FIRST+k+map*COMBAT_COUNT,
                                  256,256,1,map?GL_RED:GL_RGBA,GL_UNSIGNED_BYTE,buf);
        }
    }
    fclose(f);
    memset(recoil,0,sizeof recoil);
    return ok;
}
static GunDraw *gun_for(int id,int uid){
    for(int i=0;i<gun_count;i++)if(guns[i].id==id && guns[i].uid==uid)return guns+i;
    return NULL;
}
static int kick_phase(Uint32 turns){
    return turns==0?1:turns==1?2:turns<4?3:0;
}
#include "stride.inc"
#include "handling.inc"
#include "mira.inc"
#include "meccanismi.inc"
static int bio_pose(const struct Thing *);
static int combat_pose(const struct Thing *t,int angle,int *weapon){
    if(!combat_on || angle<0 || angle>7)return -1;
    int fall=fall_pose(t,angle);
    if(fall>=0)return fall;
    if(t->Flag&TngF_Destroyed)return -1;
    int id=t->ThingOffset,mode=t->U.UPerson.AnimMode;
    if(id<=0 || id>=THINGS_LIMIT)return -1;
    if(aim_test)return aim_fixture(weapon);
    if(ballistic_test && frames>=80){
        static const int arms[]={WEP_BEAM,WEP_UZI,WEP_MINIGUN,WEP_LONGRANGE};
        int slot=shape_count%4,tick=ballistic_tick(slot+1);
        *weapon=arms[slot];
        int model=held_model(*weapon);
        return tick>=0 && tick<8?standing_kick(model,kick_phase(tick/2),3):handle_pose(model,7,3);
    }
    if(handling_test)return frames>=80?handling_fixture(weapon):-1;
    if(step_test)return frames>=76?stride_fixture(t,angle,weapon):-1;
    int phase=0,bank=motion_on?run_bank(t):0;
    if(limb_test && frames>=90){
        int age=trial_age();
        if(age>=0 && age<24)
            return reaction_pose(held_model(*weapon),angle,age/4,12,trial_zone(),trial_side());
    }
    if(combat_test)bank=0;
    if(combat_test && frames>=42 && frames<234){
        static const int sample[]={WEP_UZI,WEP_MINIGUN,WEP_BEAM};
        *weapon=sample[gun_count%3];
        int tick=(frames-42)%24;
        angle=((frames-42)/24+gun_count*2)%8;
        phase=tick<6?0:kick_phase((tick-6)/2);
        if(motion_test){
            bank=1+((frames-42)/2+gun_count*2)%6;
            if(tick>=14 && gun_count==1)
                return hurt_pose(held_model(*weapon),angle,(tick-14)/2,12);
        }
    }else{
        Flinch hit=flinch[id];
        if(motion_on && hit.uid==t->U.UPerson.UniqueID && hit.stamp &&
           !(t->Flag&TngF_InVehicle) && t->Health>0 && render_anim_turn-hit.stamp<1536 &&
           (mode==ANIM_PERS_PUSH_BACK || mode==ANIM_PERS_Unkn21 || mode<=7 || mode==14 || mode==15)){
            Wear *w=agent_wear(t);
            int model=held_model(*weapon);
            if(step_on && model && w && w->zone==3 && fabsf(w->lateral)>.32f)
                return handle_pose(model,20+6*(w->lateral>0)+(render_anim_turn-hit.stamp)/256,angle);
            return reaction_pose(model,angle,(render_anim_turn-hit.stamp)/256,hit.loss,
                                 w?w->zone:3,w?w->side:0);
        }
        if(motion_on && (mode<=2 || mode==ANIM_PERS_Unkn21) && !(t->Flag&TngF_TriggerUse)){
            int brace=brace_pose(t,0,angle,*weapon);
            if(brace>=0)return brace;
        }
        int shooting=mode==ANIM_PERS_Unkn06 || mode==ANIM_PERS_WEPHEAVY_Unkn07 ||
            mode==ANIM_PERS_Unkn14 || mode==ANIM_PERS_WEPHEAVY_Unkn15;
        if(!shooting && mode!=ANIM_PERS_WEPLIGHT_IDLE && mode!=ANIM_PERS_WEPHEAVY_IDLE &&
           mode!=ANIM_PERS_IDLE && mode!=ANIM_PERS_Unkn21)return -1;
        int posture=bio_pose(t);
        Uint32 elapsed=render_anim_turn-recoil[id].turn;
        if((posture&1) && elapsed<4096)elapsed+=elapsed/2;
        Uint32 dt=elapsed/256;
        if(recoil[id].turn && recoil[id].uid==t->U.UPerson.UniqueID &&
           recoil[id].weapon==*weapon)phase=kick_phase(dt);
        if(step_on && !combat_test && t->Health>0 && !(t->Flag&TngF_InVehicle)){
            int profile=aim_profile(*weapon);
            int sample=recoil[id].turn && recoil[id].uid==t->U.UPerson.UniqueID &&
                recoil[id].weapon==*weapon?recoil_sample(profile,elapsed):-1;
            int request=shooting || (t->Flag&TngF_TriggerUse);
            if(gait[id].stage>=0){
                Handling *h=hands+id;
                Gait *g=gait+id;
                int uid=t->U.UPerson.UniqueID;
                if(profile>=0 && !g->aimWeapon && h->valid && h->uid==uid &&
                   h->weapon==*weapon && render_anim_turn-h->seen<=1024 && h->raised){
                    // An aimed weapon stays at the shoulder on the first step.
                    g->level=3*lift_period(profile);
                    g->aimWeapon=*weapon;g->aimTime=render_anim_turn;
                }
                int pose=carry_to_aim(g,angle,*weapon,request,sample,render_anim_turn);
                *h=(Handling){.valid=1,.uid=uid,.weapon=*weapon,.raised=g->level>0,.seen=render_anim_turn};
                if(pose>=0)return pose;
                phase=0;
            }else{
                gait[id].aimWeapon=gait[id].level=0;
                int pose=weapon_move(t,angle,*weapon,request,sample>=0);
                if(profile>=0 && (sample>=0 || pose==handle_pose(held_model(*weapon),7,angle)))
                    return aimed_stance(profile,sample,angle);
                if(pose>=0)return pose;
                phase=0;
            }
        }
        if(!phase && !shooting && !(t->Flag&TngF_TriggerUse)){
            if(step_on && !(t->Flag&TngF_InVehicle) && t->Health>0 &&
               (mode<=2 || mode==ANIM_PERS_Unkn21))
                return stride_pose(gait+id,angle,*weapon);
            return -1;
        }
    }
    int model=held_model(*weapon);
    if(!model)return -1;
    int grip=model==1?0:model==2?1:2;
    if(step_on && !combat_test && gait[id].stage>=0 && !(t->Flag&TngF_InVehicle) && t->Health>0)
        return running_shot(gait+id,angle,grip,phase);
    return bank*96+grip*32+phase*8+angle;
}
// Keep the feet pinned to the native sprite. Only the overlay extends
// beyond its bounds. No extra hit boxes or changes to native sprites.
static void place_fall(const struct Thing *,int *,int *);
static int mark_combat(struct SortSprite s,const struct Thing *t,int pose,int weapon){
    int size=SDL_max(1,(bh*5+2)/4),x0=s.X-size/2,y0=by+bh-(size*9+5)/10;
    int slot=shape_count+1;
    if(pose>=STEP_FIRST){
        int cached=cache_step(pose-STEP_FIRST);
        if(cached<0)return 0;
        damage[shape_count]|=(129+cached)<<4;
        size=SDL_max(1,(overall_scale+4)/8);
        x0=s.X-size/2;y0=s.Y-lrintf(.704f*size);
        if((bio_pose(t)&2) && gait[t->ThingOffset].active && gait[t->ThingOffset].travel<96)
            y0+=SDL_max(1,size/38);
        if(step_test && !(frames&1)){
            Gait *q=gait+t->ThingOffset;
            fprintf(stderr,"GL stride frame=%d slot=%d stage=%d pose=%d size=%d x=%d y=%d speed=%.1f\n",
                frames,slot,q->stage,pose,size,s.X,s.Y,q->velocity);
        }
    }
    if(pose>=SIDE_FIRST && pose<KICK_FIRST){
        y0+=lrintf(size*(tips[pose].y-.5f));
        weapon=0;
    }else if(pose>=768 && pose<1152){
        Wear *w=agent_wear(t);
        if(w && w->height)size=w->height;
        x0=s.X-size/2;
        y0=s.Y-lrintf(size*(.90f-drop_y[pose-768]));
        weapon=0;
    }else if(pose<STEP_FIRST || (pose>=STEP_AIM && (pose<BRACE_FIRST || pose>=STEP_FIRST+CROSS_BASE))){
        GunDraw *g=&guns[gun_count++];
        Barrel b=tips[pose];
        if(pose<96){
            Barrel ref=tips[pose];
            if(motion_on){
                Barrel run=tips[pose+96];
                b.portx=ref.x+run.portx-run.x;b.porty=ref.y+run.porty-run.y;
            }else{
                b.portx=b.x-.16f*cosf(b.angle);b.porty=b.y-.16f*sinf(b.angle);
            }
        }
        b.portx=x0+size*b.portx;b.porty=y0+size*b.porty;
        b.x=x0+size*b.x;b.y=y0+size*b.y;
        *g=(GunDraw){b,t->ThingOffset,t->U.UPerson.UniqueID,weapon,pose,shape_count+1,size,0};
    }
    if((pose>=SIDE_FIRST && pose<KICK_FIRST) || (pose>=768 && pose<1152))place_fall(t,&x0,&y0);
    unsigned mods=costume_mods(t);
    int index=pose>=STEP_FIRST?0:pose;
    identities[shape_count++]=COMBAT_BIT|((unsigned)(index/96)<<27)|(index%96+1)|(mods<<8)|(held_model(weapon)<<23);
    int l=SDL_max(0,SDL_min(x0,left)),r=SDL_min(hi_w,SDL_max(x0+size,right));
    int a=SDL_max(0,SDL_min(y0,top)),z=SDL_min(hi_h,SDL_max(y0+size,bottom));
    for(int y=a;y<z;y++)for(int x=l;x<r;x++){
        int i=y*hi_w+x;
        Uint8 col=vec_screen[y*vec_screen_width+x];
        Uint8 bg=x>=left && x<right && y>=top && y<bottom?backdrop[i]:col;
        int u=SDL_clamp((2*(x-x0)+1)*128/size,0,255);
        int v=SDL_clamp((2*(y-y0)+1)*128/size,0,255);
        // Where two bodies overlap, retain the previous costume through
        // transparent margins and restore the street under both sprites.
        if(pose>=768 && shapes[i].pose && after_shape[i]==bg){
            int covered=bg!=col || (shapes[i].pose&128);
            after_shape[i]=col;
            if(!(coverage[pose][v/4][u/4]&2)){
                if(covered)shapes[i].pose|=128;
                continue;
            }
            shapes[i]=(Shape){u,v,slot|(covered?128:0),shapes[i].bg};
            continue;
        }
        if(bg==col && (!coverage[pose][v/4][u/4] || actors[i].layer || shapes[i].pose))continue;
        after_shape[i]=col;
        shapes[i]=(Shape){u,v,slot|(bg!=col?128:0),bg};
    }
    return 1;
}
