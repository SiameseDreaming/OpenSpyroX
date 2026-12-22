#include "coop_coop.h"
#include <string.h>
#ifdef XBOX_coop_HOST_TEST
#include <errno.h>
static int xbox_coop__post(sem_t *s) { return sem_post(s); }
static int xbox_coop__wait(sem_t *s) {
    int r;
    do { r=sem_wait(s); } while (r!=0 && errno==EINTR);
    return r;
}
static int xbox_coop__try(sem_t *s) { return sem_trywait(s); }
static void *xbox_coop__worker(void *ctx) {
    Xbox_coop_Coop *s=(Xbox_coop_Coop *)ctx;
    s->guest(s->guest_context);
    s->done=1;
    xbox_coop__post(&s->yielded_sem);
    return 0;
}
#else
static int xbox_coop__post(SDL_sem *s) { return SDL_SemPost(s); }
static int xbox_coop__wait(SDL_sem *s) { return SDL_SemWait(s); }
static int xbox_coop__try(SDL_sem *s) { return SDL_SemTryWait(s); }
static int xbox_coop__worker(void *ctx) {
    Xbox_coop_Coop *s=(Xbox_coop_Coop *)ctx;
    s->guest(s->guest_context);
    s->done=1;
    xbox_coop__post(s->yielded_sem);
    return 0;
}
#endif

void xbox_coop_coop_init(Xbox_coop_Coop *s) {
    /* The caller supplies raw storage, so no member can be examined before
       initialization. Call this only before start (or after worker join). */
    if (s) memset(s, 0, sizeof(*s));
}
int xbox_coop_coop_start(Xbox_coop_Coop *s, void (*guest)(void *), void *context) {
    if (!s || !guest || s->launched || s->joined) return 0;
    s->guest=guest;
    s->guest_context=context;
#ifdef XBOX_coop_HOST_TEST
    if (sem_init(&s->resume_sem,0,0)!=0) { ++s->start_errors; return 0; }
    if (sem_init(&s->yielded_sem,0,0)!=0) {
        sem_destroy(&s->resume_sem); ++s->start_errors; return 0;
    }
    s->launched=1;
    if (pthread_create(&s->thread,0,xbox_coop__worker,s)!=0) {
        s->launched=0;
        sem_destroy(&s->yielded_sem); sem_destroy(&s->resume_sem);
        ++s->start_errors; return 0;
    }
#else
    s->resume_sem=SDL_CreateSemaphore(0);
    s->yielded_sem=SDL_CreateSemaphore(0);
    if (!s->resume_sem || !s->yielded_sem) {
        if (s->resume_sem) SDL_DestroySemaphore(s->resume_sem);
        if (s->yielded_sem) SDL_DestroySemaphore(s->yielded_sem);
        s->resume_sem=s->yielded_sem=0;
        ++s->start_errors; return 0;
    }
    s->launched=1;
    s->thread=SDL_CreateThread(xbox_coop__worker,"SpyroGuest26",s);
    if (!s->thread) {
        s->launched=0;
        SDL_DestroySemaphore(s->yielded_sem);
        SDL_DestroySemaphore(s->resume_sem);
        s->yielded_sem=s->resume_sem=0;
        ++s->start_errors; return 0;
    }
#endif
    return 1;
}
static int x_live_park_thread(Xbox_coop_Coop *s) {
#ifdef XBOX_coop_HOST_TEST
    if (xbox_coop__post(&s->yielded_sem)!=0 || xbox_coop__wait(&s->resume_sem)!=0)
#else
    if (xbox_coop__post(s->yielded_sem)!=0 || xbox_coop__wait(s->resume_sem)!=0)
#endif
        {++s->handoff_errors;return 0;}
    return 1;
}
static uint64_t woke_actor;
static unsigned activeCycles_actor;
void xbox_coop_coop_yield(Xbox_coop_Coop *s) {
    if (!s || !s->launched || s->done) return;
#ifndef XBOX_coop_HOST_TEST
    beforePark_qa();
#endif
    if(woke_actor)activeCycles_actor+=(unsigned)(xbox_timing_read_tsc()-woke_actor);
    woke_actor=0;
    ++s->yielded_count;
    if(!x_live_park_thread(s))return;
    woke_actor=xbox_timing_read_tsc();
#if !defined(XBOX_coop_HOST_TEST) || defined(X_live_TEST_PROBE)
    pump_live();
#endif
}
#ifdef XBOX_coop_HOST_TEST
#include <time.h>
#endif
static int x_coop_poll(Xbox_coop_Coop *s,int timed) {
    int r;
    if (!s || !s->launched || s->paused) return 0;
#ifdef XBOX_coop_HOST_TEST
    if(timed){
        struct timespec until;
        if(clock_gettime(CLOCK_REALTIME,&until))return -1;
        until.tv_nsec+=timed==2?2000000L:8000000L;
        if(until.tv_nsec>=1000000000L){++until.tv_sec;until.tv_nsec-=1000000000L;}
        do {r=sem_timedwait(&s->yielded_sem,&until);} while(r && errno==EINTR);
        if(r && errno!=ETIMEDOUT)return -1;
    }else r=xbox_coop__try(&s->yielded_sem);
#else
    if(timed){
        r=SDL_SemWaitTimeout(s->yielded_sem,timed==2?2u:8u);
        if(r!=0 && r!=SDL_MUTEX_TIMEDOUT)return -1;
    }else r=xbox_coop__try(s->yielded_sem);
#endif
    if (r!=0) return 0;
    s->paused=1;
    if (s->done) {
#ifdef XBOX_coop_HOST_TEST
        pthread_join(s->thread,0);
        sem_destroy(&s->yielded_sem);
        sem_destroy(&s->resume_sem);
#else
        SDL_WaitThread(s->thread,0);
        SDL_DestroySemaphore(s->yielded_sem);
        SDL_DestroySemaphore(s->resume_sem);
        s->thread=0; s->yielded_sem=s->resume_sem=0;
#endif
        s->joined=1;
        s->launched=0;
        s->paused=0;
        ++s->finished_count;
        return 2;
    }
    return 1;
}
int xbox_coop_coop_poll(Xbox_coop_Coop *s) {return x_coop_poll(s,0);}
int xbox_coop_coop_resume(Xbox_coop_Coop *s) {
    if (!s || !s->launched || !s->paused || s->done) return 0;
    s->paused=0;
    ++s->resume_count;
#ifdef XBOX_coop_HOST_TEST
    if (xbox_coop__post(&s->resume_sem)!=0)
#else
    if (xbox_coop__post(s->resume_sem)!=0)
#endif
    { s->paused=1; --s->resume_count; ++s->handoff_errors; return 0; }
    return 1;
}
int xbox_coop_coop_running(const Xbox_coop_Coop *s) {
    return s && s->launched && !s->joined;
}
