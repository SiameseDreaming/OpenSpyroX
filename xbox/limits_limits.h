#ifndef OPENSPYROX_XBOX_LIMITS_LIMITS_H
#define OPENSPYROX_XBOX_LIMITS_LIMITS_H
/* Xbox_limits: scoped upgrade after Xbox_controller stopped on a legitimate 4096-polygon
 * unflushed batch at guest VBlank 302. Both caps still stop BEFORE packet
 * capture or shared PS1-VRAM mutation. The 900-VBlank guard is independent.
 * This header MUST precede queue_gpu.h in BOTH generated TUs (main/imports).
 * No changes to the original Xbox_queue renderer or previous builds. */
#ifndef XBOX_limits_HOST_TEST
# if defined(XBOX_queue_BATCH_MAX) || defined(XBOX_queue_LIFETIME_MAX)
#  error "Xbox_limits production GPU limits must be selected before Xbox_queue header"
# endif
# define XBOX_queue_BATCH_MAX 8192u
# define XBOX_queue_LIFETIME_MAX 500000u
#else
/* Host-only lowered lifetime ceiling makes regression tests quick while
 * still exercising the true Xbox_limits 8192-batch boundary. */
# ifndef XBOX_queue_BATCH_MAX
#  define XBOX_queue_BATCH_MAX 8192u
# endif
# ifndef XBOX_queue_LIFETIME_MAX
#  define XBOX_queue_LIFETIME_MAX 500000u
# endif
#endif
#if XBOX_queue_BATCH_MAX < 4096u || XBOX_queue_BATCH_MAX >= XBOX_queue_LIFETIME_MAX
# error "Xbox_limits GPU budget relationship invalid"
#endif
#endif
