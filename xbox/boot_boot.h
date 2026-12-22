#ifndef OPEN_SPYRO_XBOX_BOOT07_H
#define OPEN_SPYRO_XBOX_BOOT07_H
#include "runtime_module.h"
/* After Stage 5: Y loads the real main game-data image and writes a bounded
 * disc-path hint to native_arg_buffer. Another Y enters native_main under the
 * fail-closed import trap boundary. Neither stage renders the game. */
void xbox_boot_advance(SpyroMemory *guest);
unsigned xbox_boot_main_data_bytes(void);
int xbox_boot_exit_code(void);
#endif
