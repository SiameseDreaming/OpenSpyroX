#pragma once
#include <stdint.h>
typedef struct {uint32_t calls[2],invalid;} CardProbe;
extern CardProbe card_probe;
/* host_io_copy_path(NULL, ...) returns zero without touching the buffer.
 * Keep the guest file layer read-only and let MemCardSync report no card. */
static inline uint32_t absent_card(CardProbe *probe,uint32_t port){
    if(port<2)++probe->calls[port];
    else ++probe->invalid;
    return 0;
}
