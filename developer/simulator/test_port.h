/* Linked to the real menu, config, LUT baker and GX80 parser. */
#include "cube.h"
void g100d_cfg_begin(void);
void g100d_restore_video(void);
extern int cfg_load_result;
extern volatile int cube_rc[];
extern volatile u32 cfg_stats[];
extern int film_wb_on, wb_shift_ab, wb_shift_gm;
static void test_preview_changes(void)
{
    assert(cfg.splash == 1 && ui_lut_strength == 100);
    pages_init();
    can_lease(1);
    menu_open();
    int home_screen=menu_test_screen();
    v9_key(5);
    int shelf_screen=menu_test_screen();
    assert(shelf_screen!=home_screen);
    v9_key(8);
    assert(menu_test_screen()!=shelf_screen && menu_test_screen()!=home_screen && menu_is_open());
    v9_key(7);
    assert(menu_test_screen()==shelf_screen);
    v9_key(7);
    assert(menu_test_screen()==home_screen);
    v9_key(8);
    assert(!menu_is_open());
    menu_open();
    puts("PASS PLAY opens film details from shelf and closes NOVA from home");
    menu_close();
    extern int g100d_test_lut_wrap(void);
    assert(g100d_test_lut_wrap());
    extern int g100d_test_row_storage(void);
    assert(g100d_test_row_storage());
    puts("PASS shared row storage, LUT wrap and Back restore");
    puts("PASS Live LUT wraps immediately to the last and first rows");
    extern int g100d_test_peek_controls(void);
    assert(g100d_test_peek_controls());
    extern int g100d_test_browser_capacity(void);
    assert(g100d_test_browser_capacity());
    puts("PASS full browser capacities and stable look/LUT order");
    puts("PASS DISP and touch Peek follow the selected camera setting");
    menu_open();
    extern int g100d_active_grain(void);
    menu_key(K_DIAL,0);
    v9_key(5);
    int mixer=menu_test_select("Colour mixer");
    int gi=menu_test_select("Grain (photos)");
    assert(mixer>=0 && gi==mixer+2 && !cfg.grain && !g100d_active_grain());
    for (int k=1;k<=5;k++) {
        v9_key(4);
        assert(cfg.grain==k%5);
    }
    v9_key(5);
    menu_key(K_DIAL,0);
    v9_key(5);
    assert(cfg.grain==1 && !g100d_active_grain());
    v9_key(3);
    assert(cfg.grain==0);
    menu_goto_tab(4);
    assert(menu_test_select("JPEG grain")<0 && menu_test_select("JPEG ready")<0);
    assert(menu_test_select("Grain requests")<0 && menu_test_select("JPEG requests")<0);
    assert(menu_test_select("Native effects")<0 && menu_test_select("Export grain JPEG")<0);
    puts("PASS Home > Fine-tune, JPEG grain order, 5 choices, picker and clean Tools");
    menu_goto_tab(3);
    int n,combo=menu_test_select("Open NOVA with");
    assert(combo>=0);
    const item *open=&menu_pages(&n)[3]->items[combo];
    assert(open->nch==3 && cfg.open_combo==1);
    menu_goto_tab(1);
    const page *video = menu_pages(&n)[1];
    assert(n == 6 && video->n == 7);
    item *hz = &video->items[6];
    sim_recording = 1;
    const char *blocked[] = {"FHD bitrate boost", "4K bitrate (experimental)", "Synchro Scan (0.1Hz)"};
    for (int j=0; j<3; j++) {
        int i = menu_test_select(blocked[j]); assert(i>=0);
        v9_key(j < 2 ? 4 : 5);
        assert(!*video->items[i].val && !cfg.vq && !cfg.br4k && !cfg.sscan);
    }
    *hz->val = 5010; hz->changed(hz);
    assert(*hz->val==5000 && cfg.sscan_hz==5000);
    sim_recording = 0;
    for (int j=0; j<3; j++) { assert(menu_test_select(blocked[j])>=0); v9_key(j < 2 ? 4 : 5); }
    assert(cfg.vq==1 && cfg.br4k==1 && cfg.sscan && sim_scan_hz==5000);
    sim_recording = 1;
    for (int j=0; j<3; j++) { assert(menu_test_select(blocked[j])>=0); v9_key(j < 2 ? 4 : 5); }
    assert(cfg.vq==1 && cfg.br4k==1 && cfg.sscan);
    *hz->val=5010; hz->changed(hz);
    assert(sim_scan_hz==5010 && cfg.sscan_hz==5010);
    sim_scan_hz=0; *hz->val=5020; hz->changed(hz);
    assert(*hz->val==5010 && cfg.sscan_hz==5010);
    sim_recording=0;
    item *fhd = &video->items[1], *uhd = &video->items[2], *og = &video->items[3];
    assert(fhd->nch == 4 && uhd->nch == 4);
    *fhd->val = 3; fhd->changed(fhd);
    assert(cfg.vq == 3 && cfg.br4k == 1);
    *og->val = 1; og->changed(og);
    assert(cfg.open_gate == 1);
    *uhd->val = 3; uhd->changed(uhd);
    assert(cfg.br4k == 1 && *uhd->val == 1);
    *og->val = 0; og->changed(og);
    *uhd->val = 3; uhd->changed(uhd);
    assert(cfg.br4k == 3 && cfg.vq == 3);
    *og->val = 1; og->changed(og);
    assert(!cfg.open_gate && cfg.br4k == 3);
    *fhd->val = 1; fhd->changed(fhd);
    *uhd->val = 1; uhd->changed(uhd);
    puts("PASS 200M choices and Open Gate exclusion in both directions");
    menu_close(); can_lease(0);
    puts("PASS recording rejects bitrate & scan toggle, active frequency only, failed tune rollback");

    cfg.look_strength=60;
    ui_lut_strength=40;
    feat_lut_select(1); feat_lut_select(2);
    assert(ui_lut_strength==40);
    cfg.grain=4; feat_grain_changed(); assert(g100d_active_grain()==3);
    cfg.splash=3; /* simulate a legacy screen + LED preference */
    feat_autosave_tick(40000,0); feat_autosave_tick(43000,0);
    assert(!strstr(files[0],"br4k=") && strstr(files[0],"vq=1"));
    ui_lut_strength=100; /* new application session */
    feat_init(); pages_init();
    assert(cfg_load_result==1 && cfg.splash==1 && cfg.vq==1 && !cfg.br4k);
    assert(cfg.grain==4 && !g100d_active_grain());
    feat_film_loading(); assert(g100d_active_grain()==3);
    assert(cfg.look_strength==60 && ui_lut_strength==40 && cfg.sscan_hz==5010);
    cfg.splash=0; feat_autosave_tick(44000,0); feat_autosave_tick(47000,0);
    feat_init(); assert(cfg_load_result==1 && !cfg.splash);
    feat_reset_all(); assert(!cfg.grain && !g100d_active_grain()); assert(cfg.splash==1 && ui_lut_strength==100);
    puts("PASS 4K session only, FHD + film strength saved, global LUT opacity, splash migration/off/reset");

    u8 a[2187], golden[2187]; int changed=0;
    static const int wb_films[] = {2,4,8,9,10,11,12,13,18,19,20,24,34,35,36,37,38,67,68};
    for (int i=1; i<=96; i++) {
        cfg.look=i; film_wb_on=0; feat_apply_look();
        assert(g_sim_lut_active); memcpy(a,g_sim_lut,sizeof a);
        film_wb_on=1; feat_apply_look();
        if (memcmp(a,g_sim_lut,sizeof a)) {
            assert(changed < 19 && wb_films[changed] == i);
            changed++;
        }
        if (look_get(i)->mono) {
            int dev=0;
            for(int j=0;j<2187;j++) if(j%3 && abs(a[j]-32)>dev) dev=abs(a[j]-32);
            assert(dev==0);
        }
        if (i==10) {
            assert(memcmp(a,g_sim_lut,sizeof a));
            memcpy(golden,g_sim_lut,sizeof golden);
            film_wb_on=0; wb_shift_ab=7; wb_shift_gm=1; feat_apply_look();
            assert(!memcmp(golden,g_sim_lut,sizeof golden));
            wb_shift_ab=wb_shift_gm=0;
        }
    }
    feat_reset_all();
    u8 identity[2187], soft[2187];
    lut9_identity(identity);
    int mono=0;
    for(int i=1;i<=96;i++) if(look_get(i)->mono) {
        ++mono; cfg.look=i; cfg.look_strength=100; feat_apply_look();
        if (i==46) memcpy(soft,g_sim_lut,sizeof soft);
        if (i==56) assert(memcmp(soft,g_sim_lut,sizeof soft));
        if (i==57) assert(look_get(46)->grain != look_get(57)->grain);
        for(int strength=0;strength<=100;strength+=50) {
            cfg.look_strength=strength; feat_apply_look();
            assert(g_sim_lut_active);
            for(int j=0;j<2187;j++) if(j%3) {
                int expected=32+(identity[j]-32)*(100-strength)/100;
                assert(abs(g_sim_lut[j]-expected)<=1);
            }
        }
    }
    assert(mono==25);
    puts("PASS all 25 monochrome looks at 0/50/100, distinct Soft/Slow");
    feat_reset_all();
    int *controls[]={&cfg.t_contrast,&cfg.t_shadows,&cfg.t_highlights,&cfg.t_black,&cfg.t_white,&cfg.t_mid};
    for(int scene=0;scene<4;scene++) {
        cfg.look=scene==1?10:scene==2?46:0;
        cfg.lut=scene==3?1:0; feat_apply_look();
        memcpy(a,g_sim_lut_active?g_sim_lut:identity,sizeof a);
        for (int j=0;j<6;j++) {
            *controls[j]=(j==3||j==4)?20:40; feat_apply_look();
            assert(g_sim_lut_active && memcmp(a,g_sim_lut,sizeof a));
            for(int k=0;k<2187;k++) if(k%3) assert(a[k]==g_sim_lut[k]);
            *controls[j]=0; feat_apply_look();
            assert(!memcmp(a,g_sim_lut_active?g_sim_lut:identity,sizeof a));
        }
    }
    static u32 image[0x2200/4], packed[729];
    lut3d_pack((u16*)packed,a);
    g100d_apply_table((u8*)image,(u16*)packed,11);
    assert(((u8*)image)[LUT3D_SEC+4]==7 && !memcmp((u8*)image+LUT3D_SEC+12,packed,sizeof packed));
    puts("PASS 6 tone controls x 4 scenes, reset + packed Y/C flags");
    feat_reset_all();
    static u32 frame[640][1024];
    cfg.guides=1; cfg.guide_dim=2; cfg.safe=0;
    frame[0][1]=0x112233FFu;
    hud_g100d_draw(frame[0],1024,1,0);
    assert(frame[0][0]==102 && frame[0][1]==0x112233FFu && !frame[320][0]);
    assert(frame[119][0] && frame[518][0] && frame[639][0]==102);
    for(int aspect=0;aspect<=8;aspect++) for(int safe=0;safe<3;safe++) {
        cfg.guides=aspect; cfg.safe=safe;
        memset(frame,0,sizeof frame);
        hud_g100d_draw(frame[0],1024,1,0);
        for(int y=0;y<640;y++) for(int x=960;x<1024;x++) assert(!frame[y][x]);
    }
    static u8 plane[5184*32];
    int last=0;
    for (int lv=1;lv<=3;lv++) {
        memset(plane,128,sizeof plane);
        assert(!v9_grain_y(plane,5184,32,lv,42));
        int sum=0; for (unsigned j=0;j<sizeof plane;j++) sum+=abs(plane[j]-128);
        assert(sum>last); last=sum;
    }
    cfg.look=46; assert(feat_grain_level()==2);
    cfg.look=57; assert(feat_grain_level()==3);
    puts("PASS upstream grain reference, 5184px low/standard/high, film defaults");
    puts("PASS 2.39:1 40% off, native OSD preserved, 27 guide/safe combinations");
    feat_reset_all();
    printf("Film WB changed %d/96 styles\n",changed);
    assert(changed==19);
    cfg.look=10; cfg.look_strength=0; film_wb_on=0; feat_apply_look();
    memcpy(a,g_sim_lut,sizeof a);
    film_wb_on=1; feat_apply_look(); assert(!memcmp(a,g_sim_lut,sizeof a));
    cfg.look_strength=50; wb_shift_ab=2; wb_shift_gm=-2; feat_apply_look();
    memcpy(a,g_sim_lut,sizeof a);
    film_wb_on=0; wb_shift_ab=6; wb_shift_gm=-1; feat_apply_look();
    assert(!memcmp(a,g_sim_lut,sizeof a));
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 960; ++j) {
            phase_a.scale_row[j] = 0x12345678u ^ (u32)j;
            phase_b.scale_row[j] = 0x87654321u ^ (u32)j;
        }
        assert(lut_bake_final(phase_b.lut, phase_a.lut));
        assert(!memcmp(g_sim_lut, phase_b.lut, LUT9_BYTES));
    }
    puts("PASS LUT bake with both scaler rows reused after rendering");
    puts("PASS Golden 200 manual equivalence, zero strength neutral, half-strength + manual WB");
}
__declspec(dllexport) int test_port(void)
{
    setbuf(stdout, NULL);
    g_init(band);
    feat_init();
    pages_init();
    g100d_cfg_begin();
    assert(cfg_load_result==0 && n_luts==333 && !strcmp(lut_name[328],"TEST17"));
    u8 a[2187], b[2187];
    assert(feat_lut_table(328,a) && feat_lut_table(329,b));
    for (int j=0;j<2187;j++) assert(abs(a[j]-b[j])<=1 && a[j]<=63);
    for (int j=1;j<=4;j++) feat_tick(j*500,0);
    assert(cube_rc[0]==0 && cube_rc[1]==0 && cube_rc[2]==CUBE_E_WORK && cube_rc[3]<0);
    assert(feat_lut_table(328,b) && !memcmp(a,b,sizeof a));
    assert(!feat_lut_table(330,b) && !feat_lut_table(331,b));
    assert(feat_lut_table(332,b) && memcmp(a,b,sizeof a));
    feat_lut_select(333);
    assert(cfg.lut==333 && g_sim_lut_active);
    feat_lut_select(329);
    assert(cfg.lut==329 && g_sim_lut_active);
    puts("PASS 326 pack + 2 built-ins, SD listing, 17/33 conversion, cache, TEALORNG.CUB, live LUT, 65 and malformed rejection");
    cfg.open_gate=1; cfg.lang=1; cfg.vq=2; cfg.sscan_hz=6010; cfg.t_contrast=-15;
    feat_autosave_tick(2500,0);
    feat_autosave_tick(4500,1);
    sim_recording=1; feat_autosave_tick(5000,0); sim_recording=0;
    sim_busy=1; feat_autosave_tick(5500,0); sim_busy=0;
    assert(!writes);
    feat_autosave_tick(6000,0); feat_autosave_tick(6500,0);
    assert(writes==2 && cfg_stats[0]==1 && !strcmp(files[0],files[1]));
    feat_init();
    assert(cfg_load_result==1 && cfg.open_gate && cfg.lang && cfg.vq==2 && cfg.sscan_hz==6010 && cfg.t_contrast==-15 && cfg.lut==329);
    g100d_restore_video();
    assert(sim_og==1);
    sizes[0]-=3; feat_init(); assert(cfg_load_result==2 && cfg.open_gate);
    cfg.open_gate=0; g100d_restore_video(); assert(!sim_og);
    sim_og_error=1; cfg.open_gate=1; g100d_restore_video(); assert(!sim_og && !cfg.open_gate); sim_og_error=0;
    sim_recording=1; cfg.open_gate=1; g100d_restore_video(); assert(!sim_og && !cfg.open_gate); sim_recording=0;
    puts("PASS idle/record/menu guards, no redundant writes, reload, truncated CFG fallback, Open Gate on/off and guards");
    g100d_cfg_begin();
    cfg.guides=3; fail_write=1; feat_autosave_tick(500,0); feat_autosave_tick(2500,0);
    assert(writes==3 && cfg_stats[1]==1);
    fail_write=0; feat_autosave_tick(3500,0); assert(writes==3);
    corrupt_read=1; feat_autosave_tick(17500,0); assert(writes==4 && cfg_stats[1]==2);
    corrupt_read=0; feat_autosave_tick(32500,0); assert(writes==6);
    feat_reset_all(); feat_autosave_tick(33000,1); assert(writes==6);
    feat_autosave_tick(33500,0); assert(writes==8 && !strcmp(files[0],files[1]));
    feat_init(); assert(cfg_load_result==1 && !cfg.open_gate && !cfg.guides && cfg.open_combo==1 && !cfg.lut);
    sizes[0]=sizes[1]=5; feat_init(); assert(cfg_load_result==-1 && !cfg.open_gate);
    puts("PASS write error, backoff, readback mismatch, retry, reset and two invalid files");
    for (int k=0;k<=3;k++) {
        feat_reset_all(); cfg.open_combo=k;
        feat_autosave_tick(50000+k*5000,0);
        feat_autosave_tick(53000+k*5000,0);
        feat_init(); assert(cfg_load_result==1 && cfg.open_combo==(k==3?1:k));
    }
    puts("PASS MENU/DISP/Fn1 persistence and Fn4 fallback");
    feat_reset_all(); g100d_cfg_begin();
    test_preview_changes();
    return 0;
}
