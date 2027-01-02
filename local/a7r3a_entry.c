#include "a7r3_sys.h"
#include "a7r3_fb.h"
#include "a7r3_input.h"
#include "a7r3_dual_hud.h"
#include "a7r3_pb_focus.h"
#include "a7r3_pb_wave.h"
#include "a7r3_lv_wave.h"
#include "a7r3_audio_pos.h"
#include "a7r3_disp_state.h"
#include "a7r3_ai_bridge.h"
#include "a7r3_shutter_sfx.h"
#include "a7r3_menu_touch.h"
#include "a7r3_gesture.h"
#include "a7r3_frame_mask.h"
#include "a7r3_lut.h"
#include "a7r3_lut_view.h"
#include "a7r3_kmod.h"
#include "a7r3_bulb14.h"
#include "a7r3_raw_overrides.h"
#include "a7r3_aspect43.h"
#include "a7r3_staple_track.h"
#include "a7r3_liro.h"
#include "a7r3_gyro_log.h"
#include "a7r3_vis_trig.h"
#include "a7r3_wifi5g.h"
#include "a7r3_focus_bracket.h"
#include "a7r3_focus_bracket_view.h"
#include "a7r3_radial_menu.h"
#include "a7r3_video_mod.h"
#include "a7r3_display_cal.h"
#include "a7r3_long_exp.h"
#include "a7r3_perf_fix.h"
#include "a7r3_rear_lcd60.h"
#include "a7r3_ev_dial.h"
#include "a7r3_double_exp.h"
#include "a7r3_wb_ext.h"
#include "a7r3_ptp_raw.h"
#include "a7r3_remote_transfer.h"
#include "a7r3_af_limit.h"
#include "a7r3_laea5.h"
#include "a7r3_pixel_bin.h"
#include "a7r3_ftp_sync.h"
#include "a7r3_aed_switcher.h"
#include "a7r3_aed_boost.h"
#include "a7r3_dof_hud.h"
#include "a7r3_version.h"
#include "a7r3_config.h"
#include "a7r3_native_tab7.h"

#define GATE_ARM  "/tmp_bt/addon_arm"
#define GATE_OFF  "/tmp_bt/addon_off"
#define GATE_QUIT "/tmp_bt/addon_quit"
#define GATE_LIVE "/tmp_bt/addon_live"

extern int pthread_create(unsigned long *tid, const void *attr,
                          void *(*fn)(void *), void *arg)
    __attribute__((weak));
extern void pthread_exit(void *ret) __attribute__((weak, noreturn));
extern void (*signal(int, void (*)(int)))(int) __attribute__((weak));

/* Last-hook breadcrumbs for the fault handler (kept for compatibility with
 * helper modules that set them from their hot hooks). */
volatile unsigned long g_a7r3a_mark;
volatile unsigned long g_a7r3a_res;

static void a7r3_fault_simple(int sig)
{
    a7r3_log_hex("SDK_FAULT=", (unsigned long)sig);
    a7r3_log_hex("SDK_FAULT_MARK=", (unsigned long)g_a7r3a_mark);
    a7r3_log_hex("SDK_FAULT_RES=", (unsigned long)g_a7r3a_res);
    if (pthread_exit)
        pthread_exit((void *)0);
    for (;;)
        ;
}

static void a7r3_fault_handler(int sig, void *si, void *uc)
{
    a7r3_log_hex("SDK_FAULT=", (unsigned long)sig);
    a7r3_log_hex("SDK_FAULT_MARK=", (unsigned long)g_a7r3a_mark);
    a7r3_log_hex("SDK_FAULT_RES=", (unsigned long)g_a7r3a_res);
    if (si)
        a7r3_log_hex("SDK_FAULT_ADDR=", *(const unsigned long *)((const char *)si + 12));
    if (uc) {
        const char *u = (const char *)uc;
        a7r3_log_hex("SDK_FAULT_U84=", *(const unsigned long *)(u + 84));
        a7r3_log_hex("SDK_FAULT_U88=", *(const unsigned long *)(u + 88));
        a7r3_log_hex("SDK_FAULT_U92=", *(const unsigned long *)(u + 92));
        a7r3_log_hex("SDK_FAULT_U96=", *(const unsigned long *)(u + 96));
        a7r3_log_hex("SDK_FAULT_U100=", *(const unsigned long *)(u + 100));
    }
    if (pthread_exit)
        pthread_exit((void *)0);
    for (;;)
        ;
}

struct a7r3_ksigaction {
    void *handler;
    unsigned long flags;
    void *restorer;
    unsigned long mask[2];
};

static long a7r3_rt_sigaction(int sig, const struct a7r3_ksigaction *act)
{
    register long r7 __asm__("r7") = 174;
    register long r0 __asm__("r0") = sig;
    register long r1 __asm__("r1") = (long)act;
    register long r2 __asm__("r2") = 0;
    register long r3 __asm__("r3") = 8;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3) : "memory");
    return r0;
}

static void install_fault_handlers(void)
{
    static const int sigs[3] = { 11, 7, 4 };   /* SEGV, BUS, ILL */
    int i;
    for (i = 0; i < 3; i++) {
        struct a7r3_ksigaction sa;
        unsigned char *p = (unsigned char *)&sa;
        unsigned j;
        for (j = 0; j < sizeof(sa); j++)
            p[j] = 0;
        sa.handler = (void *)&a7r3_fault_handler;
        sa.flags = 0x4u;                       /* SA_SIGINFO */
        if (a7r3_rt_sigaction(sigs[i], &sa) < 0 && signal)
            signal(sigs[i], a7r3_fault_simple);
    }
}

static void *native_tab7_worker(void *arg)
{
    unsigned last_gate_ms = 0u;
    unsigned last_sfx_ms = 0u;
    unsigned last_dcal_ms = 0u;
    unsigned last_wave_ms = 0u;

    (void)arg;

    a7r3_log_init("/tmp_bt/addon.log");
    a7r3_log_str("SDK_TAB7_ALIVE\n");
    a7r3_log_str("SDK_A7R3A_PORT_ALIVE\n");
    a7r3_log_str("SDK_PORT_UPSTREAM=v3.7.4\n");
    a7r3_log_str("SDK_EXT_VER=" A7R3_EXT_VERSION "\n");
    install_fault_handlers();
    a7r3_maps_reload();

    /* Never stack two copies in one boot: the old hooks would still be live. */
    if (a7r3_file_exists(GATE_LIVE)) {
        a7r3_log_str("SDK_ALREADY_LOADED\n");
        return NULL;
    } else {
        int fd = a7r3_open(GATE_LIVE, A7R3_O_WRONLY | A7R3_O_CREAT, 0644);
        if (fd >= 0)
            a7r3_close(fd);
    }

    if (a7r3_fb_open() != 0) {
        a7r3_log_str("SDK_FB_FAIL\n");
        return NULL;
    }

    /* Native Route A1 never draws a full-screen overlay; keep guard=0 & swallow=0
     * so Sony's GPU UI runs at full native frame rate with zero flicker overhead. */
    a7r3_fb_install_ioctl_hook();
    a7r3_fb_set_guard_active(0);

    a7r3_input_install();
    a7r3_input_set_swallow(0, 0);

    a7r3_pb_focus_install();
    a7r3_pb_wave_install();         /* 需要 fb ioctl 钩子与 pb_focus 回放状态；默认关闭，由菜单开启 */
    a7r3_lv_wave_install();
    a7r3_audio_pos_install();
    a7r3_disp_state_install();
    a7r3_ai_bridge_install();
    /* SFX first: it resolves the fsys/SD read symbols the histogram payload falls back to. */
    a7r3_shutter_sfx_install();
    a7r3_dual_hud_install();
    a7r3_shutter_sfx_refresh_state();
    a7r3_menu_touch_install();
    a7r3_gesture_install();
    a7r3_frame_mask_install();
    /* Card-side a7r3_fl4.ko must be loaded before the LUT module checks its device. */
    a7r3_kmod_ensure_fl4();
    a7r3_lut_install();
    a7r3_bulb14_install();
    a7r3_raw_overrides_install();
    a7r3_aspect43_install();
    a7r3_staple_track_install();
    a7r3_liro_install();
    a7r3_gyro_log_install();
    a7r3_vis_trig_install();
    a7r3_wifi5g_install();
    a7r3_focus_bracket_install();
    a7r3_video_mod_install();
    a7r3_display_cal_install();
    a7r3_perf_fix_install();
    a7r3_rear_lcd60_install();
    a7r3_lut_view_install();
    a7r3_focus_bracket_view_install();
    a7r3_long_exp_install();
    a7r3_ev_dial_install();
    a7r3_dexp_install();
    a7r3_wb_ext_install();
    a7r3_ptp_raw_install();
    a7r3_rt_install();
    a7r3_af_limit_install();
    a7r3_laea5_install();
    a7r3_pixel_bin_install();
    a7r3_ftp_sync_install();
    a7r3_aed_switcher_install();
    a7r3_aed_boost_install();
    a7r3_dof_hud_install();
    a7r3_radial_menu_install();

    if (a7r3_native_tab7_install() != 0) {
        a7r3_log_str("SDK_TAB7_INSTALL_ERR\n");
    } else {
        (void)a7r3_config_load_and_apply();
        /* Success feedback for EXEC / RAM load: the add-on is installed and menu hooks are live. */
        a7r3_fb_toast_show("EXT LOADED", 2500u);
        a7r3_log_str("SDK_TOAST_SHOWN\n");
        /* Completion evidence required by the A7R3A persistent loader's health gate. */
        a7r3_log_str("SDK_INSTALL_COMPLETE\n");
    }

    for (;;) {
        unsigned now;

        a7r3_nanosleep_ms(a7r3_menu_touch_get_enabled() ? 15u : 25u);
        now = a7r3_now_ms();

        if ((unsigned)(now - last_gate_ms) >= 200u) {
            last_gate_ms = now;
            if (a7r3_file_exists(GATE_QUIT)) {
                a7r3_config_shutdown();
                a7r3_input_set_ev_dial_shield(0);
                a7r3_dual_hud_set_enabled(0);
                a7r3_pb_focus_set_enabled(0);
                a7r3_pb_wave_set_mode(0);
                a7r3_lv_wave_set_mode(0);
                a7r3_dof_hud_set_enabled(0);
                a7r3_shutter_sfx_set_enabled(0);
                a7r3_menu_touch_set_enabled(0);
                a7r3_gesture_set_enabled(0);
                a7r3_frame_mask_set_ratio(0);
                a7r3_frame_mask_set_rec_frame(0);
                a7r3_lut_select(0);

                a7r3_native_tab7_remove();
                a7r3_radial_menu_remove();
                a7r3_ptp_raw_remove();
                a7r3_rt_remove();
                a7r3_af_limit_remove();
                a7r3_laea5_remove();
                a7r3_pixel_bin_remove();
                a7r3_ftp_sync_remove();
                a7r3_aed_switcher_remove();
                a7r3_aed_boost_remove();
                a7r3_dof_hud_remove();
                a7r3_wb_ext_remove();
                a7r3_dexp_remove();
                a7r3_ev_dial_remove();
                a7r3_long_exp_remove();
                a7r3_lut_view_remove();
                a7r3_focus_bracket_view_remove();
                a7r3_rear_lcd60_set_enabled(0, 0);
                a7r3_rear_lcd60_remove();
                a7r3_perf_fix_set_enabled(0);
                a7r3_perf_fix_remove();
                a7r3_display_cal_set_preset(0);
                a7r3_display_cal_remove();
                a7r3_video_mod_set_enabled(0);
                a7r3_video_mod_remove();
                a7r3_focus_bracket_remove();
                a7r3_wifi5g_set_enabled(0);
                a7r3_wifi5g_remove();
                a7r3_aspect43_set_enabled(0);
                a7r3_aspect43_remove();
                a7r3_staple_track_remove();
                a7r3_gyro_log_set_enabled(0);
                a7r3_gyro_log_remove();
                a7r3_vis_trig_set_mode(0);
                a7r3_vis_trig_remove();
                a7r3_liro_remove();
                a7r3_raw_overrides_remove();
                a7r3_bulb14_remove();
                a7r3_lut_remove();
                a7r3_frame_mask_remove();
                a7r3_gesture_remove();
                a7r3_menu_touch_remove();
                a7r3_shutter_sfx_uninstall();
                a7r3_ai_bridge_remove();
                a7r3_disp_state_remove();
                a7r3_audio_pos_set_moved(0);
                a7r3_audio_pos_remove();
                a7r3_lv_wave_remove();
                a7r3_pb_wave_remove();
                a7r3_pb_focus_remove();
                a7r3_dual_hud_remove();
                a7r3_input_remove();
                a7r3_fb_remove_ioctl_hook();
                a7r3_fb_close();
                a7r3_unlink(GATE_LIVE);
                a7r3_log_str("SDK_TAB7_QUIT\n");
                return NULL;
            }
        }

        if ((unsigned)(now - last_sfx_ms) >= 500u) {
            last_sfx_ms = now;
            a7r3_shutter_sfx_refresh_state();
        }

        if ((unsigned)(now - last_dcal_ms) >= 150u) {
            last_dcal_ms = now;
            a7r3_display_cal_tick();
            a7r3_config_tick();
        }

        a7r3_gesture_tick();
        a7r3_menu_touch_tick();
        a7r3_pb_focus_tick(0);
        if ((unsigned)(now - last_wave_ms) >= 100u) {
            last_wave_ms = now;
            a7r3_pb_wave_tick();
        }
        a7r3_lv_wave_tick();
        a7r3_dof_hud_tick();
        a7r3_disp_state_tick();
        a7r3_audio_pos_set_moved(a7r3_lv_wave_get_mode() != A7R3_LV_WAVE_OFF);
        a7r3_radial_menu_tick();
        a7r3_frame_mask_tick();
        a7r3_lut_view_tick();
        a7r3_display_cal_view_tick();
        a7r3_focus_bracket_view_tick();
        a7r3_long_exp_tick();
        a7r3_liro_tick();
        a7r3_ev_dial_tick();
        a7r3_dexp_tick();
        a7r3_wb_ext_tick();
        a7r3_ptp_raw_tick();
        a7r3_rt_tick();
        a7r3_af_limit_tick();
    }
}

__attribute__((constructor)) static void demo_tab7_ctor(void)
{
    unsigned long tid = 0;
    int (*volatile pcreate)(unsigned long *, const void *,
                            void *(*)(void *), void *) = pthread_create;
    if (!a7r3_comm_is_im())
        return;
    if (!a7r3_file_exists(GATE_ARM) || a7r3_file_exists(GATE_OFF))
        return;
    if (pcreate)
        pcreate(&tid, NULL, native_tab7_worker, NULL);
}
