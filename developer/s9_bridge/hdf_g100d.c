/* hdf_g100d.c - Integer-only optical Highlight Diffusion (Ricoh HDF / Black Mist)
 * and film-base red-orange Halation (CineStill 800T) for G100D YUV422/YUV420 stills.
 *
 * Zero floating-point, zero 64-bit division, zero libc, zero static BSS buffers.
 * Shadows and midtones outside bright halos are left bit-exact untouched via
 * zero-span culling during bilinear upsampling.
 */
#include "hdf_g100d.h"

typedef signed char s8;
typedef short s16;

static inline int clamp_i(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/* 1D horizontal box blur with edge clamping (running sum, O(w) per row). */
static void blur_h(const s16 *src, s16 *dst, int w, int h, int rad)
{
    if (rad <= 0) {
        int n = w * h;
        for (int i = 0; i < n; i++) dst[i] = src[i];
        return;
    }
    int div = 2 * rad + 1;
    int inv = (65536 + (div >> 1)) / div;
    for (int y = 0; y < h; y++) {
        const s16 *sr = src + y * w;
        s16 *dr = dst + y * w;
        int sum = (int)sr[0] * (rad + 1);
        for (int i = 1; i <= rad; i++) {
            int ix = i < w ? i : (w - 1);
            sum += sr[ix];
        }
        for (int x = 0; x < w; x++) {
            int v = sum >= 0 ? ((sum * inv + 32768) >> 16)
                             : -(((-sum) * inv + 32768) >> 16);
            dr[x] = (s16)v;
            int xr = x + rad + 1; if (xr >= w) xr = w - 1;
            int xl = x - rad;     if (xl < 0)  xl = 0;
            sum += (int)sr[xr] - (int)sr[xl];
        }
    }
}

/* 1D vertical box blur with edge clamping (running sum, O(h) per column). */
static void blur_v(const s16 *src, s16 *dst, int w, int h, int rad)
{
    if (rad <= 0) {
        int n = w * h;
        for (int i = 0; i < n; i++) dst[i] = src[i];
        return;
    }
    int div = 2 * rad + 1;
    int inv = (65536 + (div >> 1)) / div;
    for (int x = 0; x < w; x++) {
        int sum = (int)src[x] * (rad + 1);
        for (int i = 1; i <= rad; i++) {
            int iy = i < h ? i : (h - 1);
            sum += src[iy * w + x];
        }
        for (int y = 0; y < h; y++) {
            int v = sum >= 0 ? ((sum * inv + 32768) >> 16)
                             : -(((-sum) * inv + 32768) >> 16);
            dst[y * w + x] = (s16)v;
            int yb = y + rad + 1; if (yb >= h) yb = h - 1;
            int yt = y - rad;     if (yt < 0)  yt = 0;
            sum += (int)src[yb * w + x] - (int)src[yt * w + x];
        }
    }
}

/* 3-pass separable box blur -> smooth isotropic Gaussian approximation. */
static void gauss3(const s16 *src, s16 *out, s16 *tmp, int w, int h, int rad)
{
    blur_h(src, tmp, w, h, rad);
    blur_v(tmp, out, w, h, rad);
    blur_h(out, tmp, w, h, rad);
    blur_v(tmp, out, w, h, rad);
    blur_h(out, tmp, w, h, rad);
    blur_v(tmp, out, w, h, rad);
}

/* Dual-lobe PSF in-place on src_io using out_l1 and tmp as scratch planes. */
static void dual_lobe_consume(s16 *src_io, s16 *out_l1, s16 *tmp,
                              int w, int h, int r1, int g1, int r2, int g2, int rshift)
{
    int n = w * h;
    gauss3(src_io, out_l1, tmp, w, h, r1);
    gauss3(src_io, src_io, tmp, w, h, r2);
    for (int i = 0; i < n; i++) {
        int v = ((int)out_l1[i] * g1 + (int)src_io[i] * g2) >> rshift;
        src_io[i] = (s16)clamp_i(v, -32000, 32000);
    }
}

u32 hdf_scratch_bytes(u32 w, u32 h, int hdf_lv, int hal_lv)
{
    if (w < 64u || h < 64u || (hdf_lv <= 0 && hal_lv <= 0)) return 0u;
    int shf = hdf_grid_shift(w);
    u32 step = 1u << shf;
    u32 sw = (w + step - 1u) >> shf;
    u32 sh = (h + step - 1u) >> shf;
    u32 n = sw * sh;
    u32 planes = (hdf_lv > 0 && hal_lv > 0) ? 6u : (hdf_lv > 0 ? 5u : 3u);
    return (planes * n * (u32)sizeof(s16) + 63u) & ~63u;
}

int hdf_process_yuv(u8 *y_plane, s8 *uv_plane,
                    u32 w, u32 h, u32 y_pitch, u32 uv_pitch, u32 fmt,
                    int hdf_lv, int hal_lv,
                    void *scratch, u32 scratch_bytes)
{
    if (!y_plane || !uv_plane || !scratch) return 0;
    if (w < 64u || w > 6144u || h < 64u || h > 4608u) return 0;
    if (y_pitch < w || uv_pitch < w || (fmt != 0u && fmt != 1u)) return 0;
    if (hdf_lv < 0 || hdf_lv > 3 || hal_lv < 0 || hal_lv > 2) return 0;
    if (hdf_lv == 0 && hal_lv == 0) return 0;

    u32 need = hdf_scratch_bytes(w, h, hdf_lv, hal_lv);
    if (!need || scratch_bytes < need) return 0;

    int shf = hdf_grid_shift(w);
    int step = 1 << shf;
    int sw = (int)((w + (u32)step - 1u) >> shf);
    int sh = (int)((h + (u32)step - 1u) >> shf);
    int n = sw * sh;

    /* Scratch plane layout:
     *   HDF only (5):  p0=by/comp_y, p1=bcb/comp_cb, p2=bcr/comp_cr, p3=work, p4=tmp
     *   Hal only (3):  p0=bhal/comp_h, p1=work, p2=tmp
     *   Both (6):      p0..p2=HDF, p3=work, p4=tmp, p5=bhal/comp_h */
    s16 *p0 = (s16 *)scratch;
    s16 *p1 = p0 + n;
    s16 *p2 = p1 + n;
    s16 *g_by  = (hdf_lv > 0) ? p0 : 0;
    s16 *g_bcb = (hdf_lv > 0) ? p1 : 0;
    s16 *g_bcr = (hdf_lv > 0) ? p2 : 0;
    s16 *work  = (hdf_lv > 0) ? (p2 + n) : p1;
    s16 *tmp   = (hdf_lv > 0) ? (work + n) : p2;
    s16 *g_hal = (hal_lv > 0) ? ((hdf_lv > 0) ? (tmp + n) : p0) : 0;

    /* ---- Pass 1: Peak-channel highlight extraction & area-averaged downsample ---- */
    int sub = (step >= 4) ? 2 : 1;
    int uv_y_shift = (fmt == 1u) ? 1 : 0;
    int iw = (int)w, ih = (int)h;
    int any_highlight = 0;

    for (int gy = 0; gy < sh; gy++) {
        int y0 = gy << shf;
        int y1 = y0 + step; if (y1 > ih) y1 = ih;
        for (int gx = 0; gx < sw; gx++) {
            int x0 = gx << shf;
            int x1 = x0 + step; if (x1 > iw) x1 = iw;
            int sy = 0, scb = 0, scr = 0, shal = 0, cnt = 0;
            for (int y = y0; y < y1; y += sub) {
                const u8 *yr = y_plane + (u32)y * y_pitch;
                const s8 *uvr = uv_plane + (u32)(y >> uv_y_shift) * uv_pitch;
                for (int x = x0; x < x1; x += sub) {
                    int yv = (int)yr[x];
                    int uvx = x & ~1;
                    int cb = (int)uvr[uvx];
                    int cr = (int)uvr[uvx + 1];
                    int re = yv + cr + (cr >> 2) + (cr >> 3);
                    int be = yv + cb + (cb >> 1) + (cb >> 2);
                    int pk = yv;
                    if (re > pk) pk = re;
                    if (be > pk) pk = be;
                    if (pk > 255) pk = 255;

                    if (hdf_lv > 0 && pk > 186) {
                        int ex = pk - 186;
                        int e = (ex * ex * 220) >> 8; /* 0..4090 */
                        sy += e;
                        scb += (cb * e) >> 8;
                        scr += (cr * e) >> 8;
                    }
                    if (hal_lv > 0 && pk > 210) {
                        int ex = pk - 210;
                        shal += (ex * ex * 518) >> 8; /* 0..4096 */
                    }
                    cnt++;
                }
            }
            int idx = gy * sw + gx;
            if (cnt > 0) {
                if (hdf_lv > 0) {
                    int vy = sy / cnt;
                    if (vy) any_highlight = 1;
                    g_by[idx]  = (s16)vy;
                    g_bcb[idx] = (s16)(scb / cnt);
                    g_bcr[idx] = (s16)(scr / cnt);
                }
                if (hal_lv > 0) {
                    int vh = shal / cnt;
                    if (vh) any_highlight = 1;
                    g_hal[idx] = (s16)vh;
                }
            } else {
                if (hdf_lv > 0) { g_by[idx] = g_bcb[idx] = g_bcr[idx] = 0; }
                if (hal_lv > 0) { g_hal[idx] = 0; }
            }
        }
    }

    /* Fast exit if image has zero bright highlights (e.g. lens cap / dark scene). */
    if (!any_highlight) return 1;

    /* ---- Pass 2: Dual-lobe Gaussian PSF + color-coupled soft compression ---- */
    if (hdf_lv > 0) {
        static const u8 GT[4] = {0, 38, 72, 118};
        static const u8 GW[4] = {0, 26, 54, 96};
        int rt = sw / 54; if (rt < 2) rt = 2;
        int rw = sw / 14; if (rw < 6) rw = 6;
        int gt = (int)GT[hdf_lv], gw = (int)GW[hdf_lv];

        dual_lobe_consume(g_by,  work, tmp, sw, sh, rt, gt, rw, gw, 10);
        dual_lobe_consume(g_bcb, work, tmp, sw, sh, rt, gt, rw, gw, 10);
        dual_lobe_consume(g_bcr, work, tmp, sw, sh, rt, gt, rw, gw, 10);

        for (int i = 0; i < n; i++) {
            int ry = (int)g_by[i];
            if (ry <= 0) {
                g_by[i] = 0; g_bcb[i] = 0; g_bcr[i] = 0;
                continue;
            }
            int cy = (ry * 260) / (ry + 220);
            if (cy > 240) cy = 240;
            int denom = ry + 12;
            int ccb = ((int)g_bcb[i] * cy * 218) / (denom * 256);
            int ccr = ((int)g_bcr[i] * cy * 218) / (denom * 256);
            g_by[i]  = (s16)cy;
            g_bcb[i] = (s16)clamp_i(ccb, -128, 127);
            g_bcr[i] = (s16)clamp_i(ccr, -128, 127);
        }
    }

    if (hal_lv > 0) {
        static const u8 HG[3] = {0, 54, 92};
        int rh1 = sw / 85; if (rh1 < 2) rh1 = 2;
        int rh2 = sw / 32; if (rh2 < 4) rh2 = 4;
        int hg = (int)HG[hal_lv];

        dual_lobe_consume(g_hal, work, tmp, sw, sh, rh1, 180, rh2, 110, 10);
        for (int i = 0; i < n; i++) {
            int rh = ((int)g_hal[i] * hg) >> 8;
            if (rh <= 0) { g_hal[i] = 0; continue; }
            int ch = (rh * 255) / (rh + 180);
            if (ch > 240) ch = 240;
            g_hal[i] = (s16)ch;
        }
    }

    /* ---- Pass 3: Single-pass bilinear upsample + blend with zero-span culling ---- */
    int max_fy = (sh - 1) << 8;
    int max_fx = (sw - 1) << 8;
    int half_step = step >> 1;

    for (int y = 0; y < ih; y++) {
        int fy = (((y * 2 + 1) << 7) >> shf) - 128;
        if (fy < 0) fy = 0;
        else if (fy > max_fy) fy = max_fy;
        int gy0 = fy >> 8;
        int wy = fy & 255;
        int iwy = 256 - wy;
        int gy1 = (gy0 + 1 < sh) ? (gy0 + 1) : gy0;
        int row0 = gy0 * sw;
        int row1 = gy1 * sw;

        u8 *yr = y_plane + (u32)y * y_pitch;
        int do_uv = (fmt == 0u) || ((y & 1) == 0);
        s8 *uvr = do_uv ? (uv_plane + (u32)(y >> uv_y_shift) * uv_pitch) : 0;

        /* Walk output pixels in grid-cell spans aligned to bilinear cell boundaries.
         * Grid cell gx covers x where fx in [gx*256, (gx+1)*256), i.e., x in
         * [gx*step + half_step, (gx+1)*step + half_step), plus left edge [0, half_step). */
        int x = 0;
        while (x < iw) {
            int fx0 = (((x * 2 + 1) << 7) >> shf) - 128;
            int gx0, gx1, x_end;
            if (fx0 < 0) {
                gx0 = 0; gx1 = 0;
                x_end = half_step;
            } else if (fx0 >= max_fx) {
                gx0 = sw - 1; gx1 = sw - 1;
                x_end = iw;
            } else {
                gx0 = fx0 >> 8;
                gx1 = gx0 + 1;
                x_end = (gx1 << shf) + half_step;
            }
            if (x_end <= x) x_end = x + 1;
            if (x_end > iw) x_end = iw;

            /* Vertically interpolate left & right cell columns once per span! */
            int hy0 = 0, hy1 = 0, hcb0 = 0, hcb1 = 0, hcr0 = 0, hcr1 = 0;
            int hh0 = 0, hh1 = 0;
            if (hdf_lv > 0) {
                hy0  = (g_by[row0 + gx0]  * iwy + g_by[row1 + gx0]  * wy + 128) >> 8;
                hy1  = (g_by[row0 + gx1]  * iwy + g_by[row1 + gx1]  * wy + 128) >> 8;
                hcb0 = (g_bcb[row0 + gx0] * iwy + g_bcb[row1 + gx0] * wy + 128) >> 8;
                hcb1 = (g_bcb[row0 + gx1] * iwy + g_bcb[row1 + gx1] * wy + 128) >> 8;
                hcr0 = (g_bcr[row0 + gx0] * iwy + g_bcr[row1 + gx0] * wy + 128) >> 8;
                hcr1 = (g_bcr[row0 + gx1] * iwy + g_bcr[row1 + gx1] * wy + 128) >> 8;
            }
            if (hal_lv > 0) {
                hh0 = (g_hal[row0 + gx0] * iwy + g_hal[row1 + gx0] * wy + 128) >> 8;
                hh1 = (g_hal[row0 + gx1] * iwy + g_hal[row1 + gx1] * wy + 128) >> 8;
            }

            /* Zero-span culling: skip entire span if no bloom & no halation here! */
            if ((hy0 | hy1 | hh0 | hh1) == 0) {
                x = x_end;
                continue;
            }

            /* Fixed-point linear ramp across [x, x_end) */
            int wx = (gx0 == gx1) ? 0 : (fx0 & 255);
            int dwx = (gx0 == gx1) ? 0 : (256 >> shf);

            for (; x < x_end; x++, wx += dwx) {
                int iwx = 256 - wx;
                int y_orig = (int)yr[x];
                int y_new = y_orig;
                int inv_y = 255 - y_orig;
                int d_cb = 0, d_cr = 0;

                int uv_here = do_uv && ((x & 1) == 0) && (x + 1 < iw);
                if (hdf_lv > 0) {
                    int hy = (hy0 * iwx + hy1 * wx + 128) >> 8;
                    if (hy > 0) {
                        y_new += (hy * (255 - y_new)) >> 8;
                        if (uv_here) {
                            int hcb = (hcb0 * iwx + hcb1 * wx + 128) >> 8;
                            int hcr = (hcr0 * iwx + hcr1 * wx + 128) >> 8;
                            d_cb += (hcb * inv_y) >> 8;
                            d_cr += (hcr * inv_y) >> 8;
                        }
                    }
                }

                if (hal_lv > 0) {
                    int hh = (hh0 * iwx + hh1 * wx + 128) >> 8;
                    if (hh > 0) {
                        int ring = (hh * inv_y) >> 8;
                        y_new += (ring * 90) >> 8;
                        if (uv_here) {
                            d_cr += (ring * 165) >> 8;
                            d_cb -= (ring * 68) >> 8;
                        }
                    }
                }

                if (y_new > 255) y_new = 255;
                yr[x] = (u8)y_new;

                if (uv_here && (d_cb | d_cr)) {
                    int cb = (int)uvr[x]     + d_cb;
                    int cr = (int)uvr[x + 1] + d_cr;
                    uvr[x]     = (s8)clamp_i(cb, -128, 127);
                    uvr[x + 1] = (s8)clamp_i(cr, -128, 127);
                }
            }
        }
    }

    return 1;
}
