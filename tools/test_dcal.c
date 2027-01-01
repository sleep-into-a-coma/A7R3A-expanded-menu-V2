/* Host regression test. Build after build.ps1 -RebaseOnly with
 * zig cc -O2 -Ibuild/src/core -Ibuild/src/modules tools/test_dcal.c -o build/test_dcal.exe
 * Tests use only simulated pages. No camera or firmware image is needed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "a7r3_sys.h"
#include "a7r3_input.h"
#include "a7r3_menu_touch.h"

/* Exclude UI and hardware callbacks from the standalone host link. */
#include "a7r3_config.h"
#include "a7r3_lut_view.h"
#include "a7r3_fb.h"
#include "a7r3_draw.h"
#include "a7r3_draw_latin4.h"
#include "a7r3_i18n.h"
#define a7r3_fb_panel_hide() ((void)0)
#define a7r3_lut_view_is_open() 0
#define a7r3_fb_panel_is_active() 0
#define a7r3_menu_exit_begin(...) ((void)0)
#define a7r3_fb_panel_drop(...) ((void)0)
#define a7r3_config_request_save_now() ((void)0)
#define a7r3_input_send_key_click_passthrough(...) 0
#define a7r3_menu_exit_step(...) 0
#define a7r3_config_mark_dirty() ((void)0)
#define a7r3_i18n_get_lang() 0
#define a7r3_draw_fill_rect_s(...) ((void)0)
#define a7r3_l4_draw_s(...) ((void)0)
#define a7r3_draw_alpha4_s(...) ((void)0)
#define a7r3_draw_text_ascii_s(...) ((void)0)
#define a7r3_draw_stroke_rect_s(...) ((void)0)
#define a7r3_l4_draw_centered_s(...) ((void)0)
#define a7r3_fb_panel_set(...) 0
#define a7r3_pm_readable(p,n) 0
#define a7r3_dsb() ((void)0)
#define a7r3_input_set_panel_cb(cb) ((void)0)
#include "a7r3_display_cal.c"

static unsigned now_ms, restores, opens;
static uint32_t panel_page[1024], ctrl[1024];
static uint16_t ram[VPH_TPL_MAP_BYTES/2], initial[VPH_TPL_MAP_BYTES/2];
#define SLOT ctrl[VPH_SLOT_OFF/4]
#define PANEL panel_page[VPH_PANEL_OFF/4]
#define M(t,i) ram[(k_lcd_mtx_off[t]+VPH_MTXA_OFF)/2+(i)]
#define L(t,i) ram[k_lcd_lut_off[t]/2+(i)]

unsigned a7r3_now_ms(void) { return now_ms; }
void a7r3_nanosleep_ms(unsigned ms) { assert(0); }
void a7r3_menu_exit_cancel(struct a7r3_menu_exit_sm *s) {}
void a7r3_log_hex(const char *s, unsigned long v) {}
void a7r3_log_str(const char *s) {}
unsigned long a7r3_mod_base(const char *name) { return 0; }
long a7r3_read(int fd, void *p, size_t n) { return -1; }
long a7r3_write(int fd, const void *p, size_t n) { return -1; }
int a7r3_open(const char *s, int flags, int mode) {
    if (strcmp(s, "/dev/mem")) return -1;
    opens++;
    return 1;
}
int a7r3_close(int fd) { return 0; }
int a7r3_munmap(void *p, size_t n) { return 0; }
void *a7r3_mmap2(void *addr, size_t len, int prot, int flags, int fd, unsigned long pg) {
    switch (pg << 12) {
    case VPH_PANEL_PAGE_PA: return panel_page;
    case VPH_CTRL_PAGE_PA: return ctrl;
    case VPH_TPL_BASE_PA: return ram;
    default: assert(0); return NULL;
    }
}
void a7r3_config_restore_display_cal(void) {
    restores++;
    a7r3_display_cal_set_preset(A7R3_DCAL_PRESET_COOL);
}

static void populate(int t) {
    M(t,0) = M(t,4) = M(t,8) = 512;
    for (int c=0; c<3; ++c)
        for (int i=0; i<32; ++i) L(t,c*40+i) = i*64;
}

int main(void) {
    assert(a7r3_display_cal_install() < 0);
    assert(!a7r3_display_cal_is_ready() && opens == 1);
    populate(6);
    now_ms = 1999;
    a7r3_display_cal_tick();
    assert(opens == 1);
    now_ms++;
    a7r3_display_cal_tick();
    assert(!g_dcal_ready && !restores);
    populate(35);
    populate(8);
    populate(9);
    L(9,16) = 2048;
    memcpy(initial, ram, sizeof ram);
    SLOT = 5;
    now_ms += 2000;
    a7r3_display_cal_tick();
    assert(!g_dcal_ready);
    SLOT = 4;
    PANEL = 2;
    now_ms += 2000;
    a7r3_display_cal_tick();
    assert(!g_dcal_ready && !memcmp(initial, ram, sizeof ram));
    PANEL = 0;
    now_ms += 2000;
    a7r3_display_cal_tick();
    assert(g_dcal_ready && restores == 1 && g_preset == 3);
    assert(g_tpl_valid[6] && g_tpl_valid[8] && g_tpl_valid[35]);
    assert(!g_tpl_valid[0] && !g_tpl_valid[9]);
    a7r3_display_cal_set_preset(A7R3_DCAL_PRESET_RED);
    assert(M(6,0) == 109 && M(35,0) == 109 && M(8,0) == 109);
    assert(M(0,0) == 0 && M(9,0) == 512);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_BRIGHT, 15);
    assert(L(6,16) != 1024 && L(0,16) == 0 && L(9,16) == 2048);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_GAMMA, 30);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_GAMMA_R, 30);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_BLACK, -30);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_CONTRAST, 30);
    a7r3_display_cal_set_param(A7R3_DCAL_PARAM_BRIGHT, -30);
    assert(L(6,16) == 0);
    a7r3_display_cal_set_preset(0);
    assert(!memcmp(initial, ram, sizeof ram));
    L(8,16) = 0;
    a7r3_display_cal_set_preset(A7R3_DCAL_PRESET_RED);
    assert(M(8,0) == 512);
    L(8,16) = 1024;
    a7r3_display_cal_set_preset(0);
    assert(!memcmp(initial, ram, sizeof ram));
    now_ms += 5000;
    a7r3_display_cal_tick();
    assert(restores == 1);
    a7r3_display_cal_remove();
    now_ms += 5000;
    a7r3_display_cal_tick();
    assert(!g_dcal_ready);
    for (int i = 0; i < VPH_TPL_COUNT; ++i) populate(i);
    memcpy(initial, ram, sizeof ram);
    PANEL = 1;
    ctrl[VPH_APPLIED_OFF/4] = 7;
    assert(a7r3_display_cal_install() == 0);
    a7r3_display_cal_set_preset(A7R3_DCAL_PRESET_RED);
    for (int i = 0; i < VPH_TPL_COUNT; ++i) assert(M(i,0) == 109);
    assert(ctrl[VPH_APPLIED_OFF/4] == 7);
    a7r3_display_cal_remove();
    assert(!memcmp(initial, ram, sizeof ram));
    puts("OK: delayed LCD readiness, sparse banks, invalid controls, presets, tone, restore");
}
