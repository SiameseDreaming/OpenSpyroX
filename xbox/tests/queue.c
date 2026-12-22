/* Exercise the Xbox queue under contention using POSIX equivalents of SDL. */
#include <assert.h>
#include <semaphore.h>
#include <pthread.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#define SDLCALL
typedef sem_t SDL_sem;
typedef pthread_t SDL_Thread;
static sem_t wake,gate;
static pthread_t thread;
static int (*entry)(void *);
static void *start(void *p){return (void *)(intptr_t)entry(p);}
static SDL_Thread *SDL_CreateThread(int (*fn)(void *),const char *name,void *arg){
    entry=fn;assert(name && !pthread_create(&thread,0,start,arg));return &thread;
}
static SDL_sem *SDL_CreateSemaphore(unsigned n){assert(!sem_init(&wake,0,n));return &wake;}
#define SDL_DestroySemaphore sem_destroy
#define SDL_SemPost sem_post
#define SDL_SemWait sem_wait
#define SDL_WaitThread(t,r) assert(!pthread_join(*(t),r))
static _Thread_local unsigned ms;
static unsigned attempts,fail,release;
static void SDL_Delay(unsigned n);
static unsigned GetTickCount(void){return ms;}
static int write_save_live(const char *path,const char *src,unsigned n){
    if(!attempts)assert(!sem_wait(&gate));
    assert(n==2 && *path=='A'+(attempts%2) && src[0]=='0'+attempts);
    ms+=301;
    if(fail && attempts==1)return 0;
    attempts++;
    return 1;
}
#include "../game/queue.inc"
static void SDL_Delay(unsigned n){
    ms+=n;
    if(release && ms==20){
        assert(!sem_post(&gate));
        while(!__atomic_load_n(&disk_qa.tail,__ATOMIC_ACQUIRE)){}
    }
}
int main(int argc,char **argv){
    (void)argv;
    fail=argc==2;release=argc==3;
    assert(!sem_init(&gate,0,0));
    char data[2]={0};
    assert(!queue_qa("A",data,2049));
    for(unsigned i=0;i<SLOTS_qa;i++){
        data[0]='0'+i;
        assert(queue_qa(i%2?"B":"A",data,2));
    }
    data[0]='0'+SLOTS_qa;
    assert(queue_qa("A",data,2)==release);
    assert(ms==(release?20:250) && disk_qa.full==1);
    memset(data,0,2);
    if(!release)assert(!sem_post(&gate));
    assert(drain_qa()==!fail);
    assert(disk_qa.written==(fail?1:SLOTS_qa+release) && disk_qa.peak==301 && disk_qa.slow==attempts);
    assert(!sem_destroy(&gate));
    puts(fail?"PASS failed writer preserves previous file":"PASS delayed writer, queue bounds, FIFO and drain");
}
