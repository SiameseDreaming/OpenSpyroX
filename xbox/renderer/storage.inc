/* The optional detail test and the full suite are mutually exclusive. */
enum { N_tour=LEVELS_tour*4*KEYS_tour };
typedef struct {
    unsigned frame,ms,worker,atlas,decode,submit,vertices;
    unsigned interval,vbl,capture,drain;
    uint16_t packets,entities,pages,patches;
    uint8_t budget,gpu,cadence,still,invalid,split,front,lost;
    uint8_t flips,mids,ends,errors;
} Key_tour;
enum { BaseRows_sample=LEVELS_tour*3*KEYS_tour, SweepRows_measure=BaseRows_sample+2*KEYS_tour };
// A three-pass tour can store its counters in the unused fourth-pass space.
typedef struct {
    Key_tour keys[SweepRows_measure];
    uint16_t actors[SweepRows_measure][9],tris[SweepRows_measure];
    uint16_t misses[SweepRows_measure][4],timings[SweepRows_measure][2];
    uint16_t cost_pause[LEVELS_tour*KEYS_tour][19];
    uint8_t flags[LEVELS_tour*KEYS_tour];
} Sweep_measure;
typedef struct {unsigned find,place,refresh,refill,reuse,mode;} Atlas_tracked;
typedef struct {
    unsigned frame,worker,packets,vertices;
    unsigned short world,actors,ot,dispatch,mix,cd,sky,sprites,hero,blocks;
} Cpu_mixer;
typedef struct {
    Key_tour keys[N_tour];
    Atlas_tracked atlas[LEVELS_tour*KEYS_tour];
    Cpu_mixer cpu[LEVELS_tour*KEYS_tour];
} Legacy_pause;
#define cpu_mixer storage_tour.legacy.cpu
#define atlas_tracked storage_tour.legacy.atlas
#define endpointFlags_pause storage_tour.sweep.flags
static unsigned gemRows_sample[2*KEYS_tour][6];
// The dedicated Artisans benchmark and the level tour are exclusive.
#include "report.h"
#define reportRows_pause storage_tour.artisans
static union { Row_scene artisans[RowLimit_scene]; DetailRow_live detail[DETAIL_KEYS_live]; Legacy_pause legacy; Sweep_measure sweep; } storage_tour;
#define metrics_launch storage_tour.sweep
#define native_match storage_tour.sweep.tris
#define keys_measure (sweep_launch?storage_tour.sweep.keys:storage_tour.legacy.keys)
#define detail_rows_live storage_tour.detail
static struct {int xyz[3];unsigned yaw;} anchors_tour[LEVELS_tour];
static unsigned n_tour,saved_tour;
