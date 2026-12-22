#ifndef OPENSPYROX_XBOX_RUNTIME_MODULE_H
#define OPENSPYROX_XBOX_RUNTIME_MODULE_H
#include "guest_module.h"
/* The tested Xbox_guest API is deliberately retained. Xbox_runtime extends its state
 * machine with two real Open-Spyro startup exports. */
void xbox_runtime_advance(void);
#endif
