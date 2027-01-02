/* Offline A7R3A test. Link with build/src/core/a7r3_draw_latin4.c after rebase. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "a7r3_sys.h"
#include "a7r3_fb.h"
#include "a7r3_pb_focus.h"
#include "a7r3_menu_touch.h"
#include "a7r3_disp_state.h"
#include "a7r3_dual_hud.h"
#include "a7r3_lut_view.h"
#include "a7r3_display_cal.h"
#include "a7r3_double_exp.h"
#include "a7r3_radial_menu.h"
#include "a7r3_af_limit.h"

static int reads, frames, hidden, menu, live = 1, left, short_at, closed;
static unsigned mock_ms;
static uint16_t focal = 500, iris = 5120;
static long dof_pread(int fd, uint32_t pa, void *buf, uint32_t len);
static int stage(int x, int y, int w, int h, const uint16_t *pixels);
#define A7R3A_DOF_HOST_TEST
#define a7r3_open(path,flags,mode) (assert((flags)==0 && !strcmp(path,"/dev/mem")), 9)
#define a7r3_close(fd) (assert((fd)==9), ++closed)
#define a7r3_log_str(s) ((void)0)
#define a7r3_dsb() ((void)0)
#define a7r3_now_ms() (mock_ms+=100u)
#define a7r3_fb_last_ioctl_ms() mock_ms
#define a7r3_fb_overlay_pump() ((void)0)
#define a7r3_fb_dof_hud_hide() (++hidden)
#define a7r3_fb_dof_hud_set stage
#define a7r3_pb_focus_is_liveview() live
#define a7r3_dual_hud_get_lcd_mode() 0
#define a7r3_menu_touch_menu_open() menu
#define a7r3_menu_touch_fn_open() 0
#define a7r3_menu_touch_wb_open() 0
#define a7r3_lut_view_is_open() 0
#define a7r3_display_cal_is_view_open() 0
#define a7r3_dexp_browser_is_open() 0
#define a7r3_radial_menu_is_open() 0
#define a7r3_radial_menu_is_cfg_open() 0
#define a7r3_af_limit_is_open() 0
#define a7r3_disp_has_left_bar() left
#include "a7r3_dof_hud.c"

static long dof_pread(int fd, uint32_t pa, void *buf, uint32_t len)
{
    uint32_t distance = 20000;
    uint16_t mag = 1024;
    assert(fd == 9);
    ++reads;
    memset(buf, 0, len);
    switch (pa) {
    case 0x04336990: assert(len == 4); memcpy(buf, &distance, 4); break;
    case 0x0462AE24:
        assert(len == 20);
        memcpy(buf, &mag, 2);
        memcpy((char *)buf+18, &focal, 2);
        break;
    case 0x0465CCC0: assert(len == 2); memcpy(buf, &iris, 2); break;
    case 0x0461185C: assert(len == 1); break;
    default: assert(0);
    }
    return reads == short_at ? len-1 : len;
}

static int stage(int x, int y, int w, int h, const uint16_t *pixels)
{
    assert(x >= 0 && y >= 0 && x+w <= 640 && y+h <= 480);
    assert(w > 0 && h > 0 && w <= 432 && h <= 64);
    int i = 0;
    while (i < w*h && !pixels[i]) ++i;
    assert(i < w*h);
    ++frames;
    return 0;
}

int main(void)
{
    struct dof_calc ff, crop;
    calc_dof(20000, 500, 5120, 1024, 0, &ff);
    calc_dof(20000, 500, 5120, 1024, 1, &crop);
    assert(ff.valid && ff.f_num_x100 == 400 && ff.dist_mm == 2000);
    assert(ff.hyperfocal_mm == 20883 && crop.hyperfocal_mm == 31300);
    assert(ff.near_mm < crop.near_mm && crop.near_mm < 2000);
    assert(ff.far_mm > crop.far_mm && crop.far_mm > 2000);
    calc_dof(2621440000u, 500, 5120, 0, 0, &ff);
    assert(ff.is_inf && ff.is_far_inf && ff.near_mm == ff.hyperfocal_mm);
    assert(a7r3_dof_hud_install() == 0);
    a7r3_dof_hud_tick();
    assert(!reads && !frames);
    a7r3_dof_hud_set_enabled(1);
    for (left = 0; left < 2; ++left)
    for (int pos = 0; pos < 2; ++pos)
    for (int style = 0; style < 2; ++style)
    for (int mask = 1; mask <= 63; ++mask) {
        a7r3_dof_hud_set_pos(pos);
        a7r3_dof_hud_set_style(style);
        a7r3_dof_hud_set_mask(mask);
        a7r3_dof_hud_tick();
    }
    assert(frames == 504);
    left = 0;
    for (int i = 1; i <= 4; ++i) {
        short_at = reads+i;
        a7r3_dof_hud_tick();
        assert(!g_shown && hidden == i);
        a7r3_dof_hud_tick();
        assert(g_shown);
    }
    focal = 0; a7r3_dof_hud_tick(); assert(!g_shown);
    focal = 500; iris = 0; a7r3_dof_hud_tick(); assert(!g_shown);
    iris = 5120; a7r3_dof_hud_tick(); assert(g_shown);
    menu = 1; a7r3_dof_hud_tick(); assert(!g_shown);
    menu = 0; a7r3_dof_hud_tick(); assert(g_shown);
    live = 0; a7r3_dof_hud_tick(); assert(!g_shown);
    live = 1; a7r3_dof_hud_tick(); assert(g_shown);
    a7r3_dof_hud_set_mask(0); a7r3_dof_hud_tick(); assert(!g_shown);
    a7r3_dof_hud_reset();
    assert(!a7r3_dof_hud_get_enabled() && a7r3_dof_hud_get_mask() == 7);
    a7r3_dof_hud_remove();
    assert(closed == 1 && !a7r3_dof_hud_is_ready());
    puts("OK DoF math, 504 layouts, short reads, hide/recovery and reset");
}
