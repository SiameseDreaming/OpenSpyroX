#ifndef XBOX_math_SEEK_H
#define XBOX_math_SEEK_H
#include <stdint.h>
typedef struct {
    uint32_t active, seen, previous_yield, first;
} X_math_Seek;

/* Two consecutive opening frames common to the Xbox hardware CSVs.
 * Only clean, freshly captured frames may participate. */
static inline int x_math_scan(X_math_Seek *s, uint32_t yield, int clean,
                            uint32_t vertices, uint32_t textured,
                            uint32_t packets, uint32_t blend) {
    if (!s->active || (s->seen && yield == s->previous_yield)) return 0;
    int match = s->first && yield == s->previous_yield + 1u && clean &&
        vertices == 5715 && textured == 107 && packets == 1258 && !blend;
    s->first = clean && vertices == 5697 && textured == 101 &&
               packets == 1252 && !blend;
    s->previous_yield = yield;
    ++s->seen;
    if (match || s->seen >= 160) {
        s->active = 0;
        return match ? 1 : -1;
    }
    return 0;
}
#endif
