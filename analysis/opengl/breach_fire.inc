// SPDX-License-Identifier: GPL-2.0-or-later
// Dates are animation ticks. Resolve only events already due, in order,
// so skipping a frame cannot make a newer source win a race.
enum { CELL_LIFE=48, CELL_BLAST=22 };
// Heat crosses the shared lintel only after two contiguous columns
// have lost both courses. A cold or isolated opening cannot transmit it.
static void heat_lintel(Partial *s,int kind){
    for(int side=0;side<2;side++){
        unsigned block=0x1bu<<side;
        int k=side?3:5;
        if((s->burnt&block)!=block || (s->planned&(1u<<k)))continue;
        Uint32 latest=s->ignited[4];
        for(int j=0;j<6;j++)if((block&(1u<<j)) && (Sint32)(s->ignited[j]-latest)>0)
            latest=s->ignited[j];
        int lead=kind==W_GLASS?12:kind==W_STONE?16:20;
        Uint32 due=latest+lead*256;
        if(due-s->ignited[4]+3*256>=CELL_LIFE*256)continue;
        plan_cell(s,k,due,!side,lead);
        s->weakened|=1u<<k;
    }
}
// A torn service trunk lets sustained heat reach a closed room along
// the same storey. Keep separate feed times, never wrap a corner or
// convert this secondary flame into a new explosive source.
static void conduit_heat(Partial *s,Uint32 now,int kind){
    if(!s->duct || kind==W_METAL)return;
    for(int k=0;k<6;k++){
        if(s->planned&(1u<<k))continue;
        Uint32 earliest=now;
        int source=-1;
        for(int j=0;j<6;j++){
            if(j/3!=k/3 || abs(j-k)!=1 || !(s->burnt&(1u<<j)))continue;
            Uint32 start=s->ignited[j];
            if((Sint32)(s->duct_at-start)>0)start=s->duct_at;
            Uint32 feed=start+(kind==W_GLASS?18:26)*256;
            if(feed-s->ignited[j]+9*256>=CELL_LIFE*256)continue;
            if((Sint32)(feed-earliest)>0)continue;
            earliest=feed;source=j;
        }
        if(source<0)continue;
        plan_cell(s,k,earliest+6*256,source<k,6);
        s->weakened|=1u<<k;
        s->transmitted|=1u<<k;
    }
}
static void spread_heat(Partial *s,Uint32 now,int kind){
    for(int pass=0;pass<6;pass++){
        heat_lintel(s,kind);
        conduit_heat(s,now,kind);
        int next=-1;
        Uint32 earliest=now;
        for(int k=0;k<6;k++){
            if(s->burnt&(1u<<k))continue;
            int vertical=(k+3)%6;
            for(int j=0;j<6;j++){
                if(!(s->burnt&(1u<<j)))continue;
                int across=j/3==k/3 && abs(j-k)==1;
                if(!across && j!=vertical)continue;
                Uint32 start=s->ignited[j];
                if(!(s->planned&(1u<<k))){
                    if(!across || !(s->burnt&(1u<<vertical)))continue;
                    Uint32 other=s->ignited[vertical];
                    int delay=kind==W_GLASS?24:kind==W_METAL?32:28;
                    if(abs((Sint32)(start-other))>(CELL_LIFE-delay)*256)continue;
                    plan_cell(s,k,((Sint32)(start-other)>0?start:other)+delay*256,j<k,delay);
                    s->weakened|=1u<<k;
                }
                Uint32 at=start+256*(across?15:k>j?9:19);
                if((Sint32)(at-s->due[k])<3*256)at=s->due[k]+3*256;
                if(at-start>=CELL_LIFE*256 || (Sint32)(at-earliest)>0)continue;
                next=k;earliest=at;
            }
        }
        if(next<0)break;
        s->burnt|=1u<<next;
        s->ignited[next]=earliest;
    }
}
static void ignite_planned(Partial *s,Uint32 now){
    if(s->fuel && !s->burnt && (Sint32)(now-s->ignition)>=0){
        int k=s->fuel-1;
        s->sources=s->burnt=1u<<k;
        s->ignited[k]=s->ignition;
        // The beam above the first opening sags before the upper row
        // ignites. Subsequent panels use the normal shared-edge rules.
        if(k<3 && !(s->planned&(1u<<(k+3)))){
            plan_cell(s,k+3,s->ignition+17*256,k==2,12);
            s->weakened|=1u<<(k+3);
        }
    }
}
static void heat_face(Partial *s,PanelPoint *centres,int kind,Uint32 now){
    ignite_planned(s,now);
    for(int i=0;i<64;i++){
        Pulse e=pulses[i];
        if(e.profile==ELECTRIC || e.depth || (s->fuel && e.kind==BURST_FX))continue;
        if((e.kind!=FIRE_FX && e.kind!=BURST_FX) || now-e.birth>=(Uint32)e.life)continue;
        float best=180*180;
        int source=-1;
        for(int k=0;k<6;k++){
            if(!(s->planned&(1u<<k)) || (Sint32)(e.birth-s->due[k])<0)continue;
            float x=e.x-centres[k].x,y=e.y-centres[k].y,z=e.z-centres[k].z;
            float d=x*x+y*y+z*z;
            if(d<best){source=k;best=d;}
        }
        if(source<0 || (s->burnt&(1u<<source)))continue;
        s->sources|=1u<<source;
        s->burnt|=1u<<source;
        s->ignited[source]=e.birth;
    }
    if(s->burnt)spread_heat(s,now,kind);
}
static int secondary_ready(const Partial *s,int k,float blast){
    return s->fuel==k+1 && s->depth<2 && blast>=0 && blast<.5f;
}
static float vent_cell(Partial *s,int k,int face,int kind,PanelPoint pos,float nx,float nz){
    unsigned bit=1u<<k,key=mix_citizen(37u*face+k);
    float age=(render_anim_turn-s->ignited[k])/256.f;
    float heat=SDL_clamp(age/5,0.f,1.f)*SDL_clamp((CELL_LIFE-age)/16,0.f,1.f);
    float blast=(s->sources&bit)?(age-CELL_BLAST)/12:-1;
    if(blast>=0 && !(s->ejected&bit)){
        s->ejected|=bit;
        // One finite secondary charge per hot facade. Never replay an
        // expired explosion when the camera revisits the building.
        if(secondary_ready(s,k,blast)){
            unsigned before=fx_cursor;
            typed_pulse(BURST_FX,-100000-face,pos.x+nx*54,pos.y,pos.z+nz*54,18,30,INCENDIARY);
            if(fx_cursor!=before){
                Pulse *child=&pulses[before%64];
                child->power=s->depth?.61f:.85f;
                child->depth=s->depth+1;
                child->birth=s->ignited[k]+CELL_BLAST*256;
            }
        }
        unsigned slot=spall_cursor++%32;
        Scar shard={pos,65536u+face,s->version,key,s->owner,kind,5,s->ignited[k]+CELL_BLAST*256,0,0};
        spall[slot]=(Spall){shard,nx,nz,1};
        memset(loose+SCAR_CHIPS+slot*13,0,13*sizeof *loose);
    }
    if(age<CELL_LIFE+48 && vent_count<6)
        vents[vent_count++]=(Vent){pos,nx,nz,age,heat,blast,key,s->owner,CELL_LIFE};
    if(heat>.05f && interiors.count<4)
        interiors.lights[interiors.count++]=(SurfaceLamp){pos.x,pos.y,pos.z,heat*(94+13*sinf(age)),-1};
    return 1+SDL_min(age,512.f);
}
