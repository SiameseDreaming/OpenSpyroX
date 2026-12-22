/* SPSC queue. The file thread owns disk writes, never the guest or GPU.
 * Each successful enqueue owns a copy until the flush finishes. */
enum { SLOTS_qa=16 };
typedef struct { const char *path; unsigned len; char bytes[2048]; } Job_qa;
static struct {
    Job_qa jobs[SLOTS_qa];
    SDL_sem *wake;
    SDL_Thread *thread;
    unsigned head,tail,stop,failed,peak,slow,written,full;
} disk_qa;

static int SDLCALL flush_qa(void *unused){
    (void)unused;
    for(;;){
        if(SDL_SemWait(disk_qa.wake)){__atomic_store_n(&disk_qa.failed,1,__ATOMIC_RELEASE);return 1;}
        unsigned i=disk_qa.tail;
        if(i==__atomic_load_n(&disk_qa.head,__ATOMIC_ACQUIRE)){
            if(__atomic_load_n(&disk_qa.stop,__ATOMIC_ACQUIRE))return 0;
            continue;
        }
        Job_qa *j=&disk_qa.jobs[i%SLOTS_qa];
        unsigned start=GetTickCount();
        /* If both attempts fail, preserve the last intact alternate file. */
        if(!write_save_live(j->path,j->bytes,j->len) && !write_save_live(j->path,j->bytes,j->len)){
            __atomic_store_n(&disk_qa.failed,1,__ATOMIC_RELEASE);
            return 1;
        }
        unsigned elapsed=GetTickCount()-start;
        if(elapsed>disk_qa.peak)disk_qa.peak=elapsed;
        disk_qa.slow+=elapsed>=80;
        disk_qa.written++;
        __atomic_store_n(&disk_qa.tail,i+1,__ATOMIC_RELEASE);
    }
}
static int queue_qa(const char *path,const char *src,unsigned n){
    if(n>sizeof disk_qa.jobs[0].bytes || __atomic_load_n(&disk_qa.failed,__ATOMIC_ACQUIRE))return 0;
    if(!disk_qa.thread){
        disk_qa.wake=SDL_CreateSemaphore(0);
        if(!disk_qa.wake)return 0;
        disk_qa.thread=SDL_CreateThread(flush_qa,"Trace_qa",NULL);
        if(!disk_qa.thread){SDL_DestroySemaphore(disk_qa.wake);return 0;}
    }
    unsigned i=disk_qa.head;
    /* Only the unattended campaign writes this queue. Give a transient
     * disk stall one bounded opportunity to clear without dropping the
     * alternating snapshot or incrementing the committed sequence early. */
    if(i-__atomic_load_n(&disk_qa.tail,__ATOMIC_ACQUIRE)>=SLOTS_qa){
        disk_qa.full++;
        unsigned start=GetTickCount();
        do {
            if(__atomic_load_n(&disk_qa.failed,__ATOMIC_ACQUIRE) ||
               GetTickCount()-start>=250u)return 0;
            SDL_Delay(1);
        } while(i-__atomic_load_n(&disk_qa.tail,__ATOMIC_ACQUIRE)>=SLOTS_qa);
    }
    Job_qa *j=&disk_qa.jobs[i%SLOTS_qa];
    memcpy(j->bytes,src,n);
    j->len=n;j->path=path;
    __atomic_store_n(&disk_qa.head,i+1,__ATOMIC_RELEASE);
    return !SDL_SemPost(disk_qa.wake);
}
static int drain_qa(void){
    if(!disk_qa.thread)return 0;
    __atomic_store_n(&disk_qa.stop,1,__ATOMIC_RELEASE);
    SDL_SemPost(disk_qa.wake);
    SDL_WaitThread(disk_qa.thread,NULL);
    SDL_DestroySemaphore(disk_qa.wake);
    disk_qa.thread=NULL;
    return !disk_qa.failed && disk_qa.written==disk_qa.head;
}
