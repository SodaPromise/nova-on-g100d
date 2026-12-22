#pragma once
#include <stdint.h>

/* Portable JPEG-development model. One serialized owner per context.
 * The caller retains the originals AND exclusive candidate storage until
 * completion or confirmed cancellation. An expired job is not a free buffer.
 * A and B describe two outputs of one capture, not two shutter presses. */
typedef struct {
    uint32_t id, expected, ready, level, seed, start, budget, phase;
} StillGrain;
enum { SG_ORIGINAL=0, SG_PENDING=1, SG_READY=2, SG_DECIDED=3 };
enum { SG_MAIN=1, SG_EXTRA=2 };
enum { SG_JPEG=1, SG_RAW_JPEG=2 };
typedef struct {
    uint32_t id, kind, level, expected, session, conflict, seed, now, budget;
} StillInput;

#ifdef _WIN32
#define SG_API __declspec(dllexport)
#else
#define SG_API
#endif
/* conflict includes native effects, unknown modes, burst/backlog and unavailable
 * original retention. Caller supplies time and budget in the same units. */
SG_API int sg_begin(StillGrain *s, const StillInput *in);
SG_API int sg_complete(StillGrain *s, uint32_t id, uint32_t part, int ok);
SG_API int sg_take(StillGrain *s, uint32_t id, uint32_t now);
SG_API int sg_release(StillGrain *s, uint32_t id, int drained);
typedef struct {
    const uint8_t *src;
    uint8_t *dst;
    uint32_t src_bytes, dst_bytes, width, height, pitch, cls;
} StillPlane;
/* The source is immutable. The destination must be disjoint from ALL inputs
 * and other outputs. Only active luma is written. Serialize the NOVA mixer. */
SG_API int sg_render(StillGrain *s, uint32_t id, uint32_t part, const StillPlane *p);


/* Validate both plane leases before the first write. Caller retains chroma.
 * No separate image is allocated here. */
SG_API int sg_render_shot(StillGrain *s, uint32_t id, const StillPlane *main_plane,
                          const StillPlane *extra_plane);
