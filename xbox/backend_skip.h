#ifndef OPENSPYROX_XBOX_BACKEND_SKIP_H
#define OPENSPYROX_XBOX_BACKEND_SKIP_H
#include <stdint.h>
/* Main/UI writes ONLY when cooperative game worker is parked; guest reads
 * during Draw_PushPrim. UI never touches this while the worker is running. */
typedef struct Xbox_backend_SkipStats {
    uint32_t enabled;
    uint32_t packets;
    uint32_t triangles;
    uint32_t quads;
} Xbox_backend_SkipStats;
void xbox_backend_skip_set(uint32_t enable);
void xbox_backend_skip_reset(void);
uint32_t xbox_backend_skip_enabled(void);
void xbox_backend_skip_record(uint32_t opcode);
Xbox_backend_SkipStats xbox_backend_skip_snapshot(void);
#endif
