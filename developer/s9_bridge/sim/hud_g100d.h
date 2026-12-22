/* hud_g100d.h - Live-view HUD overlays (Frame guides, Outside dim, Safe area, Status/Boot chip)
 * Shared between G100D camera OSD (0xRRGGBBAA, stride=1024 words) and PC simulator (RGBA, stride=960).
 *
 * SAFETY: On camera OSD (to_osd=1), dim/guide/safe pixels ONLY write over transparent (alpha==0)
 * pixels so native camera shooting info (shutter, aperture, ISO, histogram) is NEVER obscured!
 */
#pragma once
#include "plat.h"
#include "feat.h"
#include "gfx.h"
#include "scale43.h"

#define HUD_W 960
#define HUD_H 640
#define HUD_CHIP_W 260
#define HUD_CHIP_H 32
#define HUD_CHIP_Y 160  /* Exact 4:3 match to original NOVA hud.c C_CHIP_INFO y=120 on 480p */

static inline void hud_put_px(u32 *dst, u32 argb, int to_osd, int only_empty)
{
    u32 a = argb >> 24;
    if (!a) return;
    if (to_osd) {
        if (only_empty && (*dst & 0xFFu) != 0u) return;
        *dst = s43_to_osd(argb);
    } else {
        /* PC simulator: alpha-blend over already-rendered RGB background */
        u8 *p = (u8 *)dst;
        u32 r = (argb >> 16) & 0xFFu;
        u32 g = (argb >>  8) & 0xFFu;
        u32 b =  argb        & 0xFFu;
        if (a == 255u) {
            p[0] = (u8)r; p[1] = (u8)g; p[2] = (u8)b; p[3] = 255u;
        } else {
            u32 ia = 255u - a;
            p[0] = (u8)((r * a + p[0] * ia) / 255u);
            p[1] = (u8)((g * a + p[1] * ia) / 255u);
            p[2] = (u8)((b * a + p[2] * ia) / 255u);
        }
    }
}

/* Limit GPU/CPU cache maintenance to touched spans. No menu, font or
 * scratch access on the camera display thread. */
#ifndef HUD_BEGIN
#define HUD_BEGIN(p,n) ((void)0)
#define HUD_END(p,n) ((void)0)
#endif
static inline void hud_span(u32 *p, int n, u32 color, int osd, int dashed)
{
    if (n <= 0) return;
    HUD_BEGIN(p,n);
    for (int x=0; x<n; ++x)
        if (!dashed || (x&7)<5) hud_put_px(p+x,color,osd,1);
    HUD_END(p,n);
}

/* Compose all active live-view HUD elements onto 960x640 buffer.
 * chip_scratch must hold at least HUD_CHIP_W * HUD_CHIP_H u32s (33,280 bytes; reuse band buffer!).
 */
static void hud_g100d_draw(u32 *fb, int stride_words, int to_osd, u32 *chip_scratch)
{
    /* 1. Frame guide + Outside dim */
    int a = 0, b = 0;
    int kind = feat_guide_lines(0, 0, HUD_W, HUD_H, &a, &b);
    if (kind) {
        static const u8 DIM_A[6] = { 0, 51, 102, 153, 204, 255 };
        u8 da = (cfg.guide_dim > 0 && cfg.guide_dim <= 5) ? DIM_A[cfg.guide_dim] : 0u;
        u32 dim = (u32)da << 24, gc = feat_guide_colour();
        for (int y=0; y<HUD_H; ++y) {
            u32 *row = fb + y * stride_words;
            if (kind == 1) {
                if (y < a || y >= b+2) {
                    if (da) hud_span(row, HUD_W, dim, to_osd, 0);
                } else if (y < a+2 || y >= b) hud_span(row, HUD_W, gc, to_osd, 0);
            } else {
                if (da) {
                    hud_span(row, a, dim, to_osd, 0);
                    hud_span(row+b+2, HUD_W-b-2, dim, to_osd, 0);
                }
                hud_span(row+a, 2, gc, to_osd, 0);
                hud_span(row+b, 2, gc, to_osd, 0);
            }
        }
    }

    /* 2. Broadcast Safe Area (1 = 90% action, 2 = 80% title) */
    if (cfg.safe == 1 || cfg.safe == 2) {
        int mx = (cfg.safe == 1) ? (HUD_W / 20) : (HUD_W / 10); /* 48 or 96 */
        int my = (cfg.safe == 1) ? (HUD_H / 20) : (HUD_H / 10); /* 32 or 64 */
        int x0 = mx, x1 = HUD_W - 1 - mx;
        int y0 = my, y1 = HUD_H - 1 - my;
        u32 sc = RGBA(255, 255, 255, 140);
        u32 *rt = fb + y0 * stride_words;
        u32 *rb = fb + y1 * stride_words;
        hud_span(rt+x0, x1-x0+1, sc, to_osd, 1);
        hud_span(rb+x0, x1-x0+1, sc, to_osd, 1);
        for (int y = y0; y <= y1; y++) {
            if ((y & 7) < 5) {
                u32 *row = fb + y * stride_words;
                hud_span(row+x0, 1, sc, to_osd, 0);
                hud_span(row+x1, 1, sc, to_osd, 0);
            }
        }
    }

    /* 3. Status Chip / Boot Progress Chip (exact NOVA C_CHIP_INFO position: centered, y=160) */
    if (!chip_scratch) return;
    char txt[80];
    int ck = feat_chip_text(txt);
    if (ck && chip_scratch) {
        g_target(chip_scratch, 0, 0, HUD_CHIP_W, HUD_CHIP_H, HUD_CHIP_W);
        feat_draw_chip(HUD_CHIP_W, HUD_CHIP_H, txt, ck);
        g_noclip();
        int ox = (HUD_W - HUD_CHIP_W) / 2;
        int oy = HUD_CHIP_Y;
        for (int j = 0; j < HUD_CHIP_H; j++) {
            u32 *dst_row = fb + (oy + j) * stride_words + ox;
            const u32 *src_row = chip_scratch + j * HUD_CHIP_W;
            for (int i = 0; i < HUD_CHIP_W; i++) {
                u32 c = src_row[i];
                if (c >> 24) hud_put_px(&dst_row[i], c, to_osd, 0);
            }
        }
    }
}
