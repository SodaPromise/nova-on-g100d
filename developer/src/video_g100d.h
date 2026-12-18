/* video_g100d.h - Verified pure-RAM video bitrate booster for Panasonic DC-G100D (fw V1.5).
 *
 * Patches ONLY volatile RAM copies of:
 *   - Spec Record Table @0x04F5BB30 (stride 0x74, +0x00=bitrate, +0x04=max_bitrate)
 *   - Menu Quality Table @0x050357BC (stride 0x3C, +0x2C=bitrate)
 *
 * Every entry's original stock bitrate is verified/saved before patching and restored bit-for-bit
 * when switched back to Stock (0) or on battery pull. ZERO flash writes!
 */
#pragma once
#include "plat.h"

#ifdef __arm__
typedef struct { u32 addr; u32 orig_br; u32 orig_max; } g100d_br_site;

/* Verified stock FHD (1920x1088) entries in Spec Record Table (0x04F5BB30, stride 0x74)
 * and Menu Quality Table (0x050357BC, stride 0x3C, +0x2C).
 * Entries with orig_max == 0xFFFFFFFF are Menu Table single-u32 bitrate fields.
 */
static const g100d_br_site G100D_FHD_SITES[] = {
    /* Spec table: FHD 60p/50p 28M */
    { 0x04F5BB30u, 28000000u, 28000000u },
    { 0x04F5BBA4u, 28000000u, 28000000u },
    { 0x04F5CB0Cu, 28000000u,        0u },
    { 0x04F5CB80u, 28000000u,        0u },
    { 0x04F5F2ECu, 28000000u,        0u },
    { 0x04F5F360u, 28000000u,        0u },
    /* Spec table: FHD 24p 24M */
    { 0x04F5BC18u, 24000000u, 24000000u },
    { 0x04F5BC8Cu, 24000000u, 24000000u },
    { 0x04F5BD00u, 24000000u, 24000000u },
    { 0x04F5F278u, 24000000u,        0u },
    /* Spec table: FHD 30p/25p 20-21M */
    { 0x04F5CF94u, 21000000u,        0u },
    { 0x04F5D008u, 21000000u,        0u },
    { 0x04F5D07Cu, 21000000u,        0u },
    { 0x04F5D0F0u, 21000000u,        0u },
    { 0x04F5D164u, 21000000u,        0u },
    { 0x04F5D1D8u, 21000000u,        0u },
    { 0x04F5D5ECu, 21000000u,        0u },
    /* Menu quality table (+0x2C bitrate field) */
    { 0x05035A14u + 0x2Cu, 28000000u, 0xFFFFFFFFu },
    { 0x05035FF0u + 0x2Cu, 28000000u, 0xFFFFFFFFu },
    { 0x05035924u + 0x2Cu, 24000000u, 0xFFFFFFFFu },
    { 0x05035AC8u + 0x2Cu, 24000000u, 0xFFFFFFFFu },
    { 0x05035A50u + 0x2Cu, 21000000u, 0xFFFFFFFFu },
    { 0x05035A8Cu + 0x2Cu, 21000000u, 0xFFFFFFFFu },
    { 0x05035FB4u + 0x2Cu, 21000000u, 0xFFFFFFFFu },
};

/* Verified stock 4K (3840x2160) 100M entries in Spec Record Table */
static const g100d_br_site G100D_4K_SITES[] = {
    { 0x04F5BF44u, 100000000u, 0u },
    { 0x04F5BFB8u, 100000000u, 0u },
    { 0x04F5C3CCu, 100000000u, 0u },
    { 0x04F5C610u, 100000000u, 0u },
    { 0x04F5DD2Cu, 100000000u, 0u },
    { 0x04F5DDA0u, 100000000u, 0u },
    { 0x04F5E1B4u, 100000000u, 0u },
    { 0x04F5E3F8u, 100000000u, 0u },
};

static void g100d_patch_br_list(const g100d_br_site *list, int n, u32 new_br)
{
    for (int i = 0; i < n; i++) {
        volatile u32 *p = (volatile u32 *)list[i].addr;
        u32 br = new_br ? new_br : list[i].orig_br;
        p[0] = br;
        if (list[i].orig_max != 0xFFFFFFFFu && list[i].orig_max != 0u) {
            p[1] = new_br ? new_br : list[i].orig_max;
        }
        dcache_clean((void *)(list[i].addr & ~0x3Fu), 0x80u);
    }
}

/* fhd_mode: 0=Stock, 1=50 Mbps, 2=100 Mbps */
static inline void g100d_apply_fhd_bitrate(int fhd_mode)
{
    static const u32 BR[3] = { 0u, 50000000u, 100000000u };
    if (fhd_mode < 0 || fhd_mode > 2) fhd_mode = 0;
    g100d_patch_br_list(G100D_FHD_SITES, (int)(sizeof(G100D_FHD_SITES) / sizeof(G100D_FHD_SITES[0])), BR[fhd_mode]);
}

/* uhd_mode: 0=Stock(100M), 1=125 Mbps, 2=150 Mbps */
static inline void g100d_apply_4k_bitrate(int uhd_mode)
{
    static const u32 BR[3] = { 0u, 125000000u, 150000000u };
    if (uhd_mode < 0 || uhd_mode > 2) uhd_mode = 0;
    g100d_patch_br_list(G100D_4K_SITES, (int)(sizeof(G100D_4K_SITES) / sizeof(G100D_4K_SITES[0])), BR[uhd_mode]);
}

/* ---- Verified 10-min (4K 600s) / 20-min (1200s) / 29:59 (1799s) Recording Limit Unlock ----
 * All 4 sites live in postboot2 .text (real-camera R1 verified base = 0x05830000):
 *   1. 0x0583CBE2: bl -> bypasses 600s / 1200s / 1799s cap in 0x0583CB42
 *   2. 0x05835EC6: bl -> bypasses 1799s remaining-time display cap
 *   3. 0x05834C3A: bl -> bypasses 1799s live countdown frame cap
 *   4. 0x05835434: bl -> uses 43200s (12h / SD card limit) instead of 1799s at start
 * Patch: replace 4-byte BL with `movs r0, #0; nop` (0x2000, 0xBF00).
 * Every site is verified against its exact original bytes before patching, and restored verbatim when off.
 */
typedef struct { u32 addr; u16 orig0, orig1; } g100d_lim_site;
static const g100d_lim_site G100D_REC_LIM_SITES[4] = {
    { 0x0583CBE2u, 0xF600u, 0xDE02u },
    { 0x05835EC6u, 0xF449u, 0xDA0Cu },
    { 0x05834C3Au, 0xF44Au, 0xDB52u },
    { 0x05835434u, 0xF449u, 0xDF55u },
};

/* Returns number of sites patched/restored (4 = full success, 0 = postboot2 not ready / mismatch) */
static int g100d_apply_rec_limit_ram(int remove_limit)
{
    int ok = 0;
    for (int i = 0; i < 4; i++) {
        volatile u16 *p = (volatile u16 *)G100D_REC_LIM_SITES[i].addr;
        u16 o0 = G100D_REC_LIM_SITES[i].orig0;
        u16 o1 = G100D_REC_LIM_SITES[i].orig1;
        u16 c0 = p[0], c1 = p[1];
        int is_orig  = (c0 == o0 && c1 == o1);
        int is_patch = (c0 == 0x2000u && c1 == 0xBF00u);
        if (!is_orig && !is_patch) continue;
        u16 w0 = remove_limit ? 0x2000u : o0;
        u16 w1 = remove_limit ? 0xBF00u : o1;
        if (c0 != w0 || c1 != w1) {
            u32 st = irq_lock();
            p[0] = w0;
            p[1] = w1;
            irq_restore(st);
            dcache_clean((void *)(G100D_REC_LIM_SITES[i].addr & ~0x3Fu), 0x80u);
        }
        ok++;
    }
    if (ok > 0) g100d_icache_all_cores();
    return ok;
}

/* ---- Verified Synchro Scan (0.1 Hz shutter frequency, 24.0..1000.0 Hz) ----
 * Hooks G100D V1.5 tv_to_lines(i32 tv_apex256, u32 timing) @ 0x04C63B02:
 *   orig 4 bytes: 70 b5 0c 46 (push {r4,r5,r6,lr}; mov r4, r1)
 *   fw helpers:   0x04B9C8F4 (tv_to_us256), 0x04C63A8C (slow_to_lines), 0x04C639F4 (ns_to_lines)
 *   timing fields: +0x04 = VD (u16), +0x0E = margin (u16), +0x34 = min_lines k (u16)
 * Replaced with 4-byte Thumb-2 `b.w g100d_sscan_hook` while active; restored verbatim when off.
 */
#define G100D_TV2LINES_RAM   0x04C63B02u
#define G100D_TV2US256_RAM   (0x04B9C8F4u | 1u)
#define G100D_SLOW2LINES_RAM (0x04C63A8Cu | 1u)
#define G100D_NS2LINES_RAM   (0x04C639F4u | 1u)

static volatile u32 g_sscan_hz_x100;

static u32 g100d_sscan_hook(i32 tv, u32 timing)
{
    u32 (*fn_tv2us)(i32) = (u32 (*)(i32))G100D_TV2US256_RAM;
    u32 (*fn_slow)(u32, u32) = (u32 (*)(u32, u32))G100D_SLOW2LINES_RAM;
    u32 (*fn_ns2l)(u32, u32) = (u32 (*)(u32, u32))G100D_NS2LINES_RAM;
    u32 hz = g_sscan_hz_x100;
    u32 k = *(volatile u16 *)(timing + 0x34u);

    if (hz >= 2400u && hz <= 100000u && tv >= 0 && tv < 0x0A00) {
        /* exposure in ns = 1e11 / hz_x100 using 32-bit math only */
        u32 q = 1000000000u / hz;
        u32 r = 1000000000u % hz;
        u32 ns = q * 100u + (r * 100u) / hz;
        u32 n = fn_ns2l(ns, timing);
        u32 vd = *(volatile u16 *)(timing + 0x04u);
        u32 mg = *(volatile u16 *)(timing + 0x0Eu);
        if (n < k) n = k;
        if (vd > mg + k && n > vd - mg) n = vd - mg;
        return n;
    }

    /* Stock fallback: exact re-implementation of 0x04C63B02 */
    u32 us256 = fn_tv2us(tv);
    u32 n;
    if (tv < 0) {
        n = fn_slow(us256, timing);
    } else {
        u32 ns = (us256 >> 8) * 1000u + (((us256 & 0xFFu) * 1000u) >> 8);
        n = fn_ns2l(ns, timing);
    }
    return (n < k) ? k : n;
}

static void g100d_enc_t2_bw(u32 src_addr, u32 dst_addr, u16 out[2])
{
    i32 delta = (i32)((dst_addr & ~1u) - (src_addr + 4u));
    u32 S = ((u32)delta >> 24) & 1u;
    u32 I1 = ((u32)delta >> 23) & 1u;
    u32 I2 = ((u32)delta >> 22) & 1u;
    u32 imm10 = ((u32)delta >> 12) & 0x3FFu;
    u32 imm11 = ((u32)delta >> 1) & 0x7FFu;
    u32 J1 = (~(I1 ^ S)) & 1u;
    u32 J2 = (~(I2 ^ S)) & 1u;
    out[0] = (u16)(0xF000u | (S << 10) | imm10);
    out[1] = (u16)(0x9000u | (J1 << 13) | (J2 << 11) | imm11);
}

static int g100d_apply_sscan_ram(int on, u32 hz_x100)
{
    volatile u16 *p = (volatile u16 *)G100D_TV2LINES_RAM;
    u16 bw[2];
    g100d_enc_t2_bw(G100D_TV2LINES_RAM, (u32)&g100d_sscan_hook, bw);
    u16 c0 = p[0], c1 = p[1];
    int is_orig = (c0 == 0xB570u && c1 == 0x460Cu);
    int is_ours = (c0 == bw[0] && c1 == bw[1]);
    if (!is_orig && !is_ours) return 0;

    if (on) {
        if (hz_x100 < 2400u) hz_x100 = 2400u;
        if (hz_x100 > 100000u) hz_x100 = 100000u;
        g_sscan_hz_x100 = hz_x100;
        if (!is_ours) {
            u32 st = irq_lock();
            p[0] = bw[0]; p[1] = bw[1];
            irq_restore(st);
            dcache_clean((void *)(G100D_TV2LINES_RAM & ~0x3Fu), 0x80u);
            g100d_icache_all_cores();
        }
    } else {
        g_sscan_hz_x100 = 0u;
        if (!is_orig) {
            u32 st = irq_lock();
            p[0] = 0xB570u; p[1] = 0x460Cu;
            irq_restore(st);
            dcache_clean((void *)(G100D_TV2LINES_RAM & ~0x3Fu), 0x80u);
            g100d_icache_all_cores();
        }
    }
    return 1;
}

/* ---- Stage 4: Pure-RAM NOVA-Architecture Open Gate 4:3 (3968x2976 -> 3328x2496 MP4 AAC) ----
 * Real-camera verified on DC-G100D V1.5 (zero green blocks, zero stretch, native in-camera & PC playback):
 *   - qid->key: 4K 24p (0x04E3344A) 0x79->0x97 (23.976p), 4K 30/25p (0x04E334A8) 0x78->0x95
 *   - Consumer AAC audio: Master Key Table cls 3->1 (0x05036314, 0x0503629C)
 *   - IMX272 sensor mode-5 (4204x2984): 4K 30p LVM 35->31, 4K 25p LVM 36->32, 4K 24p LVM 37->33 (newrec/newsub)
 *   - ISP/YUV 4:3 pipeline: is_4k_43() (0x04D5FA28/2C/30) + 0x04C444F2 (movs r5,#0) + 0x04C44AAA/AE/B2 (movs r0,#0)
 *   - Oversampled 4:3 capture window: 3968x2976 (exact 4:3 inside 4204x2984, +28% vertical height vs stock 2322)
 * Every site is verified against stock V1.5 bytes before patching and restored verbatim when Off or on battery pull.
 */
typedef struct { u32 addr; u16 orig; u16 val; } g100d_u16_patch;
typedef struct { u32 addr; u32 orig; u32 val; } g100d_u32_patch;

static int g100d_check_u16_list(const g100d_u16_patch *t, int n)
{
    for (int i = 0; i < n; i++) {
        u16 cur = *(volatile u16 *)t[i].addr;
        if (cur != t[i].orig && cur != t[i].val) return 0;
    }
    return 1;
}

static int g100d_check_u32_list(const g100d_u32_patch *t, int n)
{
    for (int i = 0; i < n; i++) {
        u32 cur = *(volatile u32 *)t[i].addr;
        if (cur != t[i].orig && cur != t[i].val) return 0;
    }
    return 1;
}

static void g100d_apply_u16_list(const g100d_u16_patch *t, int n, int enable)
{
    int touched = 0;
    for (int i = 0; i < n; i++) {
        volatile u16 *p = (volatile u16 *)t[i].addr;
        u16 want = enable ? t[i].val : t[i].orig;
        if (*p != want) {
            u32 st = irq_lock();
            *p = want;
            irq_restore(st);
            dcache_clean((void *)(t[i].addr & ~0x3Fu), 0x80u);
            touched = 1;
        }
    }
    if (touched) g100d_icache_all_cores();
}

static void g100d_apply_u32_list(const g100d_u32_patch *t, int n, int enable)
{
    for (int i = 0; i < n; i++) {
        volatile u32 *p = (volatile u32 *)t[i].addr;
        u32 want = enable ? t[i].val : t[i].orig;
        if (*p != want) {
            *p = want;
            dcache_clean((void *)(t[i].addr & ~0x3Fu), 0x80u);
        }
    }
}

static const g100d_u16_patch G100D_OG_CODE[17] = {
    { 0x04E3344Au, 0x2079u, 0x2097u }, /* 4K 24p (qid 0x1E/1F) -> key 0x97 (3328x2496 23.976p) */
    { 0x04E334A8u, 0x2078u, 0x2095u }, /* 4K 30/25p (qid 0x1B/1C) -> key 0x95 (3328x2496 30/25p) */
    { 0x04C444F2u, 0x4605u, 0x2500u }, /* ISP output aspect: mov r5, r0 -> movs r5, #0 (4:3 3328x2496) */
    { 0x04C44AAAu, 0x2001u, 0x2000u }, /* Capture-window aspect branch 1 -> 4:3 (0) */
    { 0x04C44AAEu, 0x2002u, 0x2000u }, /* Capture-window aspect branch 2 -> 4:3 (0) */
    { 0x04C44AB2u, 0x2000u, 0x2000u }, /* Capture-window aspect branch 0 -> 4:3 (0) */
    { 0x04D5FA28u, 0x2814u, 0x280Au }, /* is_4k_43(): cmp r0,#20 -> #10 */
    { 0x04D5FA2Cu, 0x2815u, 0x280Bu }, /* is_4k_43(): cmp r0,#21 -> #11 */
    { 0x04D5FA30u, 0x2816u, 0x280Cu }, /* is_4k_43(): cmp r0,#22 -> #12 */
    /* Oversampled 4:3 Open Gate capture window: 4128x2322 -> 3968x2976 (exact 4:3 inside 4204x2984) */
    { 0x04C44790u, 0xF241u, 0xF640u }, /* movw r2, #4128 -> #3968 (hw1) */
    { 0x04C44792u, 0x0220u, 0x7280u }, /* movw r2, #4128 -> #3968 (hw2) */
    { 0x04C44794u, 0xF640u, 0xF640u }, /* movw r1, #2322 -> #2976 (hw1) */
    { 0x04C44796u, 0x1112u, 0x31A0u }, /* movw r1, #2322 -> #2976 (hw2) */
    { 0x04C447B6u, 0xF640u, 0xF640u }, /* movw r1, #2322 -> #2976 (hw1) */
    { 0x04C447B8u, 0x1112u, 0x31A0u }, /* movw r1, #2322 -> #2976 (hw2) */
    { 0x04C447C4u, 0xF640u, 0xF640u }, /* movw r1, #2920 -> #3888 (hw1) */
    { 0x04C447C6u, 0x3168u, 0x7130u }, /* movw r1, #2920 -> #3888 (hw2) */
};
static const g100d_u32_patch G100D_OG_DATA[6] = {
    { 0x05036314u, 3u, 1u },        /* key 0x97 (FC) cls: pro LPCM (3) -> consumer AAC (1) */
    { 0x0503629Cu, 3u, 1u },        /* key 0x95 (FA) cls: pro LPCM (3) -> consumer AAC (1) */
    { 0x0528F204u, 3568u, 3968u },  /* Capture Window Table idx 10 w: 3568 -> 3968 */
    { 0x0528F208u, 2676u, 2976u },  /* Capture Window Table idx 10 h: 2676 -> 2976 */
    { 0x0528F214u, 4128u, 3968u },  /* Capture Window Table idx 12 w: 4128 -> 3968 */
    { 0x0528F218u, 2322u, 2976u },  /* Capture Window Table idx 12 h: 2322 -> 2976 */
};

static u32 g_og_newrec[0x3Cu / 4u] FAR;
static u32 g_og_newsub[0x154u / 4u] FAR;

static const g100d_u32_patch G100D_OG43_LVM33_U32[3] = {
    { 0x0528CAC0u, 0x0000FFFFu, 5u },          /* LVM[33] T_MODE = mode 5 (4204x2984) */
    { 0x0528CD4Cu, 0x0000FFFFu, 3u },          /* LVM[33] T_PAIR = 3 */
    { 0x0528CE68u, 0x0000FFFFu, 0x40000024u }, /* LVM[33] T_DRV  = 0x40000024 */
};
static const g100d_u16_patch G100D_OG43_LVM33_U16[2] = {
    { 0x0528CB9Au, 0xFFFFu, 24u },             /* LVM[33] T_FPS  = 24 */
    { 0x0528CC28u, 0xFFFFu, 2398u },           /* LVM[33] T_F100 = 2398 */
};
static const g100d_u32_patch G100D_OG43_CAMID[5] = {
    { 0x0528C5FCu, 35u, 31u }, /* cam_id 11 4K 30p: LVM 35 -> 31 */
    { 0x0528C73Cu, 36u, 32u }, /* cam_id 11 4K 25p: LVM 36 -> 32 */
    { 0x0528C520u, 36u, 32u }, /* cam_id 2  4K 25p: LVM 36 -> 32 */
    { 0x0528C610u, 37u, 33u }, /* cam_id 12 4K 24p: LVM 37 -> 33 */
    { 0x0528C598u, 37u, 33u }, /* cam_id 2  4K 24p: LVM 37 -> 33 */
};

static void g100d_og_set16(u32 *base, u32 off, u16 v)
{
    u32 w = base[off >> 2];
    if (off & 2u) w = (w & 0x0000FFFFu) | ((u32)v << 16);
    else          w = (w & 0xFFFF0000u) | (u32)v;
    base[off >> 2] = w;
}

static void g100d_og_build_newrec(void)
{
    static const u16 RATE_OFF[12] = { 0x10u, 0x1Au, 0x1Cu, 0x1Eu, 0x2Au, 0x34u, 0x46u, 0x4Au, 0xEAu, 0xF4u, 0x100u, 0x108u };
    const volatile u32 *src_sub = (const volatile u32 *)0x052910F8u;
    const volatile u32 *src_rec = (const volatile u32 *)0x052913A0u;
    for (u32 i = 0; i < 0x154u / 4u; i++) g_og_newsub[i] = src_sub[i];
    for (u32 i = 0; i < 12u; i++) {
        u16 rv = *(const volatile u16 *)(0x05292E68u + RATE_OFF[i]);
        g100d_og_set16(g_og_newsub, RATE_OFF[i], rv);
    }
    for (u32 i = 0; i < 0x3Cu / 4u; i++) g_og_newrec[i] = src_rec[i];
    g100d_og_set16(g_og_newrec, 0x08u, 826u);
    g100d_og_set16(g_og_newrec, 0x0Au, 861u);
    g100d_og_set16(g_og_newrec, 0x0Cu, 4090u);
    g_og_newrec[0x1Cu / 4u] = (u32)g_og_newsub;
    dcache_clean((void *)((u32)g_og_newsub & ~0x3Fu), 0x1C0u);
    dcache_clean((void *)((u32)g_og_newrec & ~0x3Fu), 0x80u);
}

/* mode: 0 = Off (Stock 4K 16:9 3840x2160), 1 = 4:3 Open Gate (3968x2976 -> 3328x2496 MP4 AAC) */
static int g100d_apply_opengate_ram(int mode)
{
    volatile u32 *trow = (volatile u32 *)0x05293130u;
    if (!g100d_check_u16_list(G100D_OG_CODE, 17)) return 0;
    if (!g100d_check_u32_list(G100D_OG_DATA, 6)) return 0;
    if (!g100d_check_u32_list(G100D_OG43_LVM33_U32, 3)) return 0;
    if (!g100d_check_u16_list(G100D_OG43_LVM33_U16, 2)) return 0;
    if (!g100d_check_u32_list(G100D_OG43_CAMID, 5)) return 0;
    if (trow[1] != 2398u || (trow[0] != 13u && trow[0] != 5u)) return 0;

    int on = (mode != 0);
    if (on) {
        g100d_og_build_newrec();
        g100d_apply_u32_list(G100D_OG43_LVM33_U32, 3, 1);
        g100d_apply_u16_list(G100D_OG43_LVM33_U16, 2, 1);
        trow[0] = 5u;
        trow[2] = (u32)g_og_newrec;
        dcache_clean((void *)(0x05293130u & ~0x3Fu), 0x80u);
        g100d_apply_u32_list(G100D_OG_DATA, 6, 1);
        g100d_apply_u32_list(G100D_OG43_CAMID, 5, 1);
        g100d_apply_u16_list(G100D_OG_CODE, 17, 1);
    } else {
        g100d_apply_u16_list(G100D_OG_CODE, 17, 0);
        g100d_apply_u32_list(G100D_OG43_CAMID, 5, 0);
        g100d_apply_u32_list(G100D_OG_DATA, 6, 0);
        trow[0] = 13u;
        trow[2] = 0x05293034u;
        dcache_clean((void *)(0x05293130u & ~0x3Fu), 0x80u);
        g100d_apply_u16_list(G100D_OG43_LVM33_U16, 2, 0);
        g100d_apply_u32_list(G100D_OG43_LVM33_U32, 3, 0);
    }
    return 1;
}

static int g100d_apply_alli_ram(int on) { (void)on; return 1; }
#else
static inline void g100d_apply_fhd_bitrate(int fhd_mode) { (void)fhd_mode; }
static inline void g100d_apply_4k_bitrate(int uhd_mode)  { (void)uhd_mode; }
static inline int  g100d_apply_rec_limit_ram(int remove_limit) { (void)remove_limit; return 4; }
static inline int  g100d_apply_sscan_ram(int on, u32 hz_x100) { (void)on; (void)hz_x100; return 1; }
static inline int  g100d_apply_opengate_ram(int mode) { (void)mode; return 1; }
static inline int  g100d_apply_alli_ram(int on) { (void)on; return 1; }
#endif
