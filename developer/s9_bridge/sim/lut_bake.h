/* lut_bake.h - Full-pipeline 9x9x9 3D LUT baker for G100D-NOVA v9.1
 * Combines:
 *   1. Pre-LUT White Balance shift (WB warmth A/B + WB tint G/M + optional per-film WB)
 *   2. Film LUT + Live LUT (via feat_hw_table) or Identity base
 *   3. Tone Tuner 6-parameter curve + non-LUT Look curve (exact match to look_curve_y!)
 *   4. Colour Mixer 8-band Saturation & Hue rotation in YCbCr chroma plane
 *
 * Pure 32-bit fixed-point integer math (zero FPU).
 * Shared identically between G100D camera (plat_g100d.c) and PC simulator (sim_v9_dll.c).
 */
#pragma once
#include "plat.h"
#include "feat.h"
#include "lutc.h"
#include "gfx.h"
#include "lut3d.h"

/* GX80 plan uses absolute luma + chroma. apply_packed alone sets 0x05. */
static inline void g100d_apply_table(u8 *image, const u16 *packed, u32 serial)
{
    lut3d_apply_packed(image, packed, serial);
    lut3d_set_flags(image, 7);
}

static inline int lb_clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* Fast integer atan2(y, x) returning angle in [0..255] (256 = 360 deg).
 * Standard octant approximation, max error < 1.5 deg, zero float.
 */
static int lb_atan2_256(int y, int x)
{
    if (x == 0 && y == 0) return 0;
    int ax = x < 0 ? -x : x;
    int ay = y < 0 ? -y : y;
    int a;
    if (ax >= ay) {
        /* 0..32 (0..45 deg) */
        int t = (ay * 32 + (ax >> 1)) / ax;
        /* mild linear correction for tan curve */
        a = t + ((t * (32 - t)) >> 7);
    } else {
        int t = (ax * 32 + (ay >> 1)) / ay;
        a = 64 - (t + ((t * (32 - t)) >> 7));
    }
    if (x >= 0 && y >= 0) return a;
    if (x <  0 && y >= 0) return 128 - a;
    if (x <  0 && y <  0) return 128 + a;
    return (256 - a) & 255;
}

extern int g100d_lut_vbase(void);
extern int g100d_vlog_curve_y(int x);
extern int g100d_look_sat_pct(void);

/* Build 64-entry luma remapping table from NOVA's exact look_curve_y() / vlog_rec!
 * tone_lk = -2 for V-Log L pre-LUT base (out_max=255), 0 for Tone Tuner only, or cfg.look for curve Look.
 */
static void lb_build_tone_lut64(int tone_lk, u8 out64[64], int out_max)
{
    for (int k = 0; k < 64; k++) {
        /* Target stock output in 0..16384 */
        int target = (k * 16384 + 31) / 63;
        /* Binary search x14 in [0..16384] where look_curve_y(-1, x14) == target */
        int lo = 0, hi = 16384;
        for (int it = 0; it < 14; it++) {
            int mid = (lo + hi) >> 1;
            int y = look_curve_y(-1, mid);
            if (y < target) lo = mid;
            else hi = mid;
        }
        int x14 = (lo + hi) >> 1;
        int y_new = (tone_lk == -2) ? g100d_vlog_curve_y(x14) : look_curve_y(tone_lk, x14); /* 0..16384 */
        out64[k] = (u8)lb_clamp((y_new * out_max + 8192) >> 14, 0, out_max);
    }
}

/* Full-pipeline 9x9x9 3D LUT baker.
 * Writes 2187 bytes {Y, Cb, Cr} (0..63) to dst.
 * Returns 1 if any colour/tone/WB/LUT stage is active, 0 if 100% stock identity.
 */
typedef union {
    u32 scale_row[960];
    u8 lut[LUT9_BYTES];
} g100d_phase_scratch;

static int lut_bake_final(u8 dst[LUT9_BYTES], u8 base[LUT9_BYTES])
{
    int has_hw_lut = feat_hw_table(base);
    int has_vlog_base = g100d_lut_vbase();
    int has_curve_look = (!has_vlog_base && cfg.look > 0 && cfg.look <= look_count() && !feat_film_is_lut(cfg.look));
    int has_tone = tone_active();
    int has_mixer = mixer_active();
    int look_sat = g100d_look_sat_pct();
    int has_sat = (look_sat != 100);

    extern int g100d_wb_gains(int *, int *, int *);
    int wr = 100, wg = 100, wb = 100;
    int has_wb = g100d_wb_gains(&wr, &wg, &wb);

    if (!has_hw_lut && !has_vlog_base && !has_curve_look && !has_tone && !has_mixer && !has_wb && !has_sat) {
        return 0;
    }

    if (!has_hw_lut) {
        lut9_identity(base);
    }

    /* Stage 1: Pre-LUT White Balance shift and/or V-Log L base curve (Standard^-1 -> V-Log L) */
    if (has_wb || has_vlog_base) {
        u8 vlog_y[64];
        if (has_vlog_base) lb_build_tone_lut64(-2, vlog_y, 255);
        for (int iy = 0; iy < 9; iy++) {
            int y8 = (iy == 8) ? 255 : (iy * 32);
            for (int icb = 0; icb < 9; icb++) {
                int cb8 = (icb == 8) ? 255 : (icb * 32);
                int cbs = cb8 - 128;
                for (int icr = 0; icr < 9; icr++) {
                    int cr8 = (icr == 8) ? 255 : (icr * 32);
                    int crs = cr8 - 128;
                    int sy = y8 << 8, scb = cb8 << 8, scr = cr8 << 8;

                    if (has_wb) {
                        /* BT.601 full-range YCbCr -> RGB (0..255) */
                        int r = lb_clamp(y8 + ((359 * crs + 128) >> 8), 0, 255);
                        int g = lb_clamp(y8 - ((88 * cbs + 183 * crs + 128) >> 8), 0, 255);
                        int b = lb_clamp(y8 + ((454 * cbs + 128) >> 8), 0, 255);

                        /* Apply WB gains */
                        r = lb_clamp((r * wr + 50) / 100, 0, 255);
                        g = lb_clamp((g * wg + 50) / 100, 0, 255);
                        b = lb_clamp((b * wb + 50) / 100, 0, 255);

                        /* RGB -> BT.601 YCbCr in Q8 */
                        sy  = lb_clamp((77 * r + 150 * g + 29 * b) >> 8, 0, 255) << 8;
                        scb = lb_clamp(128 + ((-43 * r - 85 * g + 128 * b) >> 8), 0, 255) << 8;
                        scr = lb_clamp(128 + ((128 * r - 107 * g - 21 * b) >> 8), 0, 255) << 8;
                    }
                    if (has_vlog_base) {
                        int yi = lb_clamp((sy * 63 + 32640) >> 16, 0, 63);
                        sy = (int)vlog_y[yi] << 8;
                    }

                    int out[3];
                    lut9_sample(base, sy, scb, scr, out);
                    int idx = ((iy * 9 + icb) * 9 + icr) * 3;
                    dst[idx + 0] = (u8)lb_clamp((out[0] + 128) >> 8, 0, 63);
                    dst[idx + 1] = (u8)lb_clamp((out[1] + 128) >> 8, 0, 63);
                    dst[idx + 2] = (u8)lb_clamp((out[2] + 128) >> 8, 0, 63);
                }
            }
        }
    } else {
        for (int i = 0; i < LUT9_BYTES; i++) dst[i] = base[i];
    }

    /* Stage 2: Tone Tuner 6-param curve + non-LUT Look curve + Look/GXL saturation */
    int is_mono_look = (has_curve_look && look_get(cfg.look)->mono);
    if (has_tone || has_curve_look || has_sat) {
        u8 tone_y[64];
        if (has_tone || has_curve_look) {
            int tone_lk = has_curve_look ? cfg.look : 0;
            lb_build_tone_lut64(tone_lk, tone_y, 63);
        }
        for (int i = 0; i < LUT9_BYTES; i += 3) {
            if (has_tone || has_curve_look) {
                dst[i] = tone_y[dst[i] & 63];
            }
            if (is_mono_look) {
                /* Monochrome curve look: blend chroma toward neutral 32 by cfg.look_strength */
                int s = cfg.look_strength;
                int cb = dst[i + 1] - 32;
                int cr = dst[i + 2] - 32;
                dst[i + 1] = (u8)(32 + (cb * (100 - s)) / 100);
                dst[i + 2] = (u8)(32 + (cr * (100 - s)) / 100);
            } else if (has_sat) {
                int cb = (int)dst[i + 1] - 32;
                int cr = (int)dst[i + 2] - 32;
                dst[i + 1] = (u8)lb_clamp(32 + (cb * look_sat) / 100, 0, 63);
                dst[i + 2] = (u8)lb_clamp(32 + (cr * look_sat) / 100, 0, 63);
            }
        }
    }

    /* Stage 3: Colour Mixer (8-band saturation & hue rotation in YCbCr chroma plane)
     * Band order in cfg: 0=Red, 1=Orange, 2=Yellow, 3=Green, 4=Cyan, 5=Blue, 6=Violet, 7=Magenta
     * True BT.601 YCbCr atan2(Cr-32, Cb-32) angles in [0..255]:
     *   Red:     (-12,-? -> Cb<0, Cr>0)  ~109 deg -> 77
     *   Orange:  (Cb<0, Cr>0)            ~134 deg -> 95
     *   Yellow:  (Cb<0, Cr~0)            ~167 deg -> 119
     *   Green:   (Cb<0, Cr<0)            ~241 deg -> 171
     *   Cyan:    (Cb>0, Cr<0)            ~289 deg -> 205
     *   Blue:    (Cb>0, Cr~0)            ~347 deg -> 247
     *   Violet:  (Cb>0, Cr>0)             ~20 deg -> 14
     *   Magenta: (Cb>0, Cr>0)             ~61 deg -> 43
     */
    if (has_mixer) {
        static const u8 BAND_HUE[8] = { 77, 95, 119, 171, 205, 247, 14, 43 };
        const int *ms = &cfg.cm_s0;
        const int *mh = &cfg.cm_h0;

        /* Precompute 256-entry hue -> (sat_delta_Q0, hue_rot_65536) for ultra-fast 729-node pass */
        short sat_lut[256];
        int   rot_lut[256];
        for (int a = 0; a < 256; a++) {
            int wsum = 0, s_acc = 0, h_acc = 0;
            for (int b = 0; b < 8; b++) {
                int d = a - (int)BAND_HUE[b];
                if (d > 128) d -= 256;
                if (d < -128) d += 256;
                int ad = d < 0 ? -d : d;
                /* Smooth tent window of half-width 36 (~50 deg) */
                if (ad < 36) {
                    int w = 36 - ad;
                    wsum += w;
                    s_acc += w * ms[b];
                    h_acc += w * mh[b];
                }
            }
            if (wsum > 0) {
                sat_lut[a] = (short)(s_acc / wsum);
                /* Each unit of cm_h (-24..+24) rotates ~1.5 deg => 273 in 65536 full-turn units */
                rot_lut[a] = (h_acc * 273) / wsum;
            } else {
                sat_lut[a] = 0;
                rot_lut[a] = 0;
            }
        }

        for (int i = 0; i < LUT9_BYTES; i += 3) {
            int dcb = (int)dst[i + 1] - 32;
            int dcr = (int)dst[i + 2] - 32;
            if (dcb == 0 && dcr == 0) continue;

            int ang = lb_atan2_256(dcr, dcb);
            int s_scale = 100 + (int)sat_lut[ang];
            if (s_scale < 0) s_scale = 0;
            int rot = rot_lut[ang];

            /* Scale saturation (Q8 for precision) */
            int cb8 = (dcb * s_scale * 256) / 100;
            int cr8 = (dcr * s_scale * 256) / 100;

            /* Rotate hue using NOVA's built-in g_cos / g_sin (65536 = 360 deg, 4096 = 1.0) */
            if (rot != 0) {
                int c = g_cos(rot);
                int s = g_sin(rot);
                int ncb = (cb8 * c - cr8 * s) >> 12;
                int ncr = (cb8 * s + cr8 * c) >> 12;
                cb8 = ncb;
                cr8 = ncr;
            }

            int ocb = 32 + ((cb8 + (cb8 >= 0 ? 128 : -128)) >> 8);
            int ocr = 32 + ((cr8 + (cr8 >= 0 ? 128 : -128)) >> 8);
            dst[i + 1] = (u8)lb_clamp(ocb, 0, 63);
            dst[i + 2] = (u8)lb_clamp(ocr, 0, 63);
        }
    }

    return 1;
}
