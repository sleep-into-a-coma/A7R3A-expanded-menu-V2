#!/usr/bin/env python3
"""Guard the V2.22fix A7R3A behavior while carrying upstream v3.6.1.

This is intentionally a source-marker check.  It does not replace camera
validation; it prevents the most damaging failure mode from the earlier
merge: silently losing V2.22fix fixes or compiling new v3.6.1 features as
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

    # New v3.6.1 modules and their A7R3A runtime bases.  The VU3/VU5 playback
    # zoom/delete view hooks are intentionally guarded: the dumped A7R3A
    # fw1.00 library set contains viewUnified2/4/7, not the R3 v3.10 pair.
    require("modules/a7r3_pb_focus.c",
            "A7R3A_BUILD", "0x00153028", "0x0014C038")
    require("modules/a7r3_pixel_bin.c", "0x00CA7624")
    require("modules/a7r3_gyro_log.c", "PA_GYRO_RING", "SDK_GYRO_LOG_READY")
    require("modules/a7r3_ftp_sync.c", "SDK_FTP=READY")
    require("modules/a7r3_vis_trig.c", "PA_GYRO_RING", "SDK_VTRIG_READY")

    # No feature may be compiled as an upstream no-op stub in this port.
    build = (ROOT / "build.ps1").read_text(encoding="utf-8", errors="replace")
    if re.search(r"A7R3_FEAT_[A-Z0-9_]+=0", build):
        raise SystemExit("carry check failed: a v3.6.1 feature is disabled in build.ps1")
    for module in ("a7r3_gyro_log.c", "a7r3_laea5.c", "a7r3_pixel_bin.c",
                   "a7r3_ftp_sync.c", "a7r3_vis_trig.c"):
        if module not in build:
            raise SystemExit(f"carry check failed: {module} is not compiled")

    # Compiling a new module is not enough: the A7R3A entry point must really
    # install it before native_tab7_install(), otherwise its menu rows stay
    # gray because the readiness flags never become true.
    entry = (ROOT / "local" / "a7r3a_entry.c").read_text(encoding="utf-8", errors="replace")
    for install in (
        "a7r3_gyro_log_install", "a7r3_laea5_install", "a7r3_pixel_bin_install",
        "a7r3_ftp_sync_install", "a7r3_vis_trig_install",
    ):
        if f"{install}();" not in entry:
            raise SystemExit(f"carry check failed: {install} is not called by the A7R3A entry")

    # The two upstream v3.6.1 kernel-side additions have A7R3A-specific
    # addresses.  Keep them from silently reverting to R3 constants.
    b14 = (ROOT / "kmod" / "fl4" / "a7r3_bulb14_data.h").read_text(
        encoding="utf-8", errors="replace")
    for marker in ("0x6391A3A2u", "0x6391A3AFu", "0x638E2351u",
                   "0x64747874u", "0x64744680u"):
        if marker not in b14:
            raise SystemExit(f"carry check failed: A7R3A BULB14 data lacks {marker}")
    fl4 = (ROOT / "kmod" / "fl4" / "fl4.c").read_text(encoding="utf-8", errors="replace")
    if "build_movwt_jump(bulb14_patch" not in fl4:
        raise SystemExit("carry check failed: BULB14 does not use the A7R3A ARM jump builder")
    if "a7r3_bulb14_build_patch" in fl4:
        raise SystemExit("carry check failed: BULB14 uses upstream's Thumb-bit helper")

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

    print("[OK] V2.22fix carry markers, full v3.6.1 modules, and A7R3A bases present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
