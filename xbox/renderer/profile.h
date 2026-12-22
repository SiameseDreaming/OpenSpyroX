extern unsigned measure_measure;
extern unsigned profile_profile,detail_sky[12];
typedef struct {uint64_t start; unsigned id;} Timer_sky;
static inline void stop_sky(Timer_sky *t){
    if(t->start)detail_sky[t->id]+=(unsigned)(xbox_timing_read_tsc()-t->start);
}
#define TIME_sky(i) Timer_sky timer_sky __attribute__((cleanup(stop_sky)))={(profile_profile || (measure_measure && (i)>=6 && (i)<=10))?xbox_timing_read_tsc():0,i}
