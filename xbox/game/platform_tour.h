#pragma once
#include <stdint.h>
enum { TOUR_PAGES_live=20, TOUR_KEYS_live=9300, TOUR_WARM_live=16, BENCH_MAX_live=3 };
typedef struct {int32_t xyz[3],angles[3];} TourKey_live;
typedef struct {unsigned level,first,count,hash;} TourPage_live;
typedef struct {
    unsigned selected,ready;
    TourPage_live page[TOUR_PAGES_live];
    TourKey_live key[TOUR_KEYS_live];
} TourData_live;
extern TourData_live tour_data_live;
_Static_assert(sizeof(TourKey_live)==24,"packed camera key");
