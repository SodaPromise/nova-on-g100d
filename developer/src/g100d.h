/* g100d.h - Panasonic DC-G100D (MC3231, fw V1.5, program base 0x04A80000) SDK definitions.
 * All addresses below are runtime RAM addresses (= 0x04A80000 + file offset in 03_program.bin).
 * Thumb functions are invoked with bit 0 set (| 1); ARM functions without bit 0.
 */
#ifndef G100D_H
#define G100D_H

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
typedef int            i32;

#define G100D_PROG_BASE      0x04A80000u
#define G100D_LDR_BASE       0x05380000u
#define G100D_LDR_MAX_BYTES  0x00040000u  /* 256 KiB code+rodata+data */

/* Magic at offset 0 of A:\G100DLDR.BIN ('G100'); Thumb entry at offset +4 (0x05380005) */
#define G100D_LDR_MAGIC      0x30303147u

/* File object filled by fs_open (0x1C..0x20 bytes on stack) */
typedef struct { u8 raw[0x20]; } fs_file;

#ifdef G100D_HOST_SIM
/* Host PC simulator stubs for firmware calls */
static inline void dcache_clean_inv(void *addr, u32 len) { (void)addr; (void)len; }
static inline void dcache_clean(void *addr, u32 len)     { (void)addr; (void)len; }
static inline void icache_inv_all(void)                  {}
static inline void g100d_icache_all_cores(void)          {}
#else
#define FW_THUMB(ret, name, off, ...) \
    static ret (* const name)(__VA_ARGS__) = (ret (*)(__VA_ARGS__))((G100D_PROG_BASE + (off)) | 1u)
#define FW_ARM(ret, name, off, ...) \
    static ret (* const name)(__VA_ARGS__) = (ret (*)(__VA_ARGS__))(G100D_PROG_BASE + (off))

/* ---- File I/O (E4 real-camera bit-exact verified) ---- */
FW_THUMB(int,       fs_open,       0x3E4968u, fs_file *f, const char *path, int mode, int access); /* read: (2, 0) */
FW_THUMB(int,       fs_read,       0x3E4B26u, fs_file *f, void *buf, u32 len);
FW_THUMB(int,       fs_write,      0x3E4B64u, fs_file *f, const void *buf, u32 len);
FW_THUMB(int,       fs_close,      0x3E4B18u, fs_file *f);
FW_THUMB(long long, fs_seek,       0x3E4BA0u, fs_file *f, int pad, long long off, int whence);
FW_THUMB(int,       fw_readfile,   0x3A560Au, const char *path, void *buf, u32 len);
/* ---- Directory scan (03_program.bin verified: 0x2CDCE4 / 0x2CD88C / 0x2CDA06) ---- */
FW_THUMB(int,       fs_get_volume, 0x2CDCE4u, int vol_id, void **vol_out);
FW_THUMB(int,       fs_find,       0x2CD88Cu, void *vol, void *spec, int *h, void *buf, int *found, u32 zero, int *h2);
FW_THUMB(int,       fs_find_close, 0x2CDA06u, int h, int h2);

/* ---- ARM Cache maintenance & memory (E4 real-camera verified) ---- */
FW_ARM(void,   dcache_clean_inv, 0x4A4050u, void *addr, u32 len);
FW_ARM(void,   dcache_clean,     0x4A4164u, void *addr, u32 len);
FW_ARM(void,   icache_inv_all,   0x4A4278u, void);
FW_ARM(void *, fw_memcpy,        0x2FA588u, void *dst, const void *src, u32 len);

/* ---- RTOS / Interrupts (03_program.bin verified) ---- */
typedef struct {
    u32  tskatr;
    u32  exinf;
    void (*task)(u32);
    int  itskpri;
    u32  stksz;
    void *stk;
} g100d_ctsk_t;
#define G100D_TA_ACT      2u
#define G100D_TCB_BASE    0x06DD3888u
#define G100D_TCB_STRIDE  0x144u

FW_THUMB(u32,  irq_lock,    0x2FA680u, void);
FW_THUMB(void, irq_restore, 0x2FA68Cu, u32 state);
FW_THUMB(int,  dly_tsk,     0x2FA7E4u, u32 ms);
FW_THUMB(int,  acre_tsk,    0x124DC8u, const g100d_ctsk_t *pk_ctsk);
#endif

/* ---- 3D LUT hardware pipeline (E1/E2/E4 real-camera verified) ---- */
#define G100D_LUT_APPLY_OFF   0x1F194Cu
#define G100D_LUT_APPLY_RAM   (G100D_PROG_BASE + G100D_LUT_APPLY_OFF)  /* 0x04C7194C */
#define G100D_LUT_HOOK_OFF    0x1F239Au
#define G100D_LUT_HOOK_RAM    (G100D_PROG_BASE + G100D_LUT_HOOK_OFF)   /* 0x04C7239A: bl #0x1F194C */
#define G100D_LUT_DIR_RAM     0x052A3FBCu                               /* 78 x 12B ROM LUT directory */
#define G100D_LUT_CACHED_ID   0x06A54770u                               /* u32[2] */

/* ---- Key & OSD anchors (unconditional key scan @0x2A2D1A bl #0x2A0AE8; LCD mgr @0x08623328) ---- */
#define G100D_OLD_KEY_HOOK_RAM (G100D_PROG_BASE + 0x3AF8D8u)           /* 0x04E2F8D8 (restore to stock) */
#define G100D_KEY_HOOK_OFF    0x2A2D1Au
#define G100D_KEY_HOOK_RAM    (G100D_PROG_BASE + G100D_KEY_HOOK_OFF)   /* 0x04D22D1A: bl #0x2A0AE8 */
#define G100D_KEY_ORIG_RAM    (G100D_PROG_BASE + 0x2A0AE8u)            /* 0x04D20AE8 */
#define G100D_KEY_MASK_TBL    0x05165AB8u
#define G100D_KEY_LIVE_STATE  0x06D1EC54u
#define G100D_UI_LCD_MGR_RAM  0x08623328u  /* pb1 0x054BECD4: [r0+0x2C] -> scr (OSD0/OSD1/idx) */
#define G100D_UI_EVF_MGR_RAM  0x08623360u  /* pb1 0x054BECE6: [r0+0x2C] -> evf scr */
#define G100D_DISP_SWAP_HOOK  0x054BEB94u  /* pb1: bl #0x054F3252 (34f0 5dfb) */
#define G100D_DISP_SWAP_ORIG  0x054F3252u
#define G100D_OSD_STATE_PTR   0x06A45F74u

/* ---- Plane A/B/C overlay visibility control (exact twin of GX80 NOVA disp.c) ---- */
#define G100D_VIS_HOOK_RAM    (G100D_PROG_BASE + 0x182520u) /* 0x04C02520: bl #0x31931A (96f1 fbfe) */
#define G100D_VIS_APPLY_RAM   (G100D_PROG_BASE + 0x31931Au) /* 0x04D9931A */

/* ---- Touchscreen dispatch hooks (evm_touch.c) ---- */
#define G100D_OLD_TDOWN_HOOK  (G100D_PROG_BASE + 0x40C200u) /* old v3.0 hook -> restore to stock */
#define G100D_OLD_TDRAG_HOOK  (G100D_PROG_BASE + 0x40C216u) /* old v3.0 hook -> restore to stock */
#define G100D_TOUCH_DISP1_HOOK (G100D_PROG_BASE + 0x40C636u) /* 0x04E8C636: bl #0x40C104 (fff7 65fd) */
#define G100D_TOUCH_DISP2_HOOK (G100D_PROG_BASE + 0x40CCD0u) /* 0x04E8CCD0: bl #0x40C104 (fff7 18fa) */
#define G100D_TOUCH_AF_HOOK    (G100D_PROG_BASE + 0x40C5F4u) /* 0x04E8C5F4: bl #0x3F111C (e4f7 92fd) */
#ifndef G100D_HOST_SIM
FW_THUMB(void, vis_lock13_acq, 0x1823DCu, u32 id, u32 *ctx);
FW_THUMB(void, vis_lock13_rel, 0x182980u, u32 id, u32 *ctx);
FW_THUMB(void, vis_reapply_fw, 0x182416u, u32 out, u32 mask, u32 use_cached);
#endif

/* ---- Live RTC clock & battery state (03_program.bin verified) ---- */
#define G100D_RTC_BUF_RAM     0x06A537E7u /* [0]=yr, [1]=mon, [2]=day, [3]=hr(0..23), [4]=min(0..59), [5]=sec */
#define G100D_RTC_HMS_RAM     0x06A537C4u /* [0]=hr, [1]=min, [2]=sec (rtc_msec_ctrl.c) */
#define G100D_BATT_CODE_RAM   0x04AA9216u /* u16 from battery_new.c 0x3C826C: 0=AC, 1=100%, 2=75%, 3=50%, 4=20%, 5+=5% */

/* 32-bit key bitmasks decoded from 0x05165AB8 table */
#define GKEY_LEFT     0x00000001u
#define GKEY_RIGHT    0x00000002u
#define GKEY_UP       0x00000004u
#define GKEY_DOWN     0x00000008u
#define GKEY_CENTER   0x00000010u
#define GKEY_PLAY     0x00000020u
#define GKEY_DISP     0x00000040u
#define GKEY_DEL      0x00000080u
#define GKEY_FN1      0x00080000u
#define GKEY_FN2      0x00100000u
#define GKEY_FN3      0x00200000u
#define GKEY_FN4      0x00400000u
#define GKEY_DIAL_L   0x04000000u
#define GKEY_DIAL_R   0x08000000u

#ifndef G100D_HOST_SIM
/* Inner-shareable I-cache & branch predictor invalidation (all Cortex-A7 cores) */
static inline void g100d_icache_all_cores(void)
{
    u32 z = 0;
    __asm__ volatile(
        "mcr p15, 0, %0, c7, c1, 0\n"  /* ICIALLUIS */
        "mcr p15, 0, %0, c7, c1, 6\n"  /* BPIALLIS  */
        "dsb sy\n"
        "isb sy\n"
        : : "r"(z) : "memory"
    );
}
#endif

#endif
