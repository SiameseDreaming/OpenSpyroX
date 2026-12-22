#ifndef OPENSPYROX_XBOX_BUDGET_BUDGET_H
#define OPENSPYROX_XBOX_BUDGET_BUDGET_H
/* Xbox_budget ONLY: an isolated, finite diagnostic extension of Xbox_sync's guard.
 * Includes the original header first, preserving all unrelated ABI/limits.
 * Include AFTER sync_vsync.h (or on its own) in each Xbox_budget TU.
 * No original Xbox_sync header or source is modified.
 */
#include "sync_vsync.h"
#undef XBOX_sync_MAX_WAITED_VBLANKS
#define XBOX_sync_MAX_WAITED_VBLANKS 900u
#endif
