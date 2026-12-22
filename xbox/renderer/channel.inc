// Called immediately before actorRange_pause appends the next draw span.
static void channel_render(unsigned producer,unsigned entry){
    if(producer<PRIMARY_live || producer>SECONDARY_live || precision_live.producer!=producer ||
       precision_live.motion.disabled_native || !enabled_world)return;
    unsigned state=title_word(0x800757d8);
    if(state!=14 && state!=13)return;
    unsigned l=producer-PRIMARY_live,k=geo_pause[l].actors;
    if(k>=128)return;
    Channel_render *c=&channels_render[l][precision_live.motion.objects[l].bank][k];
    c->scene=state==13?256:256+title_word(0x8007566c);
    c->track=0;
    unsigned path=title_word(0x80075680),pool=title_word(0x80075828);
    if((path|pool|entry)&3 || path-0x80000000u>0x200000u-24 ||
       pool-0x80000000u>0x200000u-88 || entry-0x800712f4u>0xc00u-56 ||
       (entry-0x800712f4u)%56 || c->scene>259)return;
    unsigned actor=title_word(entry+52),count=title_word(path+12);
    if(actor<pool || actor-0x80000000u>0x200000u-88 || (actor-pool)%88)return;
    unsigned index=(actor-pool)/88;
    if(index>=count || index>=128 || path-0x80000000u>0x200000u-24-4*index)return;
    unsigned track=title_word(path+20+4*index);
    if(track-0x80000000u>0x200000u-4 || (track&3))return;
    unsigned pose=title_word(actor+60),frac=title_word(actor+64)&255;
    unsigned frame=(pose>>16)&255;
    if(frame>=60 || frac>=64)return;
    c->index=index;c->path=path;c->track=track;c->tick=title_word(path);
    c->phase=((pose&255)*60+frame)*64+frac;
    c->model=title_word(0x8007637c+4*index);
    c->serial=precision_live.motion.serial;
    if(!c->model)c->track=0;
}
