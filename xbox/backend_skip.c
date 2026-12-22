/* Included once by platform_imports.c in the guest worker's translation unit.
 * Main can only control this while the worker is cooperatively parked. */
#include "backend_skip.h"
static volatile uint32_t x_backend_enabled;
static Xbox_backend_SkipStats x_backend_stats;
void xbox_backend_skip_set(uint32_t enable){
    x_backend_enabled=enable?1u:0u;
    x_backend_stats.enabled=x_backend_enabled;
}
void xbox_backend_skip_reset(void){
    x_backend_enabled=0;
    x_backend_stats=(Xbox_backend_SkipStats){0};
}
uint32_t xbox_backend_skip_enabled(void){return x_backend_enabled;}
void xbox_backend_skip_record(uint32_t opcode){
    ++x_backend_stats.packets;
    if(opcode==0x38u)++x_backend_stats.quads;
    else ++x_backend_stats.triangles;
}
Xbox_backend_SkipStats xbox_backend_skip_snapshot(void){return x_backend_stats;}
