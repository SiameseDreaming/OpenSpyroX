#include "worker_profile.h"
#include "imports_profile.h"
#include "texture_gpu.h"
#include "draw_gpu.h"
#include "submit_gpu.h"

volatile uint32_t x_worker_enabled;
X_worker_Detail x_worker_live;

typedef struct {
    uint32_t gt3_written, gt3_transparent, gt4_written, gt4_transparent;
    uint32_t blend_written, blend_duplicates;
} X_worker_Pixels;
typedef struct {
    Xbox_imports_OpProfile op[XBOX_imports_PROFILE_BUCKETS];
    X_worker_Pixels pixels;
} X_worker_Snapshot;
typedef struct {
    uint32_t calls[6], cycles[6], invalid;
    X_worker_Pixels pixels;
    X_worker_Detail detail;
} X_worker_Row;

static X_worker_Snapshot x_worker_previous;

static X_worker_Snapshot x_worker_snapshot(void) {
    X_worker_Snapshot s;
    for (unsigned i=0; i<XBOX_imports_PROFILE_BUCKETS; ++i)
        s.op[i]=xbox_imports_profile_get(i);
    s.pixels=(X_worker_Pixels){xbox_draw_gt3_pixels(), xbox_draw_gt3_transparent(),
        xbox_texture_gt4_pixels(), xbox_texture_gt4_transparent(),
        xbox_submit_quad_pixels(), xbox_submit_quad_duplicates()};
    return s;
}

/* All snapshot functions run on the UI thread with the guest parked. */
static void x_worker_begin(void) { x_worker_previous=x_worker_snapshot(); }
static void x_worker_resume(uint32_t profile) {
    x_worker_live=(X_worker_Detail){0};
    x_worker_enabled=profile;
}
static void x_worker_park(X_worker_Row *row) {
    X_worker_Snapshot now=x_worker_snapshot();
    row->detail=x_worker_live;
    row->invalid=now.op[6].calls!=x_worker_previous.op[6].calls;
    for (unsigned i=0; i<6; ++i) {
        Xbox_imports_OpProfile a=x_worker_previous.op[i], b=now.op[i];
        uint64_t elapsed=b.cycles-a.cycles;
        if (elapsed>UINT32_MAX || b.failures!=a.failures || b.cycles==UINT64_MAX)
            row->invalid=1;
        row->calls[i]=b.calls-a.calls;
        row->cycles[i]=(uint32_t)elapsed;
    }
    if (row->detail.gt3>row->cycles[4] || row->detail.gt4>row->cycles[3] ||
        row->detail.blend>row->cycles[5]) row->invalid=1;
#define PIXEL_DELTA(name) row->pixels.name=now.pixels.name-x_worker_previous.pixels.name
    PIXEL_DELTA(gt3_written);
    PIXEL_DELTA(gt3_transparent);
    PIXEL_DELTA(gt4_written);
    PIXEL_DELTA(gt4_transparent);
    PIXEL_DELTA(blend_written);
    PIXEL_DELTA(blend_duplicates);
#undef PIXEL_DELTA
    x_worker_previous=now;
}
