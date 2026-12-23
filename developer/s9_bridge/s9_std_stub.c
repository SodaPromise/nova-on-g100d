/* Minimal S9 stub + UI-task Chinese font runtime for Standard (classic NOVA) build.
 * Strips s9_g100d.c, adapter.c, model/bridge tables, gdart, and asset_blob_s9 at compile time
 * while keeping full G100D stock-font UI-task rendering for Simplified Chinese. */
#include "s9menu.h"

typedef int (*font_fn)(const u8*, const u16*, u8*, int, int);
typedef int (*gd_send_fn)(u32, u32, u32, u32, u32, u32, u32, u32);
typedef void (*gd_disp_fn)(const u32*);
typedef int (*gd_req_fn)(int, int, int, int);

extern font_fn volatile gd_font_service;
gd_req_fn volatile gd_worker;
gd_send_fn volatile gd_ui_send;
gd_disp_fn volatile gd_ui_orig;
volatile int gd_fixture;
u8 gbuf[1600];

int s9_enabled = 0, s9_guide = 0, s9_bar = 0;

void s9_init(void) {}
void s9_open(void) {}
void s9_close(void) {}
void s9_key(u32 k, u32 held) { (void)k; (void)held; }
void s9_draw(void) {}
void s9_touch(int x, int y, int state) { (void)x; (void)y; (void)state; }
void s9_tick(u32 ms) { (void)ms; }
int  s9_animating(void) { return 0; }
void s9_toast(const char *msg, u32 ms) { (void)msg; (void)ms; }
int  s9_is_open(void) { return 0; }
int  s9_native_active(void) { return 0; }
int  s9_native_poll(u32 ms) { (void)ms; return 0; }
int  s9_persist(void) { return 0; }
void s9_cfg_defaults(void) {}
void s9_back_from_nova(int closed) { (void)closed; }
char *s9_cfg_save(char *p) { return p; }
int  s9_cfg_line(const char *key, int n, const char *v)
{
    (void)v;
    return (n >= 3 && key[0] == 's' && key[1] == '9' && key[2] == '.') ? 1 : 0;
}

int gd_ui_exec(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int gd_enqueue(u32 f, u32 a, u32 b, u32 c, u32 d) { (void)f; (void)a; (void)b; (void)c; (void)d; return -1; }

#define GD_MSG_M0   0x4E565339u
#define GD_MSG_FONT 0x000E70FDu
#define GD_MSG_M4   0x53395549u

static struct {
    volatile u32 state; /* 0=idle, 1=pending, 2=done */
    u8 style[12];
    u16 text[2];
    u8 *out;
    int w, h, rc;
} font_req;

__attribute__((weak)) void gd_font_yield(void) {}

int gd_font_call(const u8 *style, const u16 *text, u8 *out, int w, int h)
{
    if (!gd_font_service) return -1;
    if (!gd_ui_send || gd_fixture) return gd_font_service(style, text, out, w, h);
    for (int i = 0; i < 50 && __atomic_load_n(&font_req.state, __ATOMIC_ACQUIRE) == 1u; i++) gd_font_yield();
    if (__atomic_load_n(&font_req.state, __ATOMIC_ACQUIRE) == 1u) return -1;
    for (int i = 0; i < 12; i++) font_req.style[i] = style[i];
    font_req.text[0] = text[0]; font_req.text[1] = text[1];
    font_req.out = out; font_req.w = w; font_req.h = h; font_req.rc = -1;
    __atomic_store_n(&font_req.state, 1u, __ATOMIC_RELEASE);
    if (gd_ui_send(0xc2u, GD_MSG_M0, 0u, GD_MSG_M4, GD_MSG_FONT, 0u, 0u, 50u) != 0) {
        __atomic_store_n(&font_req.state, 0u, __ATOMIC_RELEASE);
        return -1;
    }
    for (int s = 0; s < 1500; s++) {
        if (__atomic_load_n(&font_req.state, __ATOMIC_ACQUIRE) == 2u) {
            int rc = font_req.rc;
            __atomic_store_n(&font_req.state, 0u, __ATOMIC_RELEASE);
            return rc;
        }
        __asm__ volatile("yield");
    }
    for (int i = 0; i < 150; i++) {
        if (__atomic_load_n(&font_req.state, __ATOMIC_ACQUIRE) == 2u) {
            int rc = font_req.rc;
            __atomic_store_n(&font_req.state, 0u, __ATOMIC_RELEASE);
            return rc;
        }
        gd_font_yield();
    }
    return -1;
}

void gd_ui_msg_hook(const u32 *msg)
{
    if (msg && gd_worker && msg[0] == GD_MSG_M0 && msg[1] == 0u && msg[4] == GD_MSG_M4) {
        if (msg[2] == GD_MSG_FONT) {
            if (__atomic_load_n(&font_req.state, __ATOMIC_ACQUIRE) == 1u) {
                font_req.rc = gd_font_service ? gd_font_service(font_req.style, font_req.text, font_req.out, font_req.w, font_req.h) : -1;
                __atomic_store_n(&font_req.state, 2u, __ATOMIC_RELEASE);
            }
            return;
        }
        return;
    }
    if (gd_ui_orig) gd_ui_orig(msg);
    else ((gd_disp_fn)0x04C37A8Bu)(msg);
}

static int signature(u32 a, u16 first, u16 second)
{
    const volatile u16 *v = (void *)a;
    return v[0] == first && v[1] == second;
}

int gd_runtime_init(void)
{
    gd_worker = 0; gd_ui_send = 0; gd_ui_orig = 0; gd_font_service = 0;
    if (!signature(0x05417e36, 0xe92d, 0x4fff) ||
        !signature(0x04e1dcc0, 0xe92d, 0x4fff) ||
        !signature(0x04c37c28, 0xf7ff, 0xff2f) ||
        !signature(0x04c37a8a, 0xb5f0, 0x2500) ||
        !*(volatile u32 *)0x084752d4 || !*(volatile u32 *)0x0519fcb0)
        return 0;
    gd_font_service = (font_fn)0x05417e37;
    return 1;
}
