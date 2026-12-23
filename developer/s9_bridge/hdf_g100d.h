#pragma once
/* hdf_g100d.h - Optical Highlight Diffusion (HDF / Black Mist) & Film Halation
 * for Panasonic LUMIX DC-G100D (MC3231) YUV422 / YUV420 still JPEG pipeline.
 *
 * MC3231 JPEG buffer format (verified at 0x04b82164 & 0x04ebf31c):
 *   Y  plane: unsigned u8  [0..255], w x h, row stride y_pitch
 *   UV plane: interleaved signed s8 (Cb, Cr) [-128..+127], neutral = 0,
 *             w bytes (w/2 pairs) per row, row stride uv_pitch,
 *             h rows if fmt == 0 (YUV422), (h+1)/2 rows if fmt == 1 (YUV420).
 */
#include "plat.h"

/* Grid downscale shift for a given photo width (keeps grid ~200..360 wide). */
static inline int hdf_grid_shift(u32 w)
{
    if (w >= 3200u) return 4;
    if (w >= 1600u) return 3;
    if (w >= 800u)  return 2;
    return 1;
}

/* Required temporary scratch bytes for hdf_process_yuv().
 * Allocated transiently from OEM DRAM pool during still processing (0 static BSS). */
u32 hdf_scratch_bytes(u32 w, u32 h, int hdf_lv, int hal_lv);

/* In-place optical HDF (Black Mist) and/or CineStill-style red Halation on YUV planes.
 * hdf_lv: 0=Off, 1=Subtle(1/8), 2=Medium(1/4), 3=Strong(1/2)
 * hal_lv: 0=Off, 1=Subtle, 2=Strong
 * scratch: 4-byte aligned buffer of at least hdf_scratch_bytes(w, h, hdf_lv, hal_lv) bytes.
 * Returns 1 if processed, 0 on invalid arguments (leaving image untouched). */
int hdf_process_yuv(u8 *y_plane, signed char *uv_plane,
                    u32 w, u32 h, u32 y_pitch, u32 uv_pitch, u32 fmt,
                    int hdf_lv, int hal_lv,
                    void *scratch, u32 scratch_bytes);
