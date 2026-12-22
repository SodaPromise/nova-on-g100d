#include "still_grain.h"
#define G9G_HOST
#include "g9grain.h"

int sg_begin(StillGrain *s, const StillInput *in)
{
    if (!s || !in || s->phase != SG_ORIGINAL || !in->id || in->id == s->id ||
        in->session != 1 || in->conflict || (in->kind != SG_JPEG && in->kind != SG_RAW_JPEG) ||
        in->level < 1 || in->level > 3 || (in->expected != SG_MAIN && in->expected != (SG_MAIN|SG_EXTRA)) ||
        !in->budget || in->budget > 0x7fffffffu) return 0;
    s->id = in->id;
    s->expected = in->expected;
    s->ready = 0;
    s->level = in->level;
    s->seed = in->seed;
    s->start = in->now;
    s->budget = in->budget;
    s->phase = SG_PENDING;
    return 1;
}

static int accepts(const StillGrain *s, uint32_t id, uint32_t part)
{
    return s && s->phase == SG_PENDING && id == s->id &&
           (part == SG_MAIN || part == SG_EXTRA) &&
           (s->expected & part) && !(s->ready & part);
}

int sg_complete(StillGrain *s, uint32_t id, uint32_t part, int ok)
{
    if (!accepts(s,id,part)) return 0;
    if (ok != 1) {
        s->phase = SG_DECIDED;
        return 0;
    }
    s->ready |= part;
    if (s->ready == s->expected) s->phase = SG_READY;
    return 1;
}

/* Single decision at encoder handoff. Never wait in the caller. */
int sg_take(StillGrain *s, uint32_t id, uint32_t now)
{
    if (!s || s->id != id || s->phase == SG_ORIGINAL || s->phase == SG_DECIDED) return 0;
    int use = s->phase == SG_READY && now - s->start < s->budget;
    s->phase = SG_DECIDED;
    return use;
}

int sg_release(StillGrain *s, uint32_t id, int drained)
{
    if (!s || id != s->id || s->phase != SG_DECIDED || drained != 1) return 0;
    s->phase = SG_ORIGINAL;
    return 1;
}

static int valid(const StillPlane *p)
{
    if (!p || !p->src || !p->dst || !p->width || p->width > 5184 ||
        !p->height || p->height > 5184 || p->pitch < p->width ||
        p->pitch > 65536 || p->cls < 1 || p->cls > 5) return 0;
    uint32_t bytes = p->pitch * p->height;
    uintptr_t a=(uintptr_t)p->src, b=(uintptr_t)p->dst;
    if (bytes > p->src_bytes || bytes > p->dst_bytes ||
        a > UINTPTR_MAX-bytes || b > UINTPTR_MAX-bytes ||
        (a < b+bytes && b < a+bytes)) return 0;
    return 1;
}

int sg_render(StillGrain *s, uint32_t id, uint32_t part, const StillPlane *p)
{
    if (!accepts(s,id,part)) return 0;
    if (!valid(p)) goto fail;
    if (g9g_band(p->src,p->dst,p->width,p->height,p->pitch,
                 s->level,p->cls,s->seed)) goto fail;
    return sg_complete(s,id,part,1);
fail:
    return sg_complete(s,id,part,0);
}


static int overlap(const uint8_t *a, uint32_t an, const uint8_t *b, uint32_t bn)
{
    return (uintptr_t)a < (uintptr_t)b + bn && (uintptr_t)b < (uintptr_t)a + an;
}

int sg_render_shot(StillGrain *s, uint32_t id, const StillPlane *a, const StillPlane *b)
{
    if (!accepts(s,id,SG_MAIN) || s->ready) return 0;
    if (!valid(a) || (!!b != !!(s->expected & SG_EXTRA))) goto reject;
    if (b) {
        if (!valid(b)) goto reject;
        uint32_t an=a->pitch*a->height, bn=b->pitch*b->height;
        if (overlap(a->dst,an,b->src,bn) || overlap(b->dst,bn,a->src,an) ||
            overlap(a->dst,an,b->dst,bn)) goto reject;
    }
    if (!sg_render(s,id,SG_MAIN,a)) return 0;
    return !b || sg_render(s,id,SG_EXTRA,b);
reject:
    return sg_complete(s,id,SG_MAIN,0);
}
