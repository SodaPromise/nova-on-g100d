/* Host-only stubs for the video controls. */
#pragma once
#include "plat.h"

static inline void g100d_apply_fhd_bitrate(int fhd_mode) { (void)fhd_mode; }
static inline void g100d_apply_4k_bitrate(int uhd_mode)  { (void)uhd_mode; }
static inline int  g100d_apply_rec_limit_ram(int remove_limit) { (void)remove_limit; return 4; }
static inline int  g100d_apply_sscan_ram(int on, u32 hz_x100) { (void)on; (void)hz_x100; return 1; }
static inline int  g100d_apply_opengate_ram(int mode) { (void)mode; return 1; }
static inline int  g100d_apply_alli_ram(int on) { (void)on; return 1; }
