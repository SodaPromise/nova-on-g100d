/* livend_g100d.h - 12-bit packed RAW unbiased running-average kernel for G100D LiveND.
 * Hooks Panasonic DC-G100D V1.5 Live View Composite merge workers (0x04DE5090 / 0x04DE5222 / 0x04DE53CA).
 * 100% re-entrant (3 concurrent Cortex-A7 worker threads), zero mutable globals, zero heap/BSS.
 */
#ifndef LIVEND_G100D_H
#define LIVEND_G100D_H

#include "plat.h"

/* Merge one 128-byte chunk (8 x 16-byte blocks = 80 packed 12-bit Bayer RAW pixels):
 *   prev       : previous composite average (1..(N-1))
 *   cur        : newly captured raw frame N
 *   out        : output composite average (1..N)
 *   frame      : firmware Live Composite counter *(u32*)(0x06A46A3C + 0x28)
 *                (3 = 2nd light frame -> N=2; k+1 = k-th light frame -> N=k)
 *   max_frames : 0 = unlimited; >0 = freeze composite once N > max_frames
 */
void livend_merge_80px(const u32 *prev, const u32 *cur, u32 *out, u32 frame, u32 max_frames);

/* Map livend_mode (0..6) -> max light frames (0 = off or unlimited, 4/8/16/32/64 = ND4..ND64). */
u32 livend_target_frames(int mode);

#endif
