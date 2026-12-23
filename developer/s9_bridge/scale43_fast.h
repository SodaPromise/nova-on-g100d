/* scale43_fast.h - High-speed ARM -O2 4:3 bilinear band scaler (720xN -> 960x(4N/3)).
 *
 * Plan A optimizations:
 *   1. Converts 0xAARRGGBB -> 0xRRGGBBAA ONCE per source pixel (345k instead of 614k)
 *      inside s43f_row_x_osd(), with a bit-exact flat-span fast path (s0==s1==s2==s3).
 *   2. Uses Cortex-A7 general-purpose ARMv7 SIMD `uhadd8` (zero VFP/NEON registers!)
 *      for single-cycle 4-channel vertical & horizontal averaging.
 *   3. Writes scaled row d0 directly into dst_base, eliminating 160 full-row copies.
 *   4. Optional per-4-row L1-hot streaming flush (4 * 3840 B = 15 KiB < 32 KiB L1)
 *      eliminating 32-row block tearing ripples on Classic NOVA while preserving
 *      single end-of-frame merged flush for S9 menu.
 */
#pragma once
#include "scale43.h"

#if defined(__arm__)
static __attribute__((always_inline)) inline u32 s43f_lerp11(u32 a, u32 b)
{
    u32 r;
    __asm__("uhadd8 %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
    return r;
}

static __attribute__((always_inline)) inline u32 s43f_lerp13(u32 a, u32 b)
{
    u32 m, r;
    __asm__("uhadd8 %0, %1, %2" : "=r"(m) : "r"(a), "r"(b));
    __asm__("uhadd8 %0, %1, %2" : "=r"(r) : "r"(m), "r"(b));
    return r;
}

static __attribute__((always_inline)) inline u32 s43f_to_osd(u32 c)
{
    return (c >= 0x01000000u) ? ((c << 8) | (c >> 24)) : 0u;
}

static __attribute__((always_inline)) inline void s43f_flush_4rows(u32 *d0, int stride_words)
{
    u32 stride_bytes = (u32)stride_words * 4u;
    u32 base = (u32)d0;
    for (int r = 0; r < 4; r++) {
        u32 p = base + (u32)r * stride_bytes;
        u32 end = p + 960u * 4u;
        for (; p < end; p += 64u) {
            __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(p) : "memory");
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

static __attribute__((always_inline)) inline void s43f_row_x_osd(const u32 *restrict src, u32 *restrict dst)
{
    for (int sx = 0, dx = 0; sx < 717; sx += 3, dx += 4) {
        u32 a0 = src[sx + 0];
        u32 a1 = src[sx + 1];
        u32 a2 = src[sx + 2];
        u32 a3 = src[sx + 3];
        if (((a0 ^ a1) | (a1 ^ a2) | (a2 ^ a3)) == 0u) {
            u32 o = s43f_to_osd(a0);
            dst[dx + 0] = o;
            dst[dx + 1] = o;
            dst[dx + 2] = o;
            dst[dx + 3] = o;
        } else {
            u32 s0 = s43f_to_osd(a0);
            u32 s1 = s43f_to_osd(a1);
            u32 s2 = s43f_to_osd(a2);
            u32 s3 = s43f_to_osd(a3);
            dst[dx + 0] = s0;
            dst[dx + 1] = s43f_lerp13(s0, s1);
            dst[dx + 2] = s43f_lerp11(s1, s2);
            dst[dx + 3] = s43f_lerp13(s3, s2);
        }
    }
    /* Last 3 pixels (sx = 717..719, s3 = s2) */
    {
        u32 s0 = s43f_to_osd(src[717]);
        u32 s1 = s43f_to_osd(src[718]);
        u32 s2 = s43f_to_osd(src[719]);
        dst[956] = s0;
        dst[957] = s43f_lerp13(s0, s1);
        dst[958] = s43f_lerp11(s1, s2);
        dst[959] = s2;
    }
}

static __attribute__((noinline, optimize("O2"))) void scale43_band_osd_fast(
    const u32 *restrict src, int src_h, u32 *restrict dst_base, int dst_y0,
    int dst_stride_words, u32 *restrict ra, u32 *restrict rb, int flush_per_4)
{
    /* Scale row 0 directly into d0 (stays hot in 32 KiB L1 D-cache for d1 interpolation) */
    s43f_row_x_osd(src, dst_base + dst_y0 * dst_stride_words);
    for (int sy = 0, dy = dst_y0; sy < src_h; sy += 3, dy += 4) {
        const u32 *sr1 = src + (sy + 1) * 720;
        const u32 *sr2 = src + (sy + 2) * 720;
        int has_next = (sy + 3 < src_h);

        u32 *d0 = dst_base + (dy + 0) * dst_stride_words;
        u32 *d1 = dst_base + (dy + 1) * dst_stride_words;
        u32 *d2 = dst_base + (dy + 2) * dst_stride_words;
        u32 *d3 = dst_base + (dy + 3) * dst_stride_words;

        /* Row d1: lerp13(sr0, sr1) — d0 already holds OSD-ordered sr0 */
        s43f_row_x_osd(sr1, rb);
        for (int x = 0; x < 960; x += 4) {
            d1[x + 0] = s43f_lerp13(d0[x + 0], rb[x + 0]);
            d1[x + 1] = s43f_lerp13(d0[x + 1], rb[x + 1]);
            d1[x + 2] = s43f_lerp13(d0[x + 2], rb[x + 2]);
            d1[x + 3] = s43f_lerp13(d0[x + 3], rb[x + 3]);
        }

        /* Row d2: lerp11(sr1, sr2) */
        s43f_row_x_osd(sr2, ra);
        for (int x = 0; x < 960; x += 4) {
            d2[x + 0] = s43f_lerp11(rb[x + 0], ra[x + 0]);
            d2[x + 1] = s43f_lerp11(rb[x + 1], ra[x + 1]);
            d2[x + 2] = s43f_lerp11(rb[x + 2], ra[x + 2]);
            d2[x + 3] = s43f_lerp11(rb[x + 3], ra[x + 3]);
        }

        /* Row d3: lerp31(sr2, sr3) = lerp13(sr3, sr2), writing sr3 straight into next d0! */
        if (has_next) {
            u32 *d4 = dst_base + (dy + 4) * dst_stride_words;
            s43f_row_x_osd(src + (sy + 3) * 720, d4);
            for (int x = 0; x < 960; x += 4) {
                d3[x + 0] = s43f_lerp13(d4[x + 0], ra[x + 0]);
                d3[x + 1] = s43f_lerp13(d4[x + 1], ra[x + 1]);
                d3[x + 2] = s43f_lerp13(d4[x + 2], ra[x + 2]);
                d3[x + 3] = s43f_lerp13(d4[x + 3], ra[x + 3]);
            }
        } else {
            for (int x = 0; x < 960; x += 4) {
                d3[x + 0] = ra[x + 0];
                d3[x + 1] = ra[x + 1];
                d3[x + 2] = ra[x + 2];
                d3[x + 3] = ra[x + 3];
            }
        }

        if (flush_per_4) {
            s43f_flush_4rows(d0, dst_stride_words);
        }
    }
}
#endif
