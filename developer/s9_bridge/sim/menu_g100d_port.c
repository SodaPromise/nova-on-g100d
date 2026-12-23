/* Reuse NOVA's menu and keep G100D key routing next to its screen state. */
#include "menu_g100d_generated.inc"

/* 1 when NOVA's active screen is horizontally laid out (Film Shelf, Film Detail,
 * or compact live-preview strip), so the rear dial scrolls left/right across films;
 * 0 for all vertical list screens (S9 menu, Home, Live LUT, Video/Settings pages,
 * pickers, sliders), where the rear dial scrolls up/down and Left/Right changes values. */
int g100d_menu_dial_horiz(void)
{
    if (!g_open) return 0;
    if (compact) return 1;
    if (picker || confirm || adj) return 0;
    int cur = sp;
    if (cur < 0 || cur >= 10) return 0;
    return stk[cur].scr == SC_SHELF || stk[cur].scr == SC_DETAIL;
}

void g100d_menu_key(u32 pressed, u32 held)
{
    if (!menu_is_open()) return;
    if (pressed & K_PLAY) {
        if (stk[sp].scr != SC_SHELF || compact) {
            menu_close();
            return;
        }
        menu_key(K_PLAY, K_PLAY);
        return;
    }
    menu_key(pressed, held);
}

#ifdef G100D_REGRESSION
static int peek_controls_match(int expected)
{
    static u32 top_band[SCR_W * 24];
    g_band(top_band, 0, 24);
    menu_draw();
    if ((ui_hit_find(SCR_W - 160, 32, 0, 0) == UI_PEEK) != expected) return 0;
    menu_key(K_DISP, 0);
    if (menu_compact() != expected) return 0;
    if (expected) menu_key(K_DISP, 0);
    return 1;
}

int g100d_test_peek_controls(void)
{
    const int scan = cfg.sscan;
    menu_open();
    if (!peek_controls_match(1)) return 0;
    for (int i = 0; i < nsects; ++i) {
        open_section(i);
        if (sects[i].kind == SK_SHELF) {
            int saved_look = cfg.look;
            if (sh_n > 1) {
                int alt = (sh_target + 1 < sh_n) ? sh_target + 1 : sh_target - 1;
                sh_target = alt;
                menu_key(K_DISP, 0);
                if (!menu_compact() || cfg.look != sh_list[alt]) return 0;
                menu_key(K_DISP, 0);
                if (menu_compact()) return 0;
                cfg.look = saved_look;
                feat_apply_look();
            }
            menu_key(K_PLAY, 0);
            if (stk[sp].scr != SC_DETAIL || !peek_controls_match(0)) return 0;
            pop();
        }
        if (s_eq(sects[i].title, "Video")) {
            cfg.sscan = 0;
            if (menu_test_select("Frequency") < 0 || !peek_controls_match(0)) return 0;
            cfg.sscan = 1;
            if (!peek_controls_match(1)) return 0;
            menu_key(K_DISP, 0);
            menu_key(K_UP, 0);
            if (menu_compact() || !peek_controls_match(0)) return 0;
        } else if (sects[i].kind != SK_SHELF && !peek_controls_match(sects[i].kind == SK_LUT)) {
            return 0;
        }
        pop();
    }
    push(SC_PAGE, SECT_FINETUNE, 0);
    if (menu_test_select("Strength") < 0 || !peek_controls_match(1)) return 0;
    if (menu_test_select("Grain (photos)") < 0 || !peek_controls_match(0)) return 0;
    cfg.sscan = scan;
    pop();
    stk[sp].sel = 0;
    menu_close();
    return 1;
}

int g100d_test_row_storage(void)
{
    int video = -1, lut = -1;
    for (int i = 0; i < nsects; ++i) {
        if (s_eq(sects[i].title, "Video")) video = i;
        if (sects[i].kind == SK_LUT) lut = i;
    }
    if (video < 0 || lut < 0) return 0;

    menu_open();
    for (int i = 0; i < 4; ++i) {
        open_section(video);
        if (menu_test_select("Frequency") < 0 || stk[sp].scr != SC_PAGE) return 0;
        int selected = L.sel;
        const item *frequency = menu_rows.settings.rows[selected].it;
        open_section(lut);
        if (stk[sp].scr != SC_LUT || nlr < 3 || menu_rows.lut.kinds[0] != LR_OFF) return 0;
        menu_key(K_UP, 0);
        if (L.sel != L.n - 1) return 0;
        pop();
        if (stk[sp].scr != SC_PAGE || L.sel != selected ||
            menu_rows.settings.rows[L.sel].it != frequency) return 0;
        pop();
    }
    stk[sp].sel = 0;
    menu_close();
    return 1;
}

int g100d_test_lut_wrap(void)
{
    menu_open();
    for (int i = 0; i < nsects; i++) {
        if (sects[i].kind != SK_LUT) continue;
        open_section(i);
        L.sel = 0;
        list_show(0, 1);
        key_lut(K_UP);
        if (L.sel != L.n - 1 || (L.scroll.x >> 16) != list_max_scroll()) return 0;
        key_lut(K_DOWN);
        if (L.sel != 0 || L.scroll.x != 0) return 0;
        pop();
        stk[sp].sel = 0;
        menu_close();
        return 1;
    }
    return 0;
}
#endif
