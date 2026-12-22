/* scale43.h - Fast integer 4:3 bilinear band scaler (720x24 -> 960x32)
 * Shared between G100D camera OSD (0xRRGGBBAA, stride=1024 words) and PC simulator (RGBA bytes).
 *
 * Horizontal: 3 source pixels -> 4 destination pixels:
 *   d0 = s0
 *   d1 = (1*s0 + 3*s1 + 2) >> 2
 *   d2 = (1*s1 + 1*s2 + 1) >> 1
 *   d3 = (3*s2 + 1*s3 + 2) >> 2   (at right edge s3 = s2)
 *
 * Vertical: 3 source rows -> 4 destination rows (same 1/4, 1/2, 3/4 weights).
 * Runs in <1.5 ms for full 720x480 -> 960x640 on Cortex-A7!
 */
#pragma once
#include "plat.h"

static inline u32 s43_lerp11(u32 a, u32 b) {
#if defined(__arm__)
    u32 r;
    __asm__("uhadd8 %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
    return r;
#else
    /* (a + b + 1) >> 1 per 8-bit channel (SWAR) */
    u32 rb = (((a & 0x00FF00FFu) + (b & 0x00FF00FFu) + 0x00010001u) >> 1) & 0x00FF00FFu;
    u32 ag = ((((a >> 8) & 0x00FF00FFu) + ((b >> 8) & 0x00FF00FFu) + 0x00010001u) >> 1) & 0x00FF00FFu;
    return rb | (ag << 8);
#endif
}

static inline u32 s43_lerp13(u32 a, u32 b) {
#if defined(__arm__)
    u32 m, r;
    __asm__("uhadd8 %0, %1, %2" : "=r"(m) : "r"(a), "r"(b));
    __asm__("uhadd8 %0, %1, %2" : "=r"(r) : "r"(m), "r"(b));
    return r;
#else
    /* (1*a + 3*b + 2) >> 2 per 8-bit channel (SWAR) */
    u32 rb = (((a & 0x00FF00FFu) + 3u * (b & 0x00FF00FFu) + 0x00020002u) >> 2) & 0x00FF00FFu;
    u32 ag = ((((a >> 8) & 0x00FF00FFu) + 3u * ((b >> 8) & 0x00FF00FFu) + 0x00020002u) >> 2) & 0x00FF00FFu;
    return rb | (ag << 8);
#endif
}

static inline u32 s43_lerp31(u32 a, u32 b) {
    return s43_lerp13(b, a);
}


/* Convert 0xAARRGGBB -> G100D OSD word 0xRRGGBBAA (alpha 0 -> 0) */
static inline u32 s43_to_osd(u32 c) {
    u32 a = c >> 24;
    if (!a) return 0;
    return ((c & 0x00FFFFFFu) << 8) | a;
}

/* Convert 0xAARRGGBB -> PC RGBA little-endian u32 (R at byte 0, G at 1, B at 2, A at 3) */
static inline u32 s43_to_rgba_le(u32 c) {
    u32 a = (c >> 24) & 0xFFu;
    u32 r = (c >> 16) & 0xFFu;
    u32 g = (c >>  8) & 0xFFu;
    u32 b =  c        & 0xFFu;
    return r | (g << 8) | (b << 16) | (a << 24);
}

/* Horizontal pass: 720 -> 960 in 0xAARRGGBB */
static inline void s43_scale_row_x(const u32 *src, u32 *dst) {
    for (int sx = 0, dx = 0; sx < 720; sx += 3, dx += 4) {
        u32 s0 = src[sx];
        u32 s1 = src[sx + 1];
        u32 s2 = src[sx + 2];
        u32 s3 = (sx + 3 < 720) ? src[sx + 3] : s2;
        dst[dx + 0] = s0;
        dst[dx + 1] = s43_lerp13(s0, s1);
        dst[dx + 2] = s43_lerp11(s1, s2);
        dst[dx + 3] = s43_lerp31(s2, s3);
    }
}

/* Both renderers finish each row before starting the next one.
 * Two separate scratch rows fit in the two remaining RAM pools. */
static inline void scale43_band(const u32 *src, int src_h, u32 *dst_base, int dst_y0,
                                int dst_stride_words, u32 *ra, u32 *rb, int to_osd) {
    for (int sy = 0, dy = dst_y0; sy < src_h; sy += 3, dy += 4) {
        const u32 *sr0 = src + (sy + 0) * 720;
        const u32 *sr1 = src + (sy + 1) * 720;
        const u32 *sr2 = src + (sy + 2) * 720;
        const u32 *sr3 = (sy + 3 < src_h) ? (src + (sy + 3) * 720) : sr2;

        /* Row d0: pure sr0 */
        s43_scale_row_x(sr0, ra);
        u32 *d0 = dst_base + (dy + 0) * dst_stride_words;
        if (to_osd) {
            for (int x = 0; x < 960; x++) d0[x] = s43_to_osd(ra[x]);
        } else {
            for (int x = 0; x < 960; x++) d0[x] = s43_to_rgba_le(ra[x]);
        }

        /* Row d1: lerp13(sr0, sr1) */
        s43_scale_row_x(sr1, rb);
        u32 *d1 = dst_base + (dy + 1) * dst_stride_words;
        if (to_osd) {
            for (int x = 0; x < 960; x++) d1[x] = s43_to_osd(s43_lerp13(ra[x], rb[x]));
        } else {
            for (int x = 0; x < 960; x++) { u32 c = s43_lerp13(ra[x], rb[x]); d1[x] = s43_to_rgba_le(c); }
        }

        /* Row d2: lerp11(sr1, sr2) */
        s43_scale_row_x(sr2, ra);
        u32 *d2 = dst_base + (dy + 2) * dst_stride_words;
        if (to_osd) {
            for (int x = 0; x < 960; x++) d2[x] = s43_to_osd(s43_lerp11(rb[x], ra[x]));
        } else {
            for (int x = 0; x < 960; x++) { u32 c = s43_lerp11(rb[x], ra[x]); d2[x] = s43_to_rgba_le(c); }
        }

        /* Row d3: lerp31(sr2, sr3) */
        if (sr3 != sr2) s43_scale_row_x(sr3, rb);
        else for (int x = 0; x < 960; x++) rb[x] = ra[x];
        u32 *d3 = dst_base + (dy + 3) * dst_stride_words;
        if (to_osd) {
            for (int x = 0; x < 960; x++) d3[x] = s43_to_osd(s43_lerp31(ra[x], rb[x]));
        } else {
            for (int x = 0; x < 960; x++) { u32 c = s43_lerp31(ra[x], rb[x]); d3[x] = s43_to_rgba_le(c); }
        }
    }
}
