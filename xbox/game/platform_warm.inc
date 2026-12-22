/* Only the game worker inspects the archive descriptors and touches the LRU.
 * The existing reader does one page and checksum at a time. A demand read
 * can take an in-flight page through the normal, checked fetch path. */
static struct {
    unsigned pcm[2],planned,done,head,track,raw_head;
    unsigned phase,level,count,next,pages[CACHE_PAGES_live-1];
} warm_live;
static unsigned warmed_live[CACHE_PAGES_live];
unsigned rescue_io_live[7]; /* requests, staged, demand hits, raw XA hits, PCM hints, busy polls, rejected */
static void harvest_live(void){
    if(!ahead_live.pending)return;
#ifdef XBOX_file_HOST_TEST
    if(sem_trywait(&ahead_live.done)){++rescue_io_live[5];return;}
#else
    if(WaitForSingleObject(ahead_live.done,0)!=WAIT_OBJECT_0){++rescue_io_live[5];return;}
#endif
    ahead_live.pending=0;
    if(!ahead_live.ok){++disk_live[3];return;}
    if(!ahead_live.warm){++disk_live[2];return;}
    unsigned slot=CACHE_PAGES_live;
    for(unsigned i=0;i<CACHE_PAGES_live;i++){
        if(age_live[i] && pages_live[i].page==ahead_live.page)return;
        if(current_page_live==pages_live+i)continue;
        if(slot==CACHE_PAGES_live || age_live[i]<age_live[slot])slot=i;
    }
    if(slot==CACHE_PAGES_live)return;
    if(age_live[slot])++storage_live[5];
    if(!++clock_live){memset(age_live,0,sizeof age_live);clock_live=1;}
    memcpy(pages_live+slot,&next_page_live,sizeof next_page_live);
    age_live[slot]=clock_live;
    warmed_live[slot]=1;
    ++rescue_io_live[1];
}
static uint32_t descriptor_live(const uint8_t *ram,unsigned addr){
    uint32_t word;
    memcpy(&word,ram+addr,4);
    return word;
}
static void plan_pages_live(uint64_t lba,uint32_t bytes,unsigned audio){
    if(!bytes)return;
    uint64_t end=lba+((uint64_t)bytes+2047)/2048;
    if(lba>=(uint64_t)SECTORS_live || end>SECTORS_live ||
       (audio?(lba<FIRST_live || end>LAST_live):(lba<LAST_live && end>FIRST_live))){
        ++rescue_io_live[6];return;
    }
    for(unsigned i=(unsigned)lba/16;i<=(end-1)/16 && warm_live.count<CACHE_PAGES_live-1;i++)
        warm_live.pages[warm_live.count++]=i;
}
static void plan_segment_live(uint64_t root,uint32_t offset,uint32_t bytes){
    if((offset&2047u) || bytes>0x200000u){++rescue_io_live[6];return;}
    plan_pages_live(root+offset/2048,bytes,0);
}
/* Resolve the same file, channel and sector type as the live XA reader.
 * The paused read head need not point at an audio sector. Retain the next
 * bank on this lane even when the head advances before CdlReadS. */
unsigned resume_info_live[8]; /* predicted LBA, banks, actual LBA/bank, history, sync LBA/bank */

static unsigned resume_sector_live(unsigned head,unsigned track){
    if(track>=48 || head<FIRST_live || head>=LAST_live)return 0;
    for(unsigned i=head;i<head+64 && i<LAST_live;i++){
        const uint8_t *h=subheader_live(i);
        if((h[3]&68)==68 && h[1]==1 && h[2]==(track&7))return h[4]==1?i:0;
    }
    return 0;
}
static void plan_resume_live(unsigned sector){
    unsigned at=(position_live(sector)-HEAD_live)/PCM_live;
    unsigned start=at&~(BANK_live-1u),next=start+BANK_live;
    warm_live.done=warm_live.planned=0;
    warm_live.pcm[warm_live.planned++]=start;
    if(next<ENTRIES_live && next/STRIDE_live==at/STRIDE_live)
        warm_live.pcm[warm_live.planned++]=next;
    memset(resume_info_live,0,sizeof resume_info_live);
    resume_info_live[0]=sector;resume_info_live[1]=start;
    resume_info_live[2]=warm_live.planned==2?next:UINT32_MAX;
    resume_left_live=4;
}
static void poll_resume_live(void){
    if(!audio_file_live || io_live.disabled)return;
    while(warm_live.done<warm_live.planned){
        unsigned start=warm_live.pcm[warm_live.done];
        /* Restoring the first bank overwrites the playback slot. If that
         * slot already holds our successor, preserve it in the restart
         * cache while the disk is idle. Never evict the first bank. */
        if(restart_live(start)>=0){
            ++warm_live.done;continue;
        }
        if(bank_count_live && start==bank_start_live){
            if(warm_live.done){
                int first=restart_live(warm_live.pcm[0]);
                if(first>=0 && replace_live%4==(unsigned)first)++replace_live;
                cache_bank_live(start,bank_count_live,bank_live,1);
                ++resume_io_live[0];
            }
            ++warm_live.done;continue;
        }
        if(io_live.pending && io_live.start!=start)retire_live();
        if(!io_live.pending){
            schedule_live(start);
            if(io_live.pending){io_live.rescue=1;++rescue_io_live[4];}
            return;
        }
        if(io_live.start!=start)return;
#ifdef XBOX_file_HOST_TEST
        if(sem_trywait(&io_live.done))return;
#else
        if(WaitForSingleObject(io_live.done,0)!=WAIT_OBJECT_0)return;
#endif
        io_live.pending=0;
        ++warm_live.done;
        if(!io_live.count){++prefetch_stats_live[3];++resume_io_live[2];continue;}
        cache_bank_live(start,io_live.count,io_live.dst,1);
        ++resume_io_live[0];++prefetch_stats_live[1];
    }
}
static void warm_rescue_live(SpyroMemory *m){
    _Static_assert(0x7a720+36*16<=SPYRO_RAM_SIZE,"rescue archive table");
    const uint8_t *r=m->ram;
    unsigned level=descriptor_live(r,0x75964),stage=descriptor_live(r,0x7705c);
    if(!session_live || level>=36 || stage>7)return;
    harvest_live();
    /* Snapshot only once per read group. The original stream may reuse
     * its space after a read. These are hints, never input to the game. */
    unsigned phase=stage<=1?1:stage<=4?2:3;
    if(warm_live.phase!=phase || warm_live.level!=level){
        /* The saved music position is available during dialogue. Keep its
         * PCM plan across the level-mesh restore, independently of raw pages. */
        if(phase!=3 || warm_live.phase!=2 || warm_live.level!=level){
            warm_live.planned=warm_live.done=warm_live.head=0;
            resume_left_live=0;
            memset(resume_info_live,0,sizeof resume_info_live);
            memset(resume_cost_live,0,sizeof resume_cost_live);
        }
        warm_live.raw_head=0;
        warm_live.phase=phase;warm_live.level=level;warm_live.count=warm_live.next=0;
        uint64_t root=(uint64_t)descriptor_live(r,0x76b90)+descriptor_live(r,0x7a720+16*level)/2048;
        if(phase==1){
            unsigned id=descriptor_live(r,0x77054);
            if(stage==0 && id<6)
                plan_segment_live(root,descriptor_live(r,0x76c20+8*id),descriptor_live(r,0x76c24+8*id));
        }else if(phase==2){
            /* Mirror the sector-rounded tail calculation in TickDragonRescueAssetStream. */
            unsigned sample=descriptor_live(r,0x77038),size=descriptor_live(r,0x76c04);
            if(descriptor_live(r,0x77064)==1 && sample<=0x80000 && size<=0x100000){
                unsigned tail=(sample+0x180f)&~2047u,skip=0x100000-tail;
                unsigned off=descriptor_live(r,0x76c00);
                if(size>skip && off<=UINT32_MAX-skip)plan_segment_live(root,off+skip,size-skip);
            }
            plan_segment_live(root,descriptor_live(r,0x76c10),descriptor_live(r,0x76c14));
        }
    }
    /* At RELOAD_LEVEL the drive can be idle for the entire dialogue.
     * Let the level restore pages get first use of the disk. Do not evict
     * those pages for raw XA until the game reaches LEVEL_MESHES. */
    if(stage>=3 && (stage>=4 || (!ahead_live.pending && warm_live.next==warm_live.count)) &&
       (!warm_live.planned || resume_left_live==4) && (descriptor_live(r,0x774b4)&0x40)){
        unsigned lba=descriptor_live(r,0x776b8),track=descriptor_live(r,0x774b0);
        if(track<48 && lba>=FIRST_live && lba<LAST_live){
            if(lba!=warm_live.head || track!=warm_live.track){
                warm_live.head=lba;warm_live.track=track;
                unsigned sector=resume_sector_live(lba,track);
                if(sector && sector!=resume_info_live[0]){
                    plan_resume_live(sector);
                    resume_cost_live[0]=stage;
                }
            }
            if(phase==3 && warm_live.planned && warm_live.raw_head!=lba){
                warm_live.raw_head=lba;
                warm_live.next=warm_live.count=0;
                unsigned remaining=LAST_live-lba;
                plan_pages_live(lba,(remaining<16?remaining:16)*2048,1);
            }
        }
    }
    poll_resume_live();
    if(ahead_live.pending || ahead_live.disabled)return;
    while(warm_live.next<warm_live.count){
        unsigned page=warm_live.pages[warm_live.next++];
        request_page_live(page,1);
        if(ahead_live.pending){++rescue_io_live[0];break;}
    }
}
