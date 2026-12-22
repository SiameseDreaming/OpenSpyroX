/* One speculative read at a time. The guest still owns every cursor and all
 * cache metadata. Only the disk handle and a private destination are lent to
 * the worker, and the next physical operation joins the request first. */
static struct {
    unsigned live,disabled,pending,stop,page,ok,warm;
#ifdef XBOX_file_HOST_TEST
    pthread_t thread;
    sem_t request,done;
#else
    HANDLE thread,request,done;
#endif
} ahead_live;
static Block_live next_page_live __attribute__((aligned(4096)));
static int read_page_live(FILE *f,unsigned num,Block_live *dst){
    return f && num<PAGES_live && read_at_live(f,HEAD_live+num*BLOCK_live,dst,BLOCK_live) &&
        dst->page==num && dst->checksum==check_live((uint8_t *)dst+256,BLOCK_live-256);
}
#ifdef XBOX_file_HOST_TEST
#define PAGE_WAIT_live(signal) wait_bank_live(&ahead_live.signal)
#define PAGE_POST_live(signal) sem_post(&ahead_live.signal)
static void *ahead_loop_live(void *arg){
#else
#define PAGE_WAIT_live(signal) WaitForSingleObject(ahead_live.signal,INFINITE)
#define PAGE_POST_live(signal) SetEvent(ahead_live.signal)
static DWORD __stdcall ahead_loop_live(void *arg){
#endif
    (void)arg;
    for(;;){
        PAGE_WAIT_live(request);
        if(ahead_live.stop)return 0;
        ahead_live.ok=read_page_live(session_live,ahead_live.page,&next_page_live);
        PAGE_POST_live(done);
    }
}
static int start_ahead_live(void){
#ifdef XBOX_file_HOST_TEST
    if(sem_init(&ahead_live.request,0,0))return 0;
    if(!sem_init(&ahead_live.done,0,0)){
        if(!pthread_create(&ahead_live.thread,NULL,ahead_loop_live,NULL))return 1;
        sem_destroy(&ahead_live.done);
    }
    sem_destroy(&ahead_live.request);
#else
    ahead_live.request=CreateEvent(NULL,FALSE,FALSE,NULL);
    ahead_live.done=CreateEvent(NULL,FALSE,FALSE,NULL);
    if(ahead_live.request && ahead_live.done){
        ahead_live.thread=CreateThread(NULL,65536,ahead_loop_live,NULL,0,NULL);
        if(ahead_live.thread)return 1;
    }
    if(ahead_live.request)CloseHandle(ahead_live.request);
    if(ahead_live.done)CloseHandle(ahead_live.done);
#endif
    return 0;
}
static void close_ahead_live(void){
    if(ahead_live.live){
        if(ahead_live.pending)PAGE_WAIT_live(done);
        ahead_live.stop=1;
        PAGE_POST_live(request);
#ifdef XBOX_file_HOST_TEST
        pthread_join(ahead_live.thread,NULL);
        sem_destroy(&ahead_live.request);
        sem_destroy(&ahead_live.done);
#else
        PAGE_WAIT_live(thread);
        CloseHandle(ahead_live.thread);
        CloseHandle(ahead_live.done);
        CloseHandle(ahead_live.request);
#endif
    }
    memset(&ahead_live,0,sizeof ahead_live);
}
static void request_page_live(unsigned num,unsigned warm){
    if(!session_live || ahead_live.pending || ahead_live.disabled || num>=PAGES_live ||
       (!warm && num>=FIRST_live/16 && num<(LAST_live+15)/16))return;
    for(unsigned i=0;i<CACHE_PAGES_live;i++)if(age_live[i] && pages_live[i].page==num)return;
    if(!ahead_live.live){
        if(!start_ahead_live()){ahead_live.disabled=1;++disk_live[4];return;}
        ahead_live.live=1;
    }
    ahead_live.warm=warm;
    ahead_live.page=num;
    ahead_live.pending=1;
    ++disk_live[0];
    PAGE_POST_live(request);
}
static void predict_page_live(unsigned num){request_page_live(num,0);}
static int fetch_page_live(FILE *f,unsigned num,Block_live *dst){
    if(f==session_live && ahead_live.pending){
        PAGE_WAIT_live(done);
        ahead_live.pending=0;
        if(!ahead_live.ok)++disk_live[3];
        else if(ahead_live.page!=num)++disk_live[2];
        else{
            memcpy(dst,&next_page_live,sizeof *dst);
            ++disk_live[1];
            return 1;
        }
    }
    return read_page_live(f,num,dst);
}
#undef PAGE_POST_live
#undef PAGE_WAIT_live
