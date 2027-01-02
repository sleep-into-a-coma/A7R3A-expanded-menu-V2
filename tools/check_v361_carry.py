#!/usr/bin/env python3
"""Guard the A7R3A port while carrying upstream v3.7.4.

This is intentionally a source-marker check.  It does not replace camera
validation; it prevents the most damaging failure mode from the earlier
merge: silently losing A7R3A fixes or compiling new v3.7.4 features as
no-op stubs while leaving their menu rows present.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "build" / "src"


def read(rel: str) -> str:
    return (SRC / rel).read_text(encoding="utf-8", errors="replace")


def require(rel: str, *needles: str) -> None:
    text = read(rel)
    for needle in needles:
        if needle not in text:
            raise SystemExit(f"carry check failed: {rel} lacks {needle!r}")


def forbid(rel: str, *needles: str) -> None:
    text = read(rel)
    for needle in needles:
        if needle in text:
            raise SystemExit(f"carry check failed: {rel} still contains {needle!r}")


def main() -> int:
    # The experimental custom EV-dial targets are deliberately not part of
    # the port.  The original A7R3A hold-to-adjust behavior stays in place.
    forbid("modules/a7r3_config.c", 'CFG_PRIVATE("ev_target"', 'CFG_INT("ev_target"')
    forbid("modules/a7r3_ev_dial.c", "a7r3_input_get_ev_dial_shield")
    forbid("modules/a7r3_native_tab7.c", "PROC_ID_EXT_EV_TARGET")

    # V2.22fix menu/activation fixes that upstream v3.6.1 still does not
    # contain: PTP RAW may be armed before libptp loads; the EV hold-key row
    # does not depend on the separate physical-dial shield row; popup state
    # is cached without dereferencing stale camera UI pointers.
    require("modules/a7r3_ptp_raw.c", "SDK_PTP_RAW=ON_PENDING_LIBS", "SDK_PTP_RAW=LIBS_READY")
    require("modules/a7r3_config.c", 'CFG_INT("ptp_raw",          0, 1,  NULL')
    require("modules/a7r3_native_tab7.c", "g_mlt_popup_open", "MSG_T7_PTP_PENDING")
    forbid("modules/a7r3_native_tab7.c",
           "if (!a7r3_input_get_ev_dial_shield())",
           "PROC_ID_EXT_PTP_RAW && !a7r3_ptp_raw_is_ready")

    # V2.22fix A7R3A fixes carried through the three-way merge.
    require("core/a7r3_fb.c",
            "ov_slot_write_transparent", "ov_slot_under_capture", "g_ftp_hud_slot")
    require("modules/a7r3_kmod.c", "KMOD_TMP_DMA_PATH")
    require("modules/a7r3_lut.c", "scan_sd_drive_packs", "scan_all_packs(prefer_sd)")
    require("modules/a7r3_pb_wave.c", "a7r3_fb_pb_box_is_suppressed")
    require("modules/a7r3_lv_wave.c", "LV_UI_SETTLE_MS")
    require("modules/a7r3_aspect43.c", "Do not free replaced sub-array entries")

    # New v3.6.1/v3.7.4 modules and their A7R3A runtime bases.  The VU3/VU5 playback
    # zoom/delete view hooks are intentionally guarded: the dumped A7R3A
    # fw1.00 library set contains viewUnified2/4/7, not the R3 v3.10 pair.
    require("modules/a7r3_pb_focus.c",
            "A7R3A_BUILD", "0x00153028", "0x0014C038")
    require("modules/a7r3_pixel_bin.c", "0x00CA7624")
    require("modules/a7r3_gyro_log.c", "PA_GYRO_RING", "SDK_GYRO_LOG_READY")
    require("modules/a7r3_ftp_sync.c", "SDK_FTP=READY")
    require("modules/a7r3_vis_trig.c", "PA_GYRO_RING", "SDK_VTRIG_READY")
    require("modules/a7r3_pb_focus.c", 'a7r3_mod_base("/libbackup.so")', "0x1205u")

    # Upstream v3.6.2 PR #37: the RAW override module must be present in the
    # source tree, menu, build and A7R3A entry point.  The FL4 decoder is
    # implemented locally with A7R3A addresses; it must not fall back to R3
    # VAs (the A7R3A firmware is a different build).
    require("modules/a7r3_raw_overrides.c", "SDK_RAW_OV_READY", "SDK_RAW_OV_SET=")
    require("modules/a7r3_raw_overrides.h", "a7r3_raw_overrides_install")
    require("modules/a7r3_native_tab7.c",
            "PROC_ID_EXT_RAWOV_SUBMENU", "PROC_ID_EXT_RAWOV_MXCM")
    require("core/a7r3_features.h", "A7R3_FEAT_RAW_OVERRIDES")

    # No feature may be compiled as an upstream no-op stub in this port.
    build = (ROOT / "build.ps1").read_text(encoding="utf-8", errors="replace")
    if re.search(r"A7R3_FEAT_[A-Z0-9_]+=0", build):
        raise SystemExit("carry check failed: a v3.6.1 feature is disabled in build.ps1")
    for module in ("a7r3_dof_hud.c", "a7r3_gyro_log.c", "a7r3_laea5.c", "a7r3_pixel_bin.c",
                   "a7r3_ftp_sync.c", "a7r3_vis_trig.c", "a7r3_raw_overrides.c"):
        if module not in build:
            raise SystemExit(f"carry check failed: {module} is not compiled")
    if "'-DA7R3_FEAT_RAW_OVERRIDES=1'" not in build:
        raise SystemExit("carry check failed: RAW override feature is not enabled")

    # Compiling a new module is not enough: the A7R3A entry point must really
    # install it before native_tab7_install(), otherwise its menu rows stay
    # gray because the readiness flags never become true.
    entry = (ROOT / "local" / "a7r3a_entry.c").read_text(encoding="utf-8", errors="replace")
    for install in (
        "a7r3_gyro_log_install", "a7r3_laea5_install", "a7r3_pixel_bin_install",
        "a7r3_ftp_sync_install", "a7r3_vis_trig_install",
        "a7r3_raw_overrides_install", "a7r3_dof_hud_install",
    ):
        if f"{install}();" not in entry:
            raise SystemExit(f"carry check failed: {install} is not called by the A7R3A entry")
    if "a7r3_raw_overrides_remove();" not in entry:
        raise SystemExit("carry check failed: RAW overrides are never restored at unload")
    require("modules/a7r3_dof_hud.c", "0x04336990u", "0x0462AE24u", "0x0465CCC0u", "0x0461185Cu",
            'a7r3_open("/dev/mem", A7R3_O_RDONLY, 0)')
    require("core/a7r3_fb.c", "g_dofh_under_a", "ov_slot_tick_locked(&g_dof_hud_slot,")
    menu = read("modules/a7r3_native_tab7.c")
    require("modules/a7r3_native_tab7.c", "g_tab7_page_ptrs, 5, &g_tab7_props",
            "g_grp_shoot_nodes[8].count = 2 + n", "a7r3_dof_hud_reset();")
    for idx, count in enumerate((6, 3, 5, 6, 3)):
        require("modules/a7r3_native_tab7.c",
                f"&g_page_nodes[{idx}], node_vptr, g_p{idx+1}_ptrs, {count},")
        nodes = re.findall(rf"zero_node\(&g_p{idx+1}_nodes\[(\d+)\]", menu)
        if sorted(map(int, nodes)) != list(range(count)):
            raise SystemExit(f"unexpected Tab 7 page {idx+1} rows")
    if not re.search(r"&g_p3_nodes\[1\],\s*node_vptr,\s*g_sub_dof_page_ptrs,\s*2,", menu):
        raise SystemExit("DoF HUD missing from display page")
    require("modules/a7r3_config.c", '"dof_hud.enable"', '"dof_hud.mask"', '"dof_hud.style"', '"dof_hud.pos"')
    for action in ("tick()", "remove()", "set_enabled(0)"):
        if f"a7r3_dof_hud_{action};" not in entry:
            raise SystemExit(f"missing DoF HUD {action}")
    if "SDK_PORT_UPSTREAM=v3.7.4" not in entry:
        raise SystemExit("carry check failed: A7R3A entry does not report upstream v3.7.4")
    if 'A7R3_EXT_VERSION       "V2.26-dev"' not in read("core/a7r3_version.h"):
        raise SystemExit("carry check failed: version header is not V2.26-dev")

    # A7R3A RAW override addresses and guards.  These values were derived from
    # the A7R3A av-cam.bin, not copied from the R3 table in vendor/.
    raw = (ROOT / "kmod" / "fl4" / "a7r3_raw_ov_data.h").read_text(
        encoding="utf-8", errors="replace")
    fl4 = (ROOT / "kmod" / "fl4" / "fl4.c").read_text(encoding="utf-8", errors="replace")
    for marker in ("0x6465cb2du", "0x6467bf0bu", "0x6467bf0du", "0x6467bf0au",
                   "0x64370e94u", "0x6474a3a8u", "0x6474d93cu",
                   "0x640ffea0u", "0x641045c0u", "0x6435c944u", "0x6463687bu",
                   "0x64680822u", "0x64680864u", "0x64351f98u"):
        if marker not in raw:
            raise SystemExit(f"carry check failed: A7R3A RAW table lacks {marker}")
    for forbidden in ("0x646435f5u", "0x6466167bu", "0x6466167du", "0x6466167au",
                      "0x6435778cu", "0x6466c4e3u", "0x64665f51u", "0x64665f93u"):
        if forbidden in raw:
            raise SystemExit(f"carry check failed: A7R3A RAW table still uses R3 {forbidden}")
    for marker in ("a7r3_raw_ov_data.h", "A7R3_LUT_FD_RAW_OV", "raw_ov_control",
                   "do_raw_ov_transition", "raw_ov_failing_guards"):
        if marker not in fl4:
            raise SystemExit(f"carry check failed: FL4 lacks RAW override marker {marker}")

    # The two upstream v3.6.1 kernel-side additions have A7R3A-specific
    # addresses.  Keep them from silently reverting to R3 constants.
    b14 = (ROOT / "kmod" / "fl4" / "a7r3_bulb14_data.h").read_text(
        encoding="utf-8", errors="replace")
    if "0x6391A56Eu" not in b14 or "A7R3_BULB14_CLEAN_PATCH" not in b14:
        raise SystemExit("missing A7R3A clean BULB14 tail")
    if "a7r3_bulb14_write_clean(want_on)" not in fl4 or "fl4_bulb14_entry" in fl4:
        raise SystemExit("BULB14 must use the clean tail, without the legacy entry hook")
    for module, prefix in (("remote_transfer", "rt"), ("af_limit", "af_limit"),
                           ("aed_switcher", "aed_switcher"), ("aed_boost", "aed_boost")):
        if f"a7r3_{module}.c" not in build:
            raise SystemExit(f"missing build unit {module}")
        for action in ("install", "remove"):
            if f"a7r3_{prefix}_{action}();" not in entry:
                raise SystemExit(f"missing {prefix} {action}")
    require("modules/a7r3_lv_wave.c", "0x00297d10UL", "0x00284978UL", "0x00295ab0UL",
            "lv_any_shortcut_open()", "a7r3_af_limit_is_open()")
    require("modules/a7r3_display_cal.c", "0x04641000UL", "0x043b3000UL", "0x043b1000UL")
    require("modules/a7r3_native_tab7.c", "0x7f0108ffu", "STR_SYN_AED_M_SCAN")
    require("modules/a7r3_config.c", '"af_limit.mask"', '"aed_boost"')
    require("modules/a7r3_remote_transfer.c", 'a7r3_rt_func("libInfraRemote.so"', 'orig[16].code')
    require("modules/a7r3_vis_trig.c", "0x04625E08")

    laea5 = (ROOT / "kmod" / "laea5" / "a7r3_laea5_af.c").read_text(
        encoding="utf-8", errors="replace")
    for marker in ("0x6389ba2cu", "0x6389ba58u", "0x63f10df9u", "0x64670421u",
                   "0x646738b9u", "0x638973fdu", "0x63d184dfu"):
        if marker not in laea5:
            raise SystemExit(f"carry check failed: LA-EA5 source lacks {marker}")
    for forbidden in ("0x6388cfbcu", "0x6388cfe8u", "0x63efcda0u",
                      "0x64659029u", "0x6388898du", "0x63d06673u"):
        if forbidden in laea5:
            raise SystemExit(f"carry check failed: LA-EA5 source still uses R3 {forbidden}")

    # All V2.22fix Tab7 procedure IDs and config keys must survive the port.
    old_menu_ids = {
        "PROC_ID_EXT_EV_SHIELD",
        "PROC_ID_EXT_LIRO_MENU", "PROC_ID_EXT_PTP_RAW", "PROC_ID_EXT_LUT_SELECT",
        "PROC_ID_EXT_RADIAL_SHORTCUT", "PROC_ID_EXT_LONG_EXP",
    }
    tab7 = read("modules/a7r3_native_tab7.c")
    missing = sorted(x for x in old_menu_ids if x not in tab7)
    if missing:
        raise SystemExit(f"carry check failed: old Tab7 IDs missing: {missing}")
    cfg = read("modules/a7r3_config.c")
    old_cfg_keys = {
        "ptp_raw", "liro.menu", "lut.mode", "wb.mode", "vid.enable", "radial.shortcut",
    }
    missing = sorted(k for k in old_cfg_keys if f'"{k}"' not in cfg)
    if missing:
        raise SystemExit(f"carry check failed: old config keys missing: {missing}")

    print("[OK] V2.26-dev carry markers, full v3.7.4 modules, RAW overrides and A7R3A bases present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
