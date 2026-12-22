enum { BLOCK_film=1024, QUEUE_film=16, RATE_film=48000, DEVICE_film=3,
       PAGES_film=QUEUE_film+DEVICE_film };
static struct {
    unsigned active,head,tail,stamp,base;
} song_film;
#ifndef CD_FILM_disc
#include "read.h"
#endif
/* Each descriptor references exactly one locked page, like the AC97 tables.
 * No physical contiguity between pages is required. Keep them for device life. */
static uint32_t pages_soundtrack[PAGES_film][BLOCK_film] __attribute__((aligned(4096)));
_Static_assert(sizeof pages_soundtrack[0]==4096,"film DMA page");
static void prepare_soundtrack(void){
#ifndef HOST_soundtrack
    static int locked;
    if(!locked){
        MmLockUnlockBufferPages(pages_soundtrack,sizeof pages_soundtrack,FALSE);
        locked=1;
    }
#endif
    /* On immediate replay, the last three submitted pages can still be live.
     * Continue the physical ring even as the song cursor resets to zero. */
    song_film.base=(song_film.base+song_film.tail)%PAGES_film;
}
static uint32_t *page_soundtrack(unsigned block){
    return pages_soundtrack[(song_film.base+block)%PAGES_film];
}
#ifndef CD_FILM_disc
static void fill_film(FILE *file,unsigned blocks){
    while(song_film.head<blocks &&
          song_film.head-__atomic_load_n(&song_film.tail,__ATOMIC_ACQUIRE)<QUEUE_film){
        read_soundtrack(file,song_film.head,page_soundtrack(song_film.head));
        __asm__ __volatile__("sfence" ::: "memory");
        __atomic_store_n(&song_film.head,song_film.head+1,__ATOMIC_RELEASE);
    }
}
#endif
static unsigned empty_soundtrack,late_soundtrack;
static unsigned char *filmBlock_soundtrack(void *silence,unsigned gap){
    if(gap>=32)__atomic_add_fetch(&late_soundtrack,1,__ATOMIC_RELAXED);
    unsigned tail=song_film.tail;
    if(tail==__atomic_load_n(&song_film.head,__ATOMIC_ACQUIRE)){
        __atomic_add_fetch(&empty_soundtrack,1,__ATOMIC_RELAXED);
        memset(silence,0,sizeof pages_soundtrack[0]);
        __asm__ __volatile__("sfence" ::: "memory");
        return silence;
    }
    unsigned char *page=(unsigned char *)page_soundtrack(tail);
    __atomic_store_n(&song_film.stamp,GetTickCount(),__ATOMIC_RELAXED);
    __atomic_store_n(&song_film.tail,tail+1,__ATOMIC_RELEASE);
    return page;
}
