/* livend_g100d.c - 12-bit packed RAW unbiased stochastic-rounding running-average kernel.
 *
 * Verified against G100D V1.5 ccd_rec_live_composite.c (0x04DE4E2E / 0x04DE4A28):
 *   Each 16-byte block (4 little-endian u32 words: w0, w1, w2, w3) packs 10 x 12-bit
 *   unsigned Bayer pixels across bits [0..119], leaving byte[15] (w3 bits [31:24]) untouched.
 *   Each worker call processes 8 blocks = 128 bytes = 80 pixels.
 *
 * Math:
 *   For frame count N = frame - 1 (N >= 2), Q16 weight w = round(65536 / N).
 *   For each pixel pair (a = prev, b = cur):
 *     step = ((b - a) * w + dither) >> 16   (arithmetic shift right, dither uniform in [0, 65535])
 *     out  = clamp(a + step, 0, 4095)
 *   Properties:
 *     - Zero truncation bias for both positive and negative deltas (E[out] = a + (b-a)*w/65536).
 *     - Zero noise injected on identical pixels (a == b -> step == 0 for all dither in [0, 65535]).
 *     - Zero divisions in the 80-pixel inner loop; 8 aligned loads + 4 aligned stores per 16 B.
 *     - 100% re-entrant across 3 concurrent Cortex-A7 worker threads (stack/register only).
 */
#include "livend_g100d.h"

u32 livend_target_frames(int mode)
{
    static const u8 LIM[7] = { 0u, 0u, 4u, 8u, 16u, 32u, 64u };
    if (mode < 0 || mode > 6) return 0u;
    return (u32)LIM[mode];
}

static inline u32 blend12(u32 a, u32 b, i32 w, u32 *rng)
{
    u32 r = *rng + 0x9E3779B9u;
    *rng = r;
    i32 d = (i32)b - (i32)a;
    i32 s = (d * w + (i32)(r >> 16)) >> 16;
    i32 v = (i32)a + s;
    if (v < 0) v = 0;
    else if (v > 4095) v = 4095;
    return (u32)v;
}

void livend_merge_80px(const u32 *prev, const u32 *cur, u32 *out, u32 frame, u32 max_frames)
{
    u32 n = (frame > 2u) ? (frame - 1u) : 2u;

    /* Once target ND frame count has been reached, freeze composite until auto-stop completes. */
    if (max_frames && n > max_frames) {
        if (out != prev) {
            for (int i = 0; i < 32; i++) out[i] = prev[i];
        }
        return;
    }

    i32 w = (n <= 256u) ? (i32)((65536u + (n >> 1)) / n) : 256;
    u32 rng = ((u32)out * 2654435761u) ^ (n * 2246822519u) ^ 0xA5A55A5Au;

    for (int blk = 0; blk < 8; blk++) {
        u32 a0 = prev[0], a1 = prev[1], a2 = prev[2], a3 = prev[3];
        u32 b0 = cur[0],  b1 = cur[1],  b2 = cur[2],  b3 = cur[3];

        u32 o0 = blend12( a0        & 0xFFFu,                         b0        & 0xFFFu,                        w, &rng);
        u32 o1 = blend12((a0 >> 12) & 0xFFFu,                        (b0 >> 12) & 0xFFFu,                        w, &rng);
        u32 o2 = blend12((a0 >> 24) | ((a1 & 0xFu) << 8),            (b0 >> 24) | ((b1 & 0xFu) << 8),            w, &rng);
        u32 o3 = blend12((a1 >>  4) & 0xFFFu,                        (b1 >>  4) & 0xFFFu,                        w, &rng);
        u32 o4 = blend12((a1 >> 16) & 0xFFFu,                        (b1 >> 16) & 0xFFFu,                        w, &rng);
        u32 o5 = blend12((a1 >> 28) | ((a2 & 0xFFu) << 4),           (b1 >> 28) | ((b2 & 0xFFu) << 4),           w, &rng);
        u32 o6 = blend12((a2 >>  8) & 0xFFFu,                        (b2 >>  8) & 0xFFFu,                        w, &rng);
        u32 o7 = blend12((a2 >> 20) & 0xFFFu,                        (b2 >> 20) & 0xFFFu,                        w, &rng);
        u32 o8 = blend12( a3        & 0xFFFu,                         b3        & 0xFFFu,                        w, &rng);
        u32 o9 = blend12((a3 >> 12) & 0xFFFu,                        (b3 >> 12) & 0xFFFu,                        w, &rng);

        out[0] = o0 | (o1 << 12) | ((o2 & 0xFFu) << 24);
        out[1] = (o2 >> 8) | (o3 << 4) | (o4 << 16) | ((o5 & 0xFu) << 28);
        out[2] = (o5 >> 4) | (o6 << 8) | (o7 << 20);
        out[3] = o8 | (o9 << 12) | (a3 & 0xFF000000u);

        prev += 4;
        cur  += 4;
        out  += 4;
    }
}
