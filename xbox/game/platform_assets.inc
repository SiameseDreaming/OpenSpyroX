#include "../native_assets.h"
/* One cooperative worker, independent virtual cursors and a bounded read-only pack cache. */
typedef struct { unsigned active,pos; } Cursor_live;
static Cursor_live cursors_live[8];
static FILE *audio_file_live,*page_file_live;
#include "../direct_direct.h"
enum { CACHE_PAGES_live=32 };
static Block_live pages_live[CACHE_PAGES_live] __attribute__((aligned(4096)));
static Block_live *current_page_live=pages_live;
#define disc_page_live (*current_page_live)
static unsigned age_live[CACHE_PAGES_live],clock_live;
static FILE *session_live;
static char path_live[MAX_GUEST_PATH];
unsigned storage_live[6]; /* physical opens, reused handles, page revisits, hints, restarts, replacements */
#include "../host-build/asset_index.inc"
#include "platform_paths.inc"
#include "../native_flame.h"
#ifdef X_live_SHARED_FLAME
Flame_live ribbon_live;
#endif
unsigned flame_ready_live;
/* Before any guest reads or asynchronous hints, borrow one cold cache
 * block. The guest has an independent cursor. Never retry during play. */
static int read_flame_live(FILE *f,Block_live *scratch){
    unsigned last=UINT32_MAX;
    for(unsigned i=0;i<=64;i++){
        unsigned sector=FLAME_LBA_live+(i<64?i:FLAME_PAL_live/2048);
        unsigned page=sector/16;
        if(page!=last){
            if(page>=PAGES_live || fseek(f,HEAD_live+page*BLOCK_live,SEEK_SET) ||
               fread(scratch,BLOCK_live,1,f)!=1 || scratch->page!=page ||
               check_live((const uint8_t *)scratch+256,BLOCK_live-256)!=scratch->checksum)
                return 0;
            last=page;
        }
        const uint8_t *src=scratch->data[sector%16];
        if(i==64)memcpy(ribbon_live.palette,src+FLAME_PAL_live%2048,32);
        else{
            memcpy(ribbon_live.rows[2*i],src+704,16);
            memcpy(ribbon_live.rows[2*i+1],src+1728,16);
        }
    }
    return check_live(&ribbon_live,sizeof ribbon_live)==FLAME_HASH_live;
}
unsigned disk_live[9]; /* issued, used, missed, invalid, disabled, filtered windows,
                        filtered sectors, level hints and consumed hints */
#include "platform_prefetch.inc"
#include "platform_read_ahead.inc"
static const uint8_t *subheader_live(unsigned lba);
#include "platform_warm.inc"
static unsigned last_sector_live=UINT32_MAX;
unsigned stream_stats_live[9];
unsigned asset_stats_live[9]; /* opens, pages, hits, sectors, PCM, history, damaged, banks, unavailable */
static int header_live(FILE *f,unsigned audio){
    static Header_live head;
    Header_live *h=&head;

    return f && !fseek(f,0,SEEK_END) && ftell(f)==(long)length_live(audio) &&
        !fseek(f,0,SEEK_SET) && fread(h,HEAD_live,1,f)==1 && h->magic==0x38373158 &&
        h->version==1 && h->kind==audio && h->length==length_live(audio) &&
        !memcmp(h->sha,disc_live,32);
}
/* Only the cooperative guest owns these streams. File handles visible
 * to the guest remain independent, including EOF and seek position. */
static void release_pack_live(void){
    close_ahead_live();
    resume_left_live=0;warm_live.phase=0;memset(warmed_live,0,sizeof warmed_live);
    last_sector_live=UINT32_MAX;
    close_banks_live();
    if(audio_file_live)fclose(audio_file_live);
    if(session_live)fclose(session_live);
    audio_file_live=session_live=page_file_live=NULL;
    memset(age_live,0,sizeof age_live);
    clock_live=0;
}
static char *leaf_live(char *path){
    char *name=path;
    for(char *s=path;*s;s++)if(*s=='/' || *s=='\\')name=s+1;
    return name;
}
static int data_name_live(const char *name){
    return !strcmp(name,"Data.pak") || !strcmp(name,"Data178.pak");
}
/* The cue can still refer to the old name after an in-place FTP rename.
 * Keep both opens in the requested directory and reuse the resolved stream. */
static FILE *resolve_live(char *path,const char *mode){
    char *name=leaf_live(path);
    if(!data_name_live(name))return fopen(path,mode);
    strcpy(name,"Data.pak");
    if(session_live && !strcmp(path,path_live))return session_live;
    FILE *f=fopen(path,mode);
    if(f || (size_t)(name-path)>MAX_GUEST_PATH-sizeof "Data178.pak")return f;
    strcpy(name,"Data178.pak");
    return session_live && !strcmp(path,path_live)?session_live:fopen(path,mode);
}
static int attach_live(unsigned fd,FILE *f,char *path){
    const char *name=leaf_live(path);
    if(!data_name_live(name))return 1;
    if(f==session_live){
        ++storage_live[1];
        ++packed_open_live;++asset_stats_live[0];
        cursors_live[fd]=(Cursor_live){1,0};
        return 1;
    }
    if(!header_live(f,0)){++asset_stats_live[6];return 0;}
    if(!packed_open_live){
        char sibling[256];
        size_t n=(size_t)(name-path);
        if(n>sizeof sibling-sizeof "Audio178.pak")return 0;
        memcpy(sibling,path,n);strcpy(sibling+n,"Audio.pak");
        if(session_live)release_pack_live();
        session_live=f;strcpy(path_live,path);++storage_live[0];
        static unsigned tried;
        if(!tried){
            tried=1;
            if(tour_data_live.selected)tour_data_live.ready=load_paths_live(f,pages_live);
            flame_ready_live=read_flame_live(f,pages_live);
            if(!flame_ready_live)memset(&ribbon_live,0,sizeof ribbon_live);
        }
        audio_file_live=fopen(sibling,"rb");
        if(!audio_file_live){
            strcpy(sibling+n,"Audio178.pak");
            audio_file_live=fopen(sibling,"rb");
        }
        if(!header_live(audio_file_live,1)){
            if(audio_file_live)fclose(audio_file_live);
            audio_file_live=NULL;++asset_stats_live[8];
        }
        bank_count_live=0;
    }
    ++packed_open_live;++asset_stats_live[0];
    cursors_live[fd]=(Cursor_live){1,0};
    return 1;
}
static void detach_live(unsigned fd,FILE *f){
    if(!cursors_live[fd].active)return;
    cursors_live[fd]=(Cursor_live){0,0};
    --packed_open_live;
    if(f!=session_live && f==page_file_live)page_file_live=NULL;
}
static void hint_live(unsigned pos);
static int seek_live(Cursor_live *c,int32_t off,int whence){
    int64_t base=whence==SEEK_SET?0:whence==SEEK_CUR?c->pos:TOTAL_live;
    int64_t pos=base+off;
    if(pos<0 || pos>INT32_MAX)return -1;
    c->pos=(unsigned)pos;
    if(whence==SEEK_SET && !((unsigned)pos%RAW_live))hint_live((unsigned)pos/RAW_live);
    return 0;
}
static int page_load_live(FILE *f,unsigned num){
    if(num>=PAGES_live)return 0;
    if(page_file_live==f && disc_page_live.page==num){++asset_stats_live[2];return 1;}
    page_file_live=NULL;
    /* Keep the immediately adjacent sector path above O(1). Only search
     * on page changes. Never share entries with another backed stream. */
    unsigned victim=0;
    if(!++clock_live){memset(age_live,0,sizeof age_live);clock_live=1;}
    if(f==session_live){
        for(unsigned i=0;i<CACHE_PAGES_live;i++){
            if(age_live[i] && pages_live[i].page==num){
                if(warmed_live[i]){
                    ++rescue_io_live[2];
                    if(num>=FIRST_live/16 && num<(LAST_live+15)/16)++rescue_io_live[3];
                    warmed_live[i]=0;
                }
                current_page_live=pages_live+i;
                age_live[i]=clock_live;page_file_live=f;
                ++storage_live[2];++asset_stats_live[2];return 1;
            }
            if(age_live[i]<age_live[victim])victim=i;
        }
    }
    if(age_live[victim])++storage_live[5];
    age_live[victim]=0;warmed_live[victim]=0;
    current_page_live=pages_live+victim;
    if(!fetch_page_live(f,num,&disc_page_live)){
        ++asset_stats_live[6];return 0;
    }
    if(f==session_live)age_live[victim]=clock_live;
    ++asset_stats_live[1];page_file_live=f;return 1;
}
static unsigned read_live(FILE *f,Cursor_live *c,uint8_t *out,unsigned len){
    unsigned copied=0;

    if(len==RAW_live && c->pos<TOTAL_live && !(c->pos%RAW_live)){
        unsigned sector=c->pos/RAW_live,j=sector%16;
        if(!page_load_live(f,sector/16))return 0;
        if(f==session_live){
            if(j==1 && sector==last_sector_live+1u &&
               (sector<FIRST_live || sector>=LAST_live))predict_page_live(sector/16+1);
            last_sector_live=sector;
        }
        memcpy(out,disc_page_live.extra[j],24);
        memcpy(out+24,disc_page_live.data[j],2048);
        memcpy(out+2072,disc_page_live.extra[j]+24,280);
        c->pos+=RAW_live;
        ++asset_stats_live[3];
        return RAW_live;
    }
    while(copied<len && c->pos<TOTAL_live){
        unsigned sector=c->pos/RAW_live,j=sector%16,k=c->pos%RAW_live;
        if(!page_load_live(f,sector/16))break;
        /* Contiguous 32 KiB user data and a side area for raw headers and ECC. */
        const uint8_t *src;
        unsigned n;
        if(k<24){src=disc_page_live.extra[j]+k;n=24-k;}
        else if(k<2072){src=disc_page_live.data[j]+(k-24);n=2072-k;}
        else{src=disc_page_live.extra[j]+24+(k-2072);n=2352-k;}
        if(n>len-copied)n=len-copied;
        memcpy(out+copied,src,n);copied+=n;c->pos+=n;
    }
    return copied;
}
/* Each bank contains up to 16 consecutive records in Audio178's lane-major order.
 * Compare all headers (including source-sector hashes) to the verified pack
 * and check each selected PCM payload before publishing it to the guest. */
static const Audio_live *sample_bank_live(unsigned lba){
    if(!audio_file_live || lba<FIRST_live || lba>=LAST_live)return NULL;
    unsigned at=(position_live(lba)-HEAD_live)/PCM_live;
    if(at-bank_start_live>=bank_count_live){
        unsigned start=at&~(BANK_live-1u);
        if(!bank_count_live || start!=bank_start_live+bank_count_live)++stream_stats_live[3];
#ifndef XBOX_file_HOST_TEST
        uint64_t begin=xbox_timing_read_tsc();
#endif
        unsigned sync_before=prefetch_stats_live[4];
        unsigned count=take_bank_live(start);
        if(resume_left_live && prefetch_stats_live[4]!=sync_before){
            resume_info_live[6]=lba;resume_info_live[7]=start;
        }
#ifndef XBOX_file_HOST_TEST
        uint64_t elapsed=xbox_timing_read_tsc()-begin;
        xbox_wrapped_profiler_add(X_wrapped_FILE_IO,elapsed);
        unsigned us=(unsigned)(elapsed/733u);
        stream_stats_live[6]+=us;
        if(us>stream_stats_live[7])stream_stats_live[7]=us;
        if(us>=16000)++stream_stats_live[8];
#endif
        if(!count){bank_count_live=0;return NULL;}
        ++asset_stats_live[7];bank_start_live=start;bank_count_live=count;
    }else ++stream_stats_live[2];
    const Audio_live *a=&bank_live[at-bank_start_live];
    if(a->lba!=lba || a->checksum!=check_live((const uint8_t*)a+12,PCM_live-12)){
        bank_count_live=0;
        return NULL;
    }
    return a;
}
static const uint8_t *subheader_live(unsigned lba){
    unsigned lo=0,hi=sizeof runs_live/sizeof runs_live[0];
    while(lo+1<hi){
        unsigned mid=(lo+hi)/2;
        if(runs_live[mid].first<=lba)lo=mid;else hi=mid;
    }
    return runs_live[lo].lane[lba%8];
}
/* A CdlReadS/ReadN seek happens before the first mixer demand. Use the
 * current track filter only as a prediction. No guest position or PCM
 * state changes here, even if the title changes filters after seeking. */
static void hint_live(unsigned start){
    SpyroMemory *m=x_direct_memory;
    if(!audio_file_live || start<FIRST_live || start>=LAST_live || !m || !m->module ||
       m->module_size<147598 || m->module_size>SPYRO_MODULE_LIMIT)return;
    const uint8_t *mod=m->module;
    if(!(mod[78728]&64))return;
    for(unsigned lba=start;lba<start+64 && lba<LAST_live;lba++){
        const uint8_t *h=subheader_live(lba);
        if((h[3]&68)!=68 || ((mod[78728]&8) &&
           (h[1]!=mod[147596] || h[2]!=mod[147597])))continue;
        if(h[4]!=1)return;
        unsigned at=(position_live(lba)-HEAD_live)/PCM_live;
        unsigned bank=at&~(BANK_live-1u);
        if(at-bank_start_live<bank_count_live || restart_live(bank)>=0)return;
        if(io_live.pending && io_live.start!=bank)retire_live();
        if(!io_live.pending){
            schedule_live(bank);
            if(io_live.pending)++storage_live[3];
        }
        return;
    }
}
/* LSTREAM_SELECT_LEVEL has installed the index before READ_HEADER.
 * Look up the same music table used by LSTREAM_FINALIZE. Hints never change
 * filters, stream position, playback history or the active PCM slot. */
void forecast_live(void){
    SpyroMemory *m=x_direct_memory;
    if(!m || !m->ram || !m->module || m->module_size<147596 || m->module_size>SPYRO_MODULE_LIMIT)return;
    _Static_assert(0x77638<=SPYRO_RAM_SIZE,"level audio tables");
    uint32_t state,phase,level,track,lba,active;
    memcpy(&state,m->ram+0x757d8,4);
    if(state==8){warm_rescue_live(m);return;}
    warm_live.phase=0;
    if(state!=1 || !audio_file_live)return;
    memcpy(&phase,m->ram+0x75864,4);
    if(phase<3 || phase>13)return;
    memcpy(&level,m->ram+0x75964,4);
    if(level>=36)return;
    memcpy(&track,m->ram+0x6ef9c+4*level,4);
    if(track>=48)return;
    memcpy(&lba,m->ram+0x774b8+8*track,4);
    if(lba<FIRST_live || lba>LAST_live-8 || lba%8)return;
    lba+=track%8;
    const uint8_t *h=subheader_live(lba);
    if(h[1]!=1 || h[2]!=track%8 || (h[3]&68)!=68 || h[4]!=1)return;
    unsigned at=(position_live(lba)-HEAD_live)/PCM_live,start=at&~(BANK_live-1u);
    if(at-bank_start_live<bank_count_live || restart_live(start)>=0)return;
    memcpy(&active,m->module+131464+16128,4);
    if(active)return;
    if(io_live.pending && io_live.start!=start)retire_live();
    if(!io_live.pending){
        schedule_live(start);
        if(io_live.pending){io_live.forecast=1;++disk_live[7];}
    }
}
/* Entry is immediately before the translated XA refill. No guest state
 * or virtual file offset changes until the complete candidate is valid. */
int stream_live(uint8_t *module,unsigned dst,unsigned budget){
    static const int32_t expected[8]={0,60,115,98,0,0,-52,-55};
    if(!module || !audio_file_live || !budget || budget>64 || (dst&15) ||
       !xbox_memory_guest_valid(dst,RAW_live))return 0;
    uint8_t *stack=xbox_memory_guest_checked(dst,RAW_live);
    if(!stack || ((uintptr_t)stack<(uintptr_t)module+167032 &&
       (uintptr_t)stack+RAW_live>(uintptr_t)module))return 0;
    unsigned handle;
    memcpy(&handle,module+148176,4);
    if(!handle || handle>8 || !cursors_live[handle-1].active)return 0;
    Cursor_live *cursor=&cursors_live[handle-1];
    unsigned start=cursor->pos/RAW_live;
    if(cursor->pos%RAW_live || start<FIRST_live || start>=LAST_live ||
       memcmp(module+5248,expected,32))return 0;
    uint8_t *xa=module+131464;
    for(unsigned n=0;n<budget && start+n<LAST_live;n++){
        unsigned lba=start+n;
        const uint8_t *hdr=subheader_live(lba);
        if((hdr[3]&68)!=68)continue;
        if((module[78728]&8) && (xa[16132]!=hdr[1] || xa[16133]!=hdr[2]))continue;
        if(hdr[4]!=1){++stream_stats_live[4];return 0;}
        unsigned tracked=resume_left_live;
        if(tracked==4){
            for(unsigned i=0;i<warm_live.planned;i++){
                unsigned start=warm_live.pcm[i];
                if((!i && bank_count_live && start==bank_start_live) || restart_live(start)>=0)
                    resume_cost_live[1]|=1u<<i;
            }
            resume_info_live[3]=lba;
            resume_info_live[4]=((position_live(lba)-HEAD_live)/PCM_live)&~(BANK_live-1u);
        }
        const Audio_live *a=sample_bank_live(lba);
        if(resume_left_live)--resume_left_live;
        if(!a){++asset_stats_live[6];++stream_stats_live[5];return 0;}
        if(memcmp(xa+16148,a->before,16)){
            /* The raw decoder must rebuild its predictor. It will need
             * the next lane record just as it would on a PCM hit. */
            if(tracked)resume_info_live[5]=lba;
            queue_bank_live(lba);
            ++asset_stats_live[5];++stream_stats_live[5];return 0;
        }
        /* Same final GetlocL record and absolute sector as the guest loop.
         * The skipped sector payload is private decoder scratch. */
        uint32_t current;
        memcpy(&current,xa+16184,4);
        current+=n;
        memcpy(module+167020,&current,4);
        memcpy(module+167024,hdr,5);
        memcpy(stack+15,hdr,5);
        ++current;memcpy(xa+16184,&current,4);
        memcpy(xa,a->samples,sizeof a->samples);
        memcpy(xa+16148,a->after,16);
        cursor->pos=(lba+1)*RAW_live;
        ++asset_stats_live[4];++stream_stats_live[0];stream_stats_live[1]+=n+1;
        queue_bank_live(lba);
        return 1;
    }
    /* A completely filtered window is exactly one silent sector in PsyZ.
     * Keep the original memory_fill, count and ring update in translated
     * code. If the window runs off the verified index, let fread handle it. */
    if(budget<=LAST_live-start){
        const uint8_t *last=subheader_live(start+budget-1);
        uint32_t current;
        memcpy(&current,xa+16184,4);
        current+=budget-1;
        memcpy(module+167020,&current,4);
        memcpy(module+167024,last,5);
        memcpy(stack+15,last,5);
        ++current;memcpy(xa+16184,&current,4);
        cursor->pos=(start+budget)*RAW_live;
        ++disk_live[5];disk_live[6]+=budget;stream_stats_live[1]+=budget;
        return 2;
    }
    ++stream_stats_live[4];return 0;
}
