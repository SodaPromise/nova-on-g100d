"""Build a local copy of the V9.083 platform with the menu slice shared by the test and nova_task."""
def port(s):
 def edit(old,new):
  nonlocal s
  assert s.count(old)==1,old
  s=s.replace(old,new)
 edit('#include "menu.h"','''#include "menu.h"
#include "s9menu.h"
#include "scale43_fast.h"
#include "hdf_g100d.h"
#include "livend_g100d.h"
extern u32 __far_ldr_start[];
extern u32 __far_ldr_end[];
extern int g_prewarm_only;
extern volatile u32 g_text_cut;
static volatile u32 g_need_prewarm;
#define GKEY_SHUTTER_HALF 0x00000100u
#define GKEY_SHUTTER_FULL 0x00000200u
static volatile u32 g_shutter_exit;
static volatile u32 g_last_shutter, g_last_rec;
extern int g100d_menu_dial_horiz(void);
static volatile u32 g_open_mode; /* 1=S9 menu (short MENU), 2=classic NOVA (hold combo) */
static volatile u32 g_replay_bits, g_replay_scans;
static u32 g_ui_hook_ok;
extern void g100d_og_poll(void);
extern void g100d_vlog_poll(void);
int g100d_is_4kphoto(void)
{
    return (((*(volatile u16 *)0x08662A3Cu & 0x0200u) != 0u) ||
            (*(volatile u8 *)0x0865FA10u != 0u));
}
int g100d_rec_fmt_is_mp4(void)
{
    return (*(volatile u8 *)0x08662A26u == 5u);
}
int g100d_native_vlog(void)
{
    u8 ps = *(volatile u8 *)0x0865F434u;
    if (ps == 0x0Eu) return 1;
    if (ps >= 7u && ps <= 10u) return (*(volatile u8 *)0x0865F43Eu == 0x0Eu);
    return 0;
}
typedef int (*gd_send_fn_t)(u32,u32,u32,u32,u32,u32,u32,u32);
typedef void (*gd_disp_fn_t)(const u32*);
typedef int (*gd_req_fn_t)(int,int,int,int);
extern gd_req_fn_t volatile gd_worker;
extern gd_send_fn_t volatile gd_ui_send;
extern gd_disp_fn_t volatile gd_ui_orig;
extern void gd_ui_msg_hook(const u32*);
extern int gd_ui_exec(int,int,int,int);
extern int gd_runtime_init(void);
extern int gd_enqueue(u32,u32,u32,u32,u32);
static char g_chip_prev[80];
static int g_chip_prev_k;
/* GX80 disp.c-style frame-boundary display ownership state machine */
enum { DISP_STOCK = 0, DISP_FREEZING = 1, DISP_OWN = 2, DISP_RELEASING = 3 };
static volatile u32 g_disp_st, g_gui_in, g_disp_rel, g_rel_app0, g_rel_t0;
static volatile u32 g_heartbeat;
static void restore_stock_fb_if_needed(void);
static void vis_reapply_lcd(void);
static void gd_wait_gui(void)
{
    for (int i = 0; i < 400 && g_gui_in; i++) { g_heartbeat = 0u; dly_tsk(1); }
}
void gd_font_yield(void)
{
    g_heartbeat = 0u;
    dly_tsk(1);
}
static void gd_disp_own(void)
{
    if (g_disp_st == DISP_OWN) {
        if (g_disp_rel) { g_disp_rel = 0u; __asm__ volatile("dmb sy" ::: "memory"); gd_wait_gui(); }
        if (g_disp_st == DISP_OWN) return;
    }
    if (g_disp_st == DISP_RELEASING) gd_wait_gui();
    g_disp_st = DISP_FREEZING;
    __asm__ volatile("dmb sy" ::: "memory");
    gd_wait_gui();
    g_disp_st = DISP_OWN;
    __asm__ volatile("dmb sy" ::: "memory");
}
static void gd_disp_release(u32 kind)
{
    if (g_disp_st != DISP_OWN || g_disp_rel) return;
    g_rel_app0 = *(volatile u32 *)0x06A41D8Cu;
    g_rel_t0 = p_ticks();
    __asm__ volatile("dmb sy" ::: "memory");
    g_disp_rel = kind;
    __asm__ volatile("dmb sy" ::: "memory");
}
static void gd_disp_poll(void)
{
    if (g_disp_st == DISP_OWN && g_disp_rel && (p_ticks() - g_rel_t0) >= 160u) {
        g_disp_st = DISP_RELEASING;
        __asm__ volatile("dmb sy" ::: "memory");
        gd_wait_gui();
        restore_stock_fb_if_needed();
        g_disp_rel = 0u;
        g_disp_st = DISP_STOCK;
        __asm__ volatile("dmb sy" ::: "memory");
        vis_reapply_lcd();
    }
}''')
 edit('''void disp_vis_pre(u32 *v)
{
    if (!v || g_heartbeat > 150u) return;
    if (g_state.menu_open && !menu_compact() && v[0] <= 1u && v[1]) {
        v[4] = 0u; v[5] = 0u; v[6] = 0u;
        v[8] = 0u; v[9] = 0u;
    }
}''', '''void disp_vis_pre(u32 *v)
{
    if (!v || g_heartbeat > 150u) return;
    if ((g_state.menu_open || g_disp_st != DISP_STOCK) && !menu_compact() && v[0] <= 1u && v[1]) {
        v[4] = 0u; v[5] = 0u; v[6] = 0u;
        v[8] = 0u; v[9] = 0u;
    }
}''')
 edit('''    if (g_heartbeat > 150u) return 0u;
    if (g_state.menu_open) {
        u16 fidx = 0u;
        get_lcd_fbs(0, 0, &fidx);
        if (idxp) *idxp = (u32)fidx;
        return 1u;
    }
    restore_stock_fb_if_needed();''', '''    g_gui_in = 1u;
    __asm__ volatile("dmb sy" ::: "memory");
    if (g_heartbeat > 150u) {
        g_disp_rel = 0u; g_disp_st = DISP_STOCK;
        g_gui_in = 0u;
        return 0u;
    }
    if (g_disp_st != DISP_STOCK) {
        int go = 0;
        if (g_disp_st == DISP_OWN && g_disp_rel) {
            if (g_disp_rel == 2u) go = (*(volatile u32 *)0x06A41D8Cu != g_rel_app0) || (g_ticks_ms - g_rel_t0 >= 120u);
            else go = 1;
        }
        if (!go) {
            u16 fidx = 0u;
            get_lcd_fbs(0, 0, &fidx);
            if (idxp) *idxp = (u32)fidx;
            __asm__ volatile("dmb sy" ::: "memory");
            g_gui_in = 0u;
            return 1u;
        }
        g_disp_st = DISP_RELEASING;
        __asm__ volatile("dmb sy" ::: "memory");
        /* GX80 disp_swap_post: perform real swap first, update fidx, wait 34ms (2 vsyncs), then copy stock frame & restore overlays */
        ((u32 (*)(void *, u32 *))0x054F3253u)(eglsurf, idxp);
        if (idxp) {
            u32 mgr = *(volatile u32 *)(G100D_UI_LCD_MGR_RAM + 0x2Cu);
            if (mgr >= 0x04000000u && mgr < 0x10000000u && !(mgr & 3u) &&
                *(volatile u32 *)(mgr + 4u) == (u32)eglsurf) {
                *(volatile u16 *)(mgr + 0x0Eu) = (u16)*idxp;
            }
        }
        dly_tsk(34);
        restore_stock_fb_if_needed();
        g_disp_rel = 0u;
        g_disp_st = DISP_STOCK;
        __asm__ volatile("dmb sy" ::: "memory");
        g_need_vis_sync = 0u;
        vis_reapply_lcd();
        g_gui_in = 0u;
        return 1u;
    } else if (g_state.menu_open) {
        u16 fidx = 0u;
        get_lcd_fbs(0, 0, &fidx);
        if (idxp) *idxp = (u32)fidx;
        g_gui_in = 0u;
        return 1u;
    } else {
        restore_stock_fb_if_needed();
    }''')
 edit('''    return 0u;
}

/* ---- Trampoline 6: touch_af_should_swallow''', '''    __asm__ volatile("dmb sy" ::: "memory");
    g_gui_in = 0u;
    return 0u;
}

/* ---- Trampoline 6: touch_af_should_swallow''')
 edit('''static void vis_reapply_lcd(void)
{
    if (!g_state.vis_hook_ok) return;
    u32 ctx = 0u;
    vis_lock13_acq(0x13u, &ctx);
    vis_reapply_fw(0u, 0u, 1u);
    vis_lock13_rel(0x13u, &ctx);
}''', '''static void vis_reapply_lcd(void)
{
    if (!g_state.vis_hook_ok) return;
    g_heartbeat = 0u;
    u32 ctx = 0u;
    vis_lock13_acq(0x13u, &ctx);
    vis_reapply_fw(0u, 0u, 1u);
    vis_lock13_rel(0x13u, &ctx);
    g_heartbeat = 0u;
}''')
 edit('#define BAND_H            12', '#define BAND_H            24')
 edit('''    for (u32 *p = __bss_start; p < __bss_end; p++) *p = 0u;
    for (u32 *p = __far_start; p < __far_end; p++) *p = 0u;''', '''    for (u32 *p = __bss_start; p < __bss_end; p++) *p = 0u;
    for (u32 *p = __far_start; p < __far_end; p++) *p = 0u;
    for (u32 *p = __far_ldr_start; p < __far_ldr_end; p++) *p = 0u;''')
 edit('''static void nova_sleep(u32 ms)
{
    g_heartbeat = 0u;
    dly_tsk(ms);
    g_heartbeat = 0u;
    g_ticks_ms += ms;
}''', '''static u32 g_hw_t_prev, g_hw_t_rem;
static int g_hw_t_ok;
/* G100D V1.5 hardware free-running 1.6875 MHz down-counter (0x04E374B4(1): *(0x06A4C3B4)+4).
 * Exact 1687.5 ticks/ms (verified in rtc_msec_ctrl.c @0x04B98B80 & 1ms loop @0x04B750D6).
 * Returns 1 when live hardware timer advanced g_ticks_ms; 0 in Unicorn or on wrap/suspend fallback. */
static __attribute__((noinline)) int g100d_hw_sync_ticks(void)
{
    if (!g_task_id) return 0; /* Only access MMIO timer when running inside live RTOS nova_task */
    u32 reg_base = *(volatile u32 *)0x06A4C3B4u;
    if (reg_base != 0x7F020020u) return 0;
    u32 now = *(volatile u32 *)(reg_base + 4u);
    if (!g_hw_t_ok) { g_hw_t_prev = now; g_hw_t_rem = 0u; g_hw_t_ok = 1; return 0; }
    u32 diff = g_hw_t_prev - now;
    if (diff == 0u) return 0;
    g_hw_t_prev = now;
    if (diff > 500u * 1688u) { g_hw_t_rem = 0u; return 0; }
    u32 acc = g_hw_t_rem + (diff << 1);
    u32 ms  = acc / 3375u;
    g_hw_t_rem = acc - ms * 3375u;
    g_ticks_ms += ms;
    return 1;
}
static void nova_sleep(u32 ms)
{
    g_heartbeat = 0u;
    dly_tsk(ms);
    g_heartbeat = 0u;
    if (!g100d_hw_sync_ticks()) g_ticks_ms += ms;
}''')
 edit('''                menu_tick(now);
                int sent = render_nova_front();
                /* Account for real render time (~1.5 ms/band) so spring physics stay snappy 1:1 real-time! */
                u32 r_ms = ((u32)sent * 3u) >> 1;
                if (r_ms > 45u) r_ms = 45u;
                g_ticks_ms += r_ms;''', '''                g100d_hw_sync_ticks();
                now = g_ticks_ms;
                menu_tick(now);
                int sent = render_nova_front();
                if (!g100d_hw_sync_ticks()) {
                    /* Fallback only when hw timer is absent (e.g. Unicorn emulator) */
                    u32 r_ms = (u32)sent * 2u;
                    if (r_ms > 40u) r_ms = 40u;
                    g_ticks_ms += r_ms;
                }''')
 edit('''static void osd_flush_rows(u32 fb, int y0, int h)
{
    for (int y = y0; y < y0 + h; y++) {
        dcache_clean((void *)(fb + (u32)y * G100D_OSD_STRIDE * 4u), G100D_SCR_W * 4u);
    }
}''', '''static __attribute__((noinline, optimize("O2"))) void osd_flush_rows(u32 fb, int y0, int h)
{
    for (int y = y0; y < y0 + h; y++) {
        u32 p = fb + (u32)y * G100D_OSD_STRIDE * 4u;
        u32 end = p + G100D_SCR_W * 4u;
        for (; p < end; p += 64u) {
            __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(p) : "memory");
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}''')
 edit('''    u32 *osd = (u32 *)front;
    int sent = 0;
    for (int y0 = 0, i = 0; y0 < SCR_H; y0 += BAND_H, i++) {
        if (!g_state.menu_open) { g_hash_valid = 0; return sent; }
        g_band(g_band_buf, y0, BAND_H);
        menu_draw();
        u32 hs = g_band_hash();
        if (g_hash_valid && s_band_hash[i] == hs) continue;
        s_band_hash[i] = hs;
        int dy0 = (y0 * 4) / 3;
        int dh  = (BAND_H * 4) / 3;
        scale43_band(g_band_buf, BAND_H, osd, dy0, (int)G100D_OSD_STRIDE, phase_a.scale_row, phase_b.scale_row, 1);
        osd_flush_rows(front, dy0, dh);
        sent++;
    }''', '''    u32 *osd = (u32 *)front;
    if ((g_need_prewarm || !g_hash_valid) && g_state.menu_open) {
        g_need_prewarm = 0u;
        u32 saved_cut = g_text_cut;
        g_prewarm_only = 1;
        g_band(g_band_buf, 0, SCR_H);
        menu_draw();
        g_prewarm_only = 0;
        g_text_cut = saved_cut;
    }
    int defer = s9_is_open();
    int min_dy = G100D_SCR_H, max_dy = 0;
    int sent = 0;
    for (int y0 = 0, i = 0; y0 < SCR_H; y0 += BAND_H, i++) {
        if (!g_state.menu_open) { g_hash_valid = 0; return sent; }
        g_band(g_band_buf, y0, BAND_H);
        menu_draw();
        u32 hs = g_band_hash();
        if (g_hash_valid && s_band_hash[i] == hs) continue;
        s_band_hash[i] = hs;
        int dy0 = (y0 * 4) / 3;
        int dh  = (BAND_H * 4) / 3;
        scale43_band_osd_fast(g_band_buf, BAND_H, osd, dy0, (int)G100D_OSD_STRIDE, phase_a.scale_row, phase_b.scale_row, !defer);
        if (defer) {
            if (dy0 < min_dy) min_dy = dy0;
            if (dy0 + dh > max_dy) max_dy = dy0 + dh;
        }
        sent++;
    }
    if (defer && sent && max_dy > min_dy) osd_flush_rows(front, min_dy, max_dy - min_dy);''')
 edit('''    char ctxt[80];
    int ck = feat_chip_text(ctxt);
    if (!ck) {
        g_chip_ready = 0u;
        return;
    }''', '''    char ctxt[80];
    int ck = feat_chip_text(ctxt);
    if (!ck) {
        g_chip_ready = 0u;
        g_chip_prev_k = 0;
        return;
    }
    if (g_chip_ready && ck == g_chip_prev_k) {
        int same = 1;
        for (int i = 0; i < 80; i++) {
            if (ctxt[i] != g_chip_prev[i]) { same = 0; break; }
            if (!ctxt[i]) break;
        }
        if (same) return;
    }
    g_chip_prev_k = ck;
    for (int i = 0; i < 80; i++) { g_chip_prev[i] = ctxt[i]; if (!ctxt[i]) break; }''')
 edit('''static void patch_code4(u32 addr, const u16 hw[2])
{
    u32 st = irq_lock();
    volatile u16 *p = (volatile u16 *)addr;
    p[0] = hw[0];
    p[1] = hw[1];
    irq_restore(st);
    dcache_clean((void *)(addr & ~0x3Fu), 0x80u);
    g100d_icache_all_cores();
}''', '''static void patch_code4(u32 addr, const u16 hw[2])
{
    u32 st = irq_lock();
    if (!(addr & 3u)) {
        *(volatile u32 *)addr = (u32)hw[0] | ((u32)hw[1] << 16);
    } else {
        volatile u16 *p = (volatile u16 *)addr;
        p[1] = hw[1];
        p[0] = hw[0];
    }
    irq_restore(st);
    dcache_clean((void *)(addr & ~0x3Fu), 0x80u);
    g100d_icache_all_cores();
}''')
 edit('''static void unhook_bl_hook(u32 site_ram, u16 orig0, u16 orig1, u32 tramp_addr)
{
    volatile u16 *site = (volatile u16 *)site_ram;
    u16 want[2];
    encode_t2_bl(site_ram, tramp_addr, want);
    if (site[0] == want[0] && site[1] == want[1]) {
        u16 orig[2] = { orig0, orig1 };
        patch_code4(site_ram, orig);
    }
}''', '''static void unhook_t2_nova(u32 site_ram, u16 orig0, u16 orig1, int is_bw)
{
    volatile u16 *site = (volatile u16 *)site_ram;
    u16 h1 = site[0], h2 = site[1];
    if ((h1 & 0xF800u) != 0xF000u || (h2 & 0xD000u) != (is_bw ? 0x9000u : 0xD000u)) return;
    u32 S = (h1 >> 10) & 1u, J1 = (h2 >> 13) & 1u, J2 = (h2 >> 11) & 1u;
    u32 I1 = (~(J1 ^ S)) & 1u, I2 = (~(J2 ^ S)) & 1u;
    i32 off = (i32)((S << 24) | (I1 << 23) | (I2 << 22) | ((h1 & 0x3FFu) << 12) | ((h2 & 0x7FFu) << 1));
    if (S) off -= (1 << 25);
    u32 dst = site_ram + 4u + (u32)off;
    if (dst >= 0x05380000u && dst < 0x053F0000u) {
        u16 orig[2] = { orig0, orig1 };
        patch_code4(site_ram, orig);
    }
}
static void unhook_bl_hook(u32 site_ram, u16 orig0, u16 orig1, u32 tramp_addr)
{
    (void)tramp_addr;
    unhook_t2_nova(site_ram, orig0, orig1, 0);
}''')
 edit('''int p_fopen(const char *path)
{
    if (g_strm_open) { fs_close(&g_strm); g_strm_open = 0; }''', '''int p_fopen(const char *path)
{
    if (p_recording()) return -1;
    if (g_strm_open) { fs_close(&g_strm); g_strm_open = 0; }''')
 edit('''    dcache_clean_inv(dst, len);
    int n = fs_read(&g_strm, dst, len);
    dcache_clean_inv(dst, len);
    return n;''', '''    g_heartbeat = 0u;
    dcache_clean_inv(dst, len);
    int n = fs_read(&g_strm, dst, len);
    dcache_clean_inv(dst, len);
    g_heartbeat = 0u;
    return n;''')
 edit('''int p_file_read(const char *path, void *dst, u32 max)
{
    fs_file f;
    memset(&f, 0, sizeof(f));
    if (fs_open(&f, path, 2, 0) < 0) return -1;
    dcache_clean_inv(dst, max);
    int n = fs_read(&f, dst, max);
    dcache_clean_inv(dst, max);
    fs_close(&f);
    return n;
}

int p_file_write(const char *path, const void *src, u32 len)
{
    fs_file f;
    memset(&f, 0, sizeof(f));
    /* G100D whole-file writer uses mode 1, access 1. */
    if (fs_open(&f, path, 1, 1) < 0) return -1;
    dcache_clean((void *)src, len);
    int n = fs_write(&f, src, len);
    fs_close(&f);
    return n;
}''', '''int p_file_read(const char *path, void *dst, u32 max)
{
    if (p_recording()) return -1;
    fs_file f;
    memset(&f, 0, sizeof(f));
    g_heartbeat = 0u;
    if (fs_open(&f, path, 2, 0) < 0) return -1;
    dcache_clean_inv(dst, max);
    int n = fs_read(&f, dst, max);
    dcache_clean_inv(dst, max);
    fs_close(&f);
    g_heartbeat = 0u;
    return n;
}

int p_file_write(const char *path, const void *src, u32 len)
{
    if (p_recording()) return -1;
    fs_file f;
    memset(&f, 0, sizeof(f));
    g_heartbeat = 0u;
    /* G100D whole-file writer uses mode 1, access 1. */
    if (fs_open(&f, path, 1, 1) < 0) return -1;
    dcache_clean((void *)src, len);
    int n = fs_write(&f, src, len);
    fs_close(&f);
    g_heartbeat = 0u;
    return n;
}''')
 edit('''extern int g100d_active_grain(void);
static volatile u32 jpeg_ready;
static volatile u32 jpeg_level;

/* The two JPEG builders pass a private, 124-byte stack copy. The OEM
 * selector owns the output, including the format halfword and priority.
 * No references to the shot, its planes or its settings survive this call. */
static int jpeg_select(u32 *fx, u32 *out)
{
    typedef int (*selector)(u32 *,u32 *);
    const selector original=(selector)(G100D_PROG_BASE+0x2fffd7u);
    u32 level=jpeg_level;
    if (jpeg_ready && level>=1 && level<=3 && g_heartbeat<=150u && !g_state.menu_open) {
        if (!(fx[3]|fx[6]|fx[8]|fx[13]|fx[18]|fx[20]|fx[22]|fx[26])) {
            /* Complete the local native grain item, never the shared snapshot. */
            fx[22]=1;
            fx[23]=level;
            fx[24]=0;
            fx[25]=0;
        }
    }
    return original(fx,out);
}

#define JPEG_A (G100D_PROG_BASE+0x300224u)
#define JPEG_B (G100D_PROG_BASE+0x30091cu)
static void jpeg_detach(void)
{
    jpeg_level=0;
    jpeg_ready=0;
    unhook_bl_hook(JPEG_A,0xf7ff,0xfed7,(u32)&jpeg_select);
    unhook_bl_hook(JPEG_B,0xf7ff,0xfb5b,(u32)&jpeg_select);
}
static __attribute__((noinline)) void jpeg_attach(void)
{
    if (install_bl_hook(JPEG_A,0xf7ff,0xfed7,(u32)&jpeg_select) &&
        install_bl_hook(JPEG_B,0xf7ff,0xfb5b,(u32)&jpeg_select))
        jpeg_ready=1;
    else jpeg_detach();
}
static __attribute__((noinline)) void jpeg_update(int recording)
{
    int n=g100d_active_grain();
    jpeg_level=(!recording && !g_state.menu_open && n>=1 && n<=3) ? (u32)n : 0;
}''', '''extern int g100d_active_grain(void);
extern int g100d_active_hdf(void);
extern int g100d_active_hal(void);
extern int g100d_active_efc(void);
extern int g100d_active_livend(void);
volatile u32 g_livend_mode;
volatile u32 g_livend_max_frames;
static volatile u32 g_livend_ready;
static volatile u32 g_livend_merged_frame;
static volatile u32 g_livend_stop_sent;
static volatile u32 g_livend_stop_scans;

/* Hook at G100D V1.5 Live View Composite 3 worker merge call sites (0x04DE5090 / 0x04DE5222 / 0x04DE53CA).
 * Re-entrant across 3 concurrent Cortex-A7 worker threads: replaces stock bright-compare (0x04DE4E2E)
 * with unbiased 12-bit packed RAW running average when LiveND is active. */
static void livend_merge_hook(const u32 *prev, const u32 *cur, u32 *out)
{
    u32 mode = g_livend_mode;
    if (!mode || g_heartbeat > 150u) {
        ((void (*)(const u32 *, const u32 *, u32 *))0x04DE4E2Fu)(prev, cur, out);
        return;
    }
    u32 frame = *(volatile u32 *)(0x06A46A3Cu + 0x28u);
    u32 lim = g_livend_max_frames;
    if (lim && frame >= (lim + 1u) && g_livend_merged_frame < frame) g_livend_merged_frame = frame;
    livend_merge_80px(prev, cur, out, frame, lim);
}

#define LIVEND_W1 (G100D_PROG_BASE + 0x365090u)
#define LIVEND_W2 (G100D_PROG_BASE + 0x365222u)
#define LIVEND_W3 (G100D_PROG_BASE + 0x3653CAu)
static void livend_detach(void)
{
    g_livend_mode = 0u;
    g_livend_max_frames = 0u;
    g_livend_ready = 0u;
    g_livend_merged_frame = 0u;
    g_livend_stop_sent = 0u;
    g_livend_stop_scans = 0u;
    unhook_bl_hook(LIVEND_W1, 0xF7FFu, 0xFECDu, (u32)&livend_merge_hook);
    unhook_bl_hook(LIVEND_W2, 0xF7FFu, 0xFE04u, (u32)&livend_merge_hook);
    unhook_bl_hook(LIVEND_W3, 0xF7FFu, 0xFD30u, (u32)&livend_merge_hook);
}
static __attribute__((noinline)) void livend_attach(void)
{
    if (install_bl_hook(LIVEND_W1, 0xF7FFu, 0xFECDu, (u32)&livend_merge_hook) &&
        install_bl_hook(LIVEND_W2, 0xF7FFu, 0xFE04u, (u32)&livend_merge_hook) &&
        install_bl_hook(LIVEND_W3, 0xF7FFu, 0xFD30u, (u32)&livend_merge_hook)) {
        g_livend_ready = 1u;
    } else {
        livend_detach();
    }
}
int g100d_livend_sync(void)
{
    int m = g_livend_ready ? g100d_active_livend() : 0;
    g_livend_mode = (u32)m;
    g_livend_max_frames = livend_target_frames(m);
    __asm__ volatile("dmb sy" ::: "memory");
    return g_livend_ready ? 1 : 0;
}
volatile u32 g_efc_unlock;
static volatile u32 g_efc_ready;
static int g_efc_prev = -1;

/* Hook 1 (0x04C10B76: bl 0x04D60F7E): lens EFC capability query inside shutter_type_option_valid(3).
 * Only reached after 0x04C10B6A confirms electronic lens mounted (*(u8*)0x06A47798 == 1),
 * and Silent Mode / 4K Photo / Focus Bracketing checks still run unmodified. */
static u32 efc_cap_hook(void)
{
    if (g_efc_unlock && g_heartbeat <= 150u) return 1u;
    return ((u32 (*)(void))0x04D60F7Fu)();
}

/* Hook 2 (0x04C58776, 0x04C59702, 0x04C59A8C: bl 0x04C579E4): decide_efc_or_eshtr().
 * 0x04C579E4 reads 5 caller stack arguments ([sp+0..0x10]), so this MUST be a zero-stack
 * naked Thumb-2 trampoline using only caller-saved scratch register ip (r12).
 * When g_efc_unlock != 0 and an electronic lens is mounted (*(u8*)0x06A47798 == 1),
 * sets r3 = 1 (lens EFC support) so AUTO uses EFC for Tv <= 1/500s and ESHTR above. */
static __attribute__((naked, noinline)) void efc_decide_tramp(void)
{
    __asm__ volatile(
        "ldr  ip, =g_efc_unlock\\n\\t"
        "ldr  ip, [ip]\\n\\t"
        "cmp  ip, #0\\n\\t"
        "beq  1f\\n\\t"
        "ldr  ip, =0x06A47798\\n\\t"
        "ldrb ip, [ip]\\n\\t"
        "cmp  ip, #1\\n\\t"
        "it   eq\\n\\t"
        "moveq r3, #1\\n\\t"
        "1:\\n\\t"
        "ldr  ip, =0x04C579E5\\n\\t"
        "bx   ip\\n\\t"
        ".ltorg\\n\\t"
    );
}

static int efc_table_valid(u32 addr)
{
    const volatile u16 *p = (const volatile u16 *)addr;
    if (p[0] == 0xFFFFu) return 0;
    for (int i = 1; i < 64; i++) {
        if (p[i * 4] == 0xFFFFu) return 1;
    }
    return 0;
}
static void efc_refresh_menu(void)
{
    if (*(volatile u16 *)0x04D13E06u != 0xB510u) return;
    if (!efc_table_valid(0x06A30980u) ||
        !efc_table_valid(0x06A357C8u) ||
        !efc_table_valid(0x06A31DD8u)) return;
    ((void (*)(void))0x04D13E07u)();
}

#define EFC_CAP_SITE (G100D_PROG_BASE + 0x190B76u)
#define EFC_DEC_A    (G100D_PROG_BASE + 0x1D8776u)
#define EFC_DEC_B    (G100D_PROG_BASE + 0x1D9702u)
#define EFC_DEC_C    (G100D_PROG_BASE + 0x1D9A8Cu)
static void efc_detach(void)
{
    g_efc_unlock = 0u;
    g_efc_ready = 0u;
    g_efc_prev = -1;
    unhook_bl_hook(EFC_CAP_SITE, 0xF150u, 0xFA02u, (u32)&efc_cap_hook);
    unhook_bl_hook(EFC_DEC_A,    0xF7FFu, 0xF935u, (u32)&efc_decide_tramp);
    unhook_bl_hook(EFC_DEC_B,    0xF7FEu, 0xF96Fu, (u32)&efc_decide_tramp);
    unhook_bl_hook(EFC_DEC_C,    0xF7FDu, 0xFFAAu, (u32)&efc_decide_tramp);
}
static __attribute__((noinline)) void efc_attach(void)
{
    if (install_bl_hook(EFC_CAP_SITE, 0xF150u, 0xFA02u, (u32)&efc_cap_hook) &&
        install_bl_hook(EFC_DEC_A,    0xF7FFu, 0xF935u, (u32)&efc_decide_tramp) &&
        install_bl_hook(EFC_DEC_B,    0xF7FEu, 0xF96Fu, (u32)&efc_decide_tramp) &&
        install_bl_hook(EFC_DEC_C,    0xF7FDu, 0xFFAAu, (u32)&efc_decide_tramp)) {
        g_efc_ready = 1u;
    } else {
        efc_detach();
    }
}
int g100d_efc_sync(void)
{
    int en = (g_efc_ready && g100d_active_efc()) ? 1 : 0;
    g_efc_unlock = (u32)en;
    __asm__ volatile("dmb sy" ::: "memory");
    if (g_efc_ready && en != g_efc_prev) {
        int first = (g_efc_prev < 0);
        g_efc_prev = en;
        if (en || !first) efc_refresh_menu();
    }
    return g_efc_ready ? 1 : 0;
}
static volatile u32 jpeg_ready;
static volatile u32 jpeg_level;
static volatile u32 g_hdf_active;
static volatile u32 g_hal_active;
static volatile u32 g_shot_hdf;
static volatile u32 g_shot_hal;
static volatile u32 g_nova_skip_grain;
volatile u32 g_hdf_stats[6]; /* 0:calls 1:hdf_only 2:grain+hdf 3:alloc_fail 4:bad_arg 5:last_w */

static inline u8 *hdf_cpu_ptr(u32 a)
{
    if (a - 0x20000000u < 0x10000000u) return (u8 *)a;
    if (a < 0x50000000u) return (u8 *)(a & 0x0fffffffu);
    return (u8 *)((a & 0x0fffffffu) - 0x40000000u);
}
static inline int hdf_addr_ok(u32 a)
{
    return (a < 0x30000000u) || (a >= 0x40000000u && a < 0x50000000u) ||
           (a >= 0xC0000000u && a < 0xE0000000u);
}
static void *hdf_oem_alloc(u32 bytes, u8 **out_cpu, u32 *out_len)
{
    typedef void *(*get_pool_fn)(u32);
    typedef void *(*pool_alloc_fn)(void *, u32);
    typedef void  (*obj_rel_fn)(void *);
    typedef void  (*obj_info_fn)(void *, u32 *);
    void *pool = ((get_pool_fn)(G100D_PROG_BASE + 0x3778A9u))(0x10u);
    if (!pool) return 0;
    u32 *pvt = *(u32 **)pool;
    void *obj = ((pool_alloc_fn)pvt[3])(pool, bytes);
    ((obj_rel_fn)pvt[1])(pool);
    if (!obj) return 0;
    u32 info[3] = {0, 0, 0};
    u32 *ovt = *(u32 **)obj;
    ((obj_info_fn)ovt[3])(obj, info);
    if (!info[1] || info[2] < bytes || !hdf_addr_ok(info[1])) {
        ((obj_rel_fn)ovt[1])(obj);
        return 0;
    }
    *out_cpu = hdf_cpu_ptr(info[1]);
    *out_len = info[2];
    return obj;
}
static void hdf_oem_free(void *obj, u8 *cpu, u32 len)
{
    typedef void (*obj_rel_fn)(void *);
    typedef void (*flush_fn)(void *, u32);
    if (cpu && len) ((flush_fn)(G100D_PROG_BASE + 0x3C78EBu))(cpu, len);
    if (obj) { u32 *ovt = *(u32 **)obj; ((obj_rel_fn)ovt[1])(obj); }
}

/* Hook at 0x04DBD87E (sfw_imgfilter.c type-9 submit: bl 0x04E503E0).
 * Runs on sfw_imgfilter background thread; handles HDF-only, Grain-only, and Grain+HDF. */
static int hdf_submit_hook(u32 *q, void (*cb)(void))
{
    typedef int  (*submit_fn)(u32 *, void (*)(void));
    typedef int  (*dma_cpy_fn)(u32 *);
    typedef int  (*slp_fn)(void);
    typedef void (*flush_fn)(void *, u32);
    const submit_fn  orig_submit  = (submit_fn) (G100D_PROG_BASE + 0x3D03E1u);
    const dma_cpy_fn oem_dma_copy = (dma_cpy_fn)(G100D_PROG_BASE + 0x3D0667u);
    const slp_fn     oem_slp_tsk  = (slp_fn)    (G100D_PROG_BASE + 0x3B6621u);
    const flush_fn   oem_flush    = (flush_fn)  (G100D_PROG_BASE + 0x3C78EBu);

    /* Use per-shot snapshot latched in jpeg_select so opening MENU right after
     * pressing shutter never drops HDF or accidentally leaks OEM grain. */
    u32 hl = g_shot_hdf, al = g_shot_hal, skip_grain = g_nova_skip_grain;
    g_hdf_stats[0]++;
    if ((!hl && !al) || !q || !cb || g_heartbeat > 150u) {
        if (skip_grain && q && cb && (q[5] == q[12] && q[6] == q[13] || oem_dma_copy(q) == 0)) {
            cb();
            return 0;
        }
        return orig_submit(q, cb);
    }

    u32 fmt = q[0], w = q[8], h = q[9], yp = q[10], uvp = q[11];
    u32 dy_raw = q[12], duv_raw = q[13];
    if ((fmt != 0u && fmt != 1u) || w < 64u || w > 6144u || h < 64u || h > 4608u ||
        yp < w || uvp < w || !dy_raw || !duv_raw ||
        !hdf_addr_ok(dy_raw) || !hdf_addr_ok(duv_raw)) {
        g_hdf_stats[4]++;
        if (skip_grain && ((q[5] == dy_raw && q[6] == duv_raw) || oem_dma_copy(q) == 0)) {
            cb();
            return 0;
        }
        return orig_submit(q, cb);
    }
    u8 *dy = hdf_cpu_ptr(dy_raw);
    signed char *duv = (signed char *)hdf_cpu_ptr(duv_raw);
    if ((u32)dy < 0x00100000u || (u32)duv < 0x00100000u) {
        g_hdf_stats[4]++;
        if (skip_grain && ((q[5] == dy_raw && q[6] == duv_raw) || oem_dma_copy(q) == 0)) {
            cb();
            return 0;
        }
        return orig_submit(q, cb);
    }
    u32 hc = (fmt == 0u) ? h : ((h + 1u) >> 1);
    u32 y_bytes = yp * h, uv_bytes = uvp * hc;

    if (skip_grain) {
        /* Case A: HDF/Halation ONLY (skip OEM grain + its 39 MiB alloc). */
        if (q[5] != dy_raw || q[6] != duv_raw) {
            if (oem_dma_copy(q) != 0) { g_hdf_stats[4]++; return orig_submit(q, cb); }
            if (duv_raw != dy_raw + y_bytes) oem_flush(duv, uv_bytes);
        } else {
            oem_flush(dy, y_bytes);
            oem_flush(duv, uv_bytes);
        }
    } else {
        /* Case B: OEM Grain + HDF/Halation. Run OEM grain first, then HDF in-place. */
        int r = orig_submit(q, cb);
        if (r != 0) return r;
        oem_slp_tsk();
        oem_flush(dy, y_bytes);
        oem_flush(duv, uv_bytes);
    }

    u32 need = hdf_scratch_bytes(w, h, (int)hl, (int)al);
    u8 *sc_cpu = 0; u32 sc_len = 0;
    void *sc_obj = need ? hdf_oem_alloc(need, &sc_cpu, &sc_len) : 0;
    if (sc_obj && sc_cpu) {
        hdf_process_yuv(dy, duv, w, h, yp, uvp, fmt, (int)hl, (int)al, sc_cpu, sc_len);
        hdf_oem_free(sc_obj, sc_cpu, sc_len);
        g_hdf_stats[skip_grain ? 1 : 2]++;
        g_hdf_stats[5] = w;
    } else {
        g_hdf_stats[3]++;
    }

    oem_flush(dy, y_bytes);
    oem_flush(duv, uv_bytes);
    cb();
    return 0;
}

/* The two JPEG builders pass a private, 124-byte stack copy. The OEM
 * selector owns the output, including the format halfword and priority.
 * No references to the shot, its planes or its settings survive this call. */
static int jpeg_select(u32 *fx, u32 *out)
{
    typedef int (*selector)(u32 *,u32 *);
    const selector original=(selector)(G100D_PROG_BASE+0x2fffd7u);
    u32 level=jpeg_level, hl=g_hdf_active, al=g_hal_active;
    if (jpeg_ready && (level || hl || al) && g_heartbeat<=150u && !g_state.menu_open) {
        if (!(fx[3]|fx[6]|fx[8]|fx[13]|fx[18]|fx[20]|fx[22]|fx[26])) {
            /* Complete the local native grain item, never the shared snapshot. */
            fx[22]=1;
            fx[23]=(level>=1u && level<=3u) ? level : 1u;
            fx[24]=0;
            fx[25]=0;
            g_shot_hdf=hl;
            g_shot_hal=al;
            g_nova_skip_grain=(level==0u) ? 1u : 0u;
        } else {
            /* OEM effect active (e.g. native L.Monochrome grain in fx[22]): never skip OEM grain;
             * allow HDF/Halation on native grain only if fx[22] was the OEM filter, else yield. */
            g_shot_hdf=fx[22] ? hl : 0u;
            g_shot_hal=fx[22] ? al : 0u;
            g_nova_skip_grain=0u;
        }
    } else {
        g_shot_hdf=0u;
        g_shot_hal=0u;
        g_nova_skip_grain=0u;
    }
    return original(fx,out);
}

#define JPEG_A (G100D_PROG_BASE+0x300224u)
#define JPEG_B (G100D_PROG_BASE+0x30091cu)
#define HDF_SUBMIT_SITE (G100D_PROG_BASE+0x33d87eu)
static void jpeg_detach(void)
{
    jpeg_level=0;
    g_hdf_active=0;
    g_hal_active=0;
    g_shot_hdf=0;
    g_shot_hal=0;
    g_nova_skip_grain=0;
    jpeg_ready=0;
    unhook_bl_hook(HDF_SUBMIT_SITE,0xf092,0xfdaf,(u32)&hdf_submit_hook);
    unhook_bl_hook(JPEG_A,0xf7ff,0xfed7,(u32)&jpeg_select);
    unhook_bl_hook(JPEG_B,0xf7ff,0xfb5b,(u32)&jpeg_select);
}
static __attribute__((noinline)) void jpeg_attach(void)
{
    if (install_bl_hook(JPEG_A,0xf7ff,0xfed7,(u32)&jpeg_select) &&
        install_bl_hook(JPEG_B,0xf7ff,0xfb5b,(u32)&jpeg_select) &&
        install_bl_hook(HDF_SUBMIT_SITE,0xf092,0xfdaf,(u32)&hdf_submit_hook))
        jpeg_ready=1;
    else jpeg_detach();
}
static __attribute__((noinline)) void jpeg_update(int recording)
{
    int n=g100d_active_grain();
    int hl=g100d_active_hdf();
    int al=g100d_active_hal();
    int ok=(!recording && !g_state.menu_open);
    jpeg_level=(ok && n>=1 && n<=3) ? (u32)n : 0u;
    g_hdf_active=(ok && hl>=1 && hl<=3) ? (u32)hl : 0u;
    g_hal_active=(ok && al>=1 && al<=2) ? (u32)al : 0u;
    if (!recording && g_efc_ready) g100d_efc_sync();
    if (!recording && g_livend_ready) g100d_livend_sync();
}''')
 edit('    unhook_bl_hook(G100D_LUT_HOOK_RAM,    0xF7FFu, 0xFAD7u, (u32)&lut_apply_tramp);', '''    livend_detach();
    efc_detach();
    unhook_bl_hook(G100D_LUT_HOOK_RAM,    0xF7FFu, 0xFAD7u, (u32)&lut_apply_tramp);
    gd_worker = 0; gd_ui_send = 0;
    unhook_bl_hook(0x04C37C28u, 0xF7FFu, 0xFF2Fu, (u32)&gd_ui_msg_hook);
    g_ui_hook_ok = 0u;
    g_sscan_hz_x100 = 0u;
    unhook_t2_nova(G100D_TV2LINES_RAM, 0xB570u, 0x460Cu, 1);
    { u32 ogr = *(volatile u32 *)0x05293138u; if (ogr >= 0x05340000u && ogr < 0x053F0000u) g100d_apply_opengate_ram(0); }''')
 edit('''        g_state.menu_open = 0u;
        g_wait_release = 0u;
        g_hold_active = 0u;
        g_chip_ready = 0u;''', '''        g_state.menu_open = 0u;
        g_wait_release = 0u;
        g_hold_active = 0u;
        g_replay_scans = 0u;
        g_chip_ready = 0u;''')
 edit('''int  nova_fs_ok(void)
{
    return !g_state.menu_open && !g_need_restore_fb && !g_touch_down &&
           !g_hold_active && !p_recording() && get_lcd_fbs(0, 0, 0) &&
           g_ticks_ms - g_last_input >= 4000u;
}''', '''int  nova_fs_ok(void)
{
    u32 now = g_ticks_ms;
    if (p_recording() || g_touch_down || g_hold_active || !get_lcd_fbs(0, 0, 0)) return 0;
    if (g_livend_ready && *(volatile u32 *)(0x06A46A3Cu + 0x30u) != 0u) return 0;
    if (g_last_rec && (now - g_last_rec) < 2000u) return 0;
    if (g_last_shutter && (now - g_last_shutter) < 3000u) return 0;
    if (g_state.menu_open) {
        if (s9_native_active() || g_need_restore_fb) return 0;
        return (now - g_last_input) >= 1200u;
    }
    return !g_need_restore_fb && g_disp_st == DISP_STOCK;
}''')
 edit('''    if (g & GKEY_UP)                k |= K_UP;
    if (g & GKEY_DOWN)              k |= K_DOWN;
    if (g & (GKEY_LEFT | GKEY_DIAL_L))  k |= K_LEFT;
    if (g & (GKEY_RIGHT | GKEY_DIAL_R)) k |= K_RIGHT;''', '''    int horiz = g100d_menu_dial_horiz();
    if (g & GKEY_UP)     k |= K_UP;
    if (g & GKEY_DOWN)   k |= K_DOWN;
    if (g & GKEY_LEFT)   k |= K_LEFT;
    if (g & GKEY_RIGHT)  k |= K_RIGHT;
    if (g & GKEY_DIAL_L) k |= horiz ? K_LEFT  : K_UP;
    if (g & GKEY_DIAL_R) k |= horiz ? K_RIGHT : K_DOWN;''')
 edit('''    u32 held = kbuf[1];
    if (held) g_last_input = g_ticks_ms;''', '''    u32 held = kbuf[1];
    if (held) {
        u32 t = g_ticks_ms ? g_ticks_ms : 1u;
        g_last_input = t;
        if (held & (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL)) g_last_shutter = t;
    }''')
 edit('int  p_recording(void) { return (*(volatile u32 *)0x06AF63F0u != 0u) ? 1 : 0; }',
      'int  p_recording(void) { return (*(volatile u8 *)0x06D09E6Du || *(volatile u8 *)0x06D0A3E1u || *(volatile u8 *)0x06D0A3E2u || *(volatile u32 *)0x06AF63F0u) ? 1 : 0; }')
 edit('''    if (g_state.menu_open) {
        u32 edge = held & ~g_prev_held;
        g_prev_held = held;
        kbuf[1] = 0u;
        kbuf[3] = 0u;''', '''    if (g_state.menu_open) {
        g_replay_scans = 0u;
        if (held & (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL)) {
            g_shutter_exit = 1u;
            g_wait_release = 0u;
            g_hold_active = 0u;
            g_prev_held = held;
            kbuf[1] = held & (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
            kbuf[2] = kbuf[2] & (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
            kbuf[3] = kbuf[3] & (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
            return;
        }
        u32 edge = held & ~g_prev_held;
        g_prev_held = held;
        kbuf[1] = 0u;
        kbuf[2] = 0u;
        kbuf[3] = 0u;''')
 edit('''    g_prev_held = held;
    if (g_wait_release) {
        kbuf[1] = 0u;
        kbuf[3] = 0u;
        if (held == 0u) g_wait_release = 0u;
        return;
    }

    /* Open combo: 0=Hold MENU(CENTER), 1=Hold DISP (default), 2=Hold Fn1 */
    u32 trig = (cfg.open_combo == 0) ? GKEY_CENTER : (cfg.open_combo == 2 ? GKEY_FN1 : GKEY_DISP);
    if (held == trig) {
        if (!g_hold_active) { g_hold_active = 1u; g_hold_t0 = g_ticks_ms; }
    } else {
        g_hold_active = 0u;
    }''', '''    u32 prev = g_prev_held;
    g_prev_held = held;
    if (g_wait_release) {
        kbuf[1] = 0u;
        kbuf[2] = 0u;
        kbuf[3] = 0u;
        g_replay_scans = 0u;
        if (held == 0u) g_wait_release = 0u;
        return;
    }
    if (s9_native_active() || p_recording()) {
        g_hold_active = 0u;
        g_replay_scans = 0u;
        return;
    }
    /* LiveND auto-stop: once Live Composite finishes target ND frame count, send one clean S1+S2 shutter pulse. */
    if (g_livend_ready && g_livend_max_frames) {
        u32 lc_st   = *(volatile u32 *)(0x06A46A3Cu + 0x30u);
        u32 lc_frm  = *(volatile u32 *)(0x06A46A3Cu + 0x28u);
        u32 lc_done = *(volatile u32 *)(0x06A46A3Cu + 0x2Cu);
        if (lc_st != 3u) {
            g_livend_merged_frame = 0u;
            g_livend_stop_sent = 0u;
            g_livend_stop_scans = 0u;
        } else {
            u32 lim = g_livend_max_frames;
            if (!g_livend_stop_sent && g_livend_merged_frame >= (lim + 1u) &&
                ((lc_done & 0x0Eu) == 0x0Eu || lc_frm >= (lim + 2u))) {
                g_livend_stop_sent = 1u;
                g_livend_stop_scans = 6u;
            }
            if (g_livend_stop_scans) {
                u32 sc = g_livend_stop_scans--;
                if (sc >= 5u) {
                    kbuf[1] |= GKEY_SHUTTER_HALF;
                    if (sc == 6u) kbuf[2] |= GKEY_SHUTTER_HALF;
                } else if (sc >= 2u) {
                    kbuf[1] |= (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
                    if (sc == 4u) kbuf[2] |= GKEY_SHUTTER_FULL;
                } else {
                    kbuf[1] &= ~(GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
                    kbuf[2] &= ~(GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
                    kbuf[3] |= (GKEY_SHUTTER_HALF | GKEY_SHUTTER_FULL);
                }
                return;
            }
        }
    }

    /* S9: short MENU on live view (APP==1) opens S9 menu; hold combo swallows key & replays on short release. */
    u32 trig = (cfg.open_combo == 0) ? GKEY_CENTER : (cfg.open_combo == 2 ? GKEY_FN1 : GKEY_DISP);
    int s9_ready = s9_enabled && (*(volatile u32 *)0x06A41D8Cu == 1u);
    if (s9_ready && trig != GKEY_CENTER && (held & ~prev & GKEY_CENTER)) {
        g_open_mode = 1u;
        g_wait_release = 1u;
        g_hold_active = 0u;
        g_replay_scans = 0u;
        kbuf[1] = 0u;
        kbuf[2] = 0u;
        kbuf[3] = 0u;
        return;
    }
    if (held == trig) {
        if (!g_hold_active) { g_hold_active = 1u; g_hold_t0 = g_ticks_ms; }
        g_replay_scans = 0u;
        kbuf[1] &= ~trig;
        kbuf[2] &= ~trig;
        kbuf[3] &= ~trig;
    } else {
        if (g_hold_active) {
            if (s9_ready && trig == GKEY_CENTER && held == 0u) {
                g_open_mode = 1u;
                kbuf[1] = 0u;
                kbuf[2] = 0u;
                kbuf[3] = 0u;
            } else if (held == 0u) {
                g_replay_bits = trig;
                g_replay_scans = 5u;
                kbuf[3] &= ~trig;
            }
        }
        g_hold_active = 0u;
    }
    if (g_replay_scans) {
        g_replay_scans--;
        if (g_replay_scans > 0u) {
            kbuf[1] |= g_replay_bits;
            if (g_replay_scans == 4u) kbuf[2] |= g_replay_bits;
            else kbuf[2] &= ~g_replay_bits;
            kbuf[3] &= ~g_replay_bits;
        } else {
            kbuf[1] &= ~g_replay_bits;
            kbuf[2] &= ~g_replay_bits;
            kbuf[3] |= g_replay_bits;
        }
    }''')
 edit('static g100d_phase_scratch phase_b;', 'static g100d_phase_scratch phase_b FAR;')
 edit('    ensure_disp_hook();\n\n    if (!p_recording()) jpeg_attach();', '''    ensure_disp_hook();
    if (!g_ui_hook_ok) {
        gd_ui_orig = (gd_disp_fn_t)0x04C37A8Bu;
        gd_ui_send = (gd_send_fn_t)0x04E1DCC1u;
        gd_worker  = gd_ui_exec;
        __asm__ volatile("dmb sy" ::: "memory");
        if (install_bl_hook(0x04C37C28u, 0xF7FFu, 0xFF2Fu, (u32)&gd_ui_msg_hook)) {
            g_ui_hook_ok = 1u;
        } else {
            gd_worker = 0; gd_ui_send = 0; gd_ui_orig = 0;
        }
    }

    if (!p_recording()) { jpeg_attach(); efc_attach(); g100d_efc_sync(); livend_attach(); g100d_livend_sync(); }''')
 edit('(void)f; (void)a; (void)b; (void)c; (void)d; return -1;', 'return gd_enqueue(f,a,b,c,d);')
 edit('    g_init(g_band_buf);','''    /* Reject a mismatched or uninitialised font/menu runtime before installing hooks. */
    if(!gd_runtime_init()){
        unhook_all_hooks();
        boot_marker_write("unavailable\\n");
        for(;;)dly_tsk(500);
    }
    g_init(g_band_buf);''')
 edit('''    if (boot_marker_read() == 1) {
        boot_marker_write("skipped\\n");
        for (;;) nova_sleep(500);
    }''', '''    if (boot_marker_read() == 1) {
        unhook_all_hooks();
        boot_marker_write("skipped\\n");
        for (;;) dly_tsk(500);
    }''')
 edit('''        unhook_all_hooks();
        boot_marker_write("failed\\n");
        for (;;) nova_sleep(500);''', '''        unhook_all_hooks();
        boot_marker_write("failed\\n");
        for (;;) dly_tsk(500);''')
 edit('if (!up_marked && (g_ticks_ms - up_t0) >= 2000u && !p_recording()) {',
      'if (!up_marked && (g_ticks_ms - up_t0) >= 500u && !p_recording()) {')
 edit('''static void nova_task(u32 exinf)
{
    (void)exinf;''', '''static void nova_task(u32 exinf)
{
    (void)exinf;
    /* Warm restart (power switch OFF->ON): restore all stock hook sites before waiting for LCD! */
    unhook_all_hooks();''')
 edit('    pages_init();','    pages_init();\n    s9_init();')
 i=s.index('        /* Open NOVA menu on >= 550ms')
 j=s.index('        } else {\n            if (menu_is_open())',i)
 body=s[i:j].replace('continue;','return 1;')
 body=body.replace('if (!g_state.menu_open && g_hold_active &&', '''int resume=s9_native_poll(g_ticks_ms);
        u32 om=g_open_mode;
        if(s9_native_active()){g_hold_active=0;om=g_open_mode=0;}
        if (resume || om || (!g_state.menu_open && g_hold_active &&''').replace('>= 550u) {','>= 550u)) {')
 body=body.replace('            g_wait_release = 1u;','            if (g_prev_held) g_wait_release = 1u;')
 body=body.replace('            nova_sleep(20); /* let any in-flight disp_swap finish reading chip slot */\n            can_lease(1);\n            menu_open();','''            nova_sleep(20); /* let any in-flight disp_swap finish reading chip slot */
            can_lease(1);
            g_open_mode=0u;
            if(!resume){ if(om==1u)menu_open(); else menu_open_classic(); }
            else {
                g_kq_tail=g_kq_head;
                g_tq_tail=g_tq_head;
            }''')
 body=body.replace('                g100d_menu_key(ke, kh);\n                g_ui_dirty = 1u;','                g100d_menu_key(ke, kh);\n                g_need_prewarm = 1u;\n                g_ui_dirty = 1u;')
 body=body.replace('                menu_touch(tx, ty, ts);\n                g_ui_dirty = 1u;','                menu_touch(tx, ty, ts);\n                g_need_prewarm = 1u;\n                g_ui_dirty = 1u;')
 body=body.replace('                g_hash_valid = 0;\n                g_ui_dirty = 1u;','                g_hash_valid = 0;\n                g_need_prewarm = 1u;\n                g_ui_dirty = 1u;')
 body=body.replace('            g_need_vis_sync = 1u;\n            g_ui_dirty = 1u;','''            g_need_vis_sync = 1u;
            g_need_prewarm = 1u;
            g_ui_dirty = 1u;''')
 body=body.replace('            g_last_input = g_ticks_ms;\n            feat_autosave_tick(g_ticks_ms, 1); /* track dirty state only */','            feat_autosave_tick(g_ticks_ms, 1); /* track dirty + in-menu idle save */')
 body=body.replace('            g_hash_valid = 0;\n            g_state.menu_open = 1u;','            g_hash_valid = 0;\n            g_last_input = g_ticks_ms ? g_ticks_ms : 1u;\n            g_open_app = *(volatile u32 *)0x06A41D8Cu;\n            gd_disp_own();\n            g_state.menu_open = 1u;')
 body=body.replace('            if (!menu_is_open()) {\n                g_state.menu_open = 0u;','            if (!menu_is_open()) {\n                u32 rk = s9_native_active() ? 2u : 1u;\n                g_state.menu_open = 0u;\n                gd_disp_release(rk);')
 body=body.replace('                g_wait_release = 1u;','                if (g_prev_held) g_wait_release = 1u;')
 body=body.replace('while (g_kq_tail != g_kq_head)', 'while (menu_is_open() && g_kq_tail != g_kq_head)')
 body=body.replace('            if (g_need_vis_sync) {','            if (menu_is_open() && g_need_vis_sync) {')
 body=body.replace('                int sent = render_nova_front();','                int sent = menu_is_open()?render_nova_front():0;')
 s=s[:i]+'        if (!gd_menu_step()) {\n            gd_disp_poll();\n'+s[j+len('        } else {\n'):]
 edit('            nova_sleep(25);', '            nova_sleep(25);')
 edit('''            if (g_need_vis_sync) {
                g_need_vis_sync = 0u;
                vis_reapply_lcd();
            }
            if (g_need_restore_fb) {
                restore_stock_fb_if_needed();
            }

            /* Update double-buffered boot/status chip sprite */
            update_boot_chip_sprite();''', '''            if (g_disp_st == DISP_STOCK) {
                if (g_need_vis_sync) {
                    g_need_vis_sync = 0u;
                    vis_reapply_lcd();
                }
                if (g_need_restore_fb) {
                    restore_stock_fb_if_needed();
                }
                /* Update double-buffered boot/status chip sprite */
                update_boot_chip_sprite();
            }''')
 edit('''            if (p_recording()) g_last_input = g_ticks_ms;
            else if ((hud_div & 7u) == 0u) {
                feat_tick(g_ticks_ms, 0);
            }''', '''            if (p_recording()) g_last_rec = g_ticks_ms ? g_ticks_ms : 1u;
            else {
                feat_autosave_tick(g_ticks_ms, 0);
                if ((hud_div & 7u) == 0u) {
                    g100d_og_poll();
                    g100d_vlog_poll();
                    feat_tick(g_ticks_ms, 0);
                }
            }''')
 edit('    u32 last_draw = 0u;','    last_draw = 0u;')
 edit('static void nova_task(u32 exinf)', '''static u32 last_draw, g_open_app;
__attribute__((noinline)) int gd_menu_step(void)
{
        if (g_shutter_exit || (g_state.menu_open && !s9_native_active() && *(volatile u32 *)0x06A41D8Cu != g_open_app)) {
            g_shutter_exit = 0u;
            if (menu_is_open()) menu_close();
            g_state.menu_open = 0u;
            g_kq_tail = g_kq_head;
            g_tq_tail = g_tq_head;
            can_lease(0);
            g_hash_valid = 0;
            g_need_restore_fb = 1u;
            g_need_vis_sync = 1u;
            gd_disp_release(1u);
            return 0;
        }
'''+body+'''
            return 1;
        }
        return 0;
}
static void nova_task(u32 exinf)''')
 return s

