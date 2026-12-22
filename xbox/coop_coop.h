#ifndef OPENSPYROX_XBOX_COOP_COOP_H
#define OPENSPYROX_XBOX_COOP_COOP_H
#include <stdint.h>
#ifdef XBOX_coop_HOST_TEST
#include <pthread.h>
#include <semaphore.h>
#else
#include <SDL.h>
#endif

/* Xbox_coop: cooperative resume at a guest VSync import, not wasm trap/restart.
 * The guest owns its original native C stack on a dedicated thread.
 * The Xbox UI/pbkit runs exclusively on the main thread.
 * Once the worker is running, the host MUST NOT read or modify guest
 * RAM/VRAM/modules except while parked at the handoff or after join.
 * This is a diagnostic experiment; waits must remain bounded by Xbox_sync. */
typedef struct Xbox_coop_Coop {
#ifdef XBOX_coop_HOST_TEST
    pthread_t thread;
    sem_t resume_sem, yielded_sem;
#else
    SDL_Thread *thread;
    SDL_sem *resume_sem, *yielded_sem;
#endif
    void (*guest)(void *);
    void *guest_context;
    uint32_t yielded_count;
    uint32_t resume_count;
    uint32_t finished_count;
    uint32_t start_errors;
    uint32_t handoff_errors;
    int launched;
    int paused;
    int done;
    int joined;
    int auto_play;
} Xbox_coop_Coop;

/* Initialize once before launch; never call while a worker is active. */
void xbox_coop_coop_init(Xbox_coop_Coop *s);
int xbox_coop_coop_start(Xbox_coop_Coop *s, void (*guest)(void *), void *context);
/* Only call this from the guest worker. */
void xbox_coop_coop_yield(Xbox_coop_Coop *s);
/* Only the main thread may poll/resume/join. */
int xbox_coop_coop_poll(Xbox_coop_Coop *s);
int xbox_coop_coop_resume(Xbox_coop_Coop *s);
int xbox_coop_coop_running(const Xbox_coop_Coop *s);
#endif
