"""A7R3A-specific source patches applied after rebase_latest.py.

The old port's port_patches.py targeted the old upstream snapshot.  This file
keeps only the small set of fixes that still apply to the v3.3 source tree.
Every replacement is asserted exactly once so a future upstream refresh cannot
silently produce a half-patched module.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "build" / "src"

PATCHES = [
    # /proc/self/maps on this body is larger than 128 KiB; a truncated map made
    # viewUnified2/libmpr look unloaded.  (Same fix as old port V1.40.)
    ("core/a7r3_sys.c",
     "static char g_maps_buf[131072];",
     "static char g_maps_buf[524288];   /* A7R3A: 128 KiB truncates /proc/self/maps */"),

    # The A7R3 GetDispType GOT slot is bound to ~WrapperSettingUtil on A7R3A
    # and the corresponding .text address is mid-function.  Never dereference
    # or hook either; group-type updates fall back to the normal callback path.
    ("modules/a7r3_pb_focus.c",
     "    volatile unsigned long *disp_type_slot = (volatile unsigned long *)(vu2_base + VU2_GET_DISP_TYPE_GOT);",
     "    volatile unsigned long *disp_type_slot = (volatile unsigned long *)0; /* A7R3A: poisoned slot */"),
    ("modules/a7r3_pb_focus.c",
     "        !a7r3_pm_writable((const void *)ev_slot, 4u)    ||\n"
     "        !a7r3_pm_writable((const void *)act_slot, 4u)   ||\n"
     "        !a7r3_pm_writable((const void *)disp_type_slot, 4u)) {",
     "        !a7r3_pm_writable((const void *)ev_slot, 4u)    ||\n"
     "        !a7r3_pm_writable((const void *)act_slot, 4u)) {"),
    ("modules/a7r3_pb_focus.c",
     "    g_orig_get_disp_type_got = *disp_type_slot;",
     "    g_orig_get_disp_type_got = 0ul; /* A7R3A: poisoned slot, never read */"),
    ("modules/a7r3_pb_focus.c",
     "    g_real_get_disp_type = (get_disp_type_fn)(vu2_base + VU2_GET_DISP_TYPE_REAL);",
     "    {\n"
     "        unsigned long disp_off = VU2_GET_DISP_TYPE_REAL;\n"
     "        g_real_get_disp_type = disp_off\n"
     "            ? (get_disp_type_fn)(uintptr_t)(vu2_base + disp_off)\n"
     "            : (get_disp_type_fn)0;\n"
     "    }"),
    ("modules/a7r3_pb_focus.c",
     "    if (self != NULL && a7r3_pm_readable((const char *)self + 0x118, 4u))\n"
     "        g_pb_disp_mode = *(const int *)((const char *)self + 0x118);\n"
     "    a7r3_dsb();\n}",
     "    if (self != NULL && a7r3_pm_readable((const char *)self + 0x118, 4u))\n"
     "        g_pb_disp_mode = *(const int *)((const char *)self + 0x118);\n"
     "    a7r3_pb_wave_note_group_type(g_pb_group_type);\n"
     "    a7r3_dsb();\n}"),
    ("modules/a7r3_pb_focus.c",
     "    *disp_type_slot = (unsigned long)(uintptr_t)&pb_get_disp_type_hook;",
     "    /* A7R3A: GetDispType slot binds ~WrapperSettingUtil; hook skipped. */"),
    ("modules/a7r3_pb_focus.c",
     "    g_get_disp_type_got = disp_type_slot;",
     "    g_get_disp_type_got = NULL;"),

    # Runtime-resolved focus/capture entry points must all resolve; otherwise
    # base+0 would look like a valid pointer and the worker could jump into the
    # ELF header.  Fail the install instead.
    ("modules/a7r3_focus_bracket.c",
     "    g_wph_focus_drive = (fb_wph_focus_fn)(uintptr_t)(vu2_base + VU2_WPH_FOCUS_DRIVE);",
     "    if (!VU2_WPH_FOCUS_DRIVE || !VU2_GET_FOCUS_MODE ||\n"
     "        !VU2_SET_FOCUS_MODE || !VU2_GET_FOCUS_DIST ||\n"
     "        !VU2_CAPTURE_STATUS || !VU2_START_CAP_UMREM ||\n"
     "        !VU2_STOP_STILL_CAP) {\n"
     "        a7r3_log_str(\"SDK_FB_RT_MISS\\n\");\n"
     "        return -2;\n"
     "    }\n\n"
     "    g_wph_focus_drive = (fb_wph_focus_fn)(uintptr_t)(vu2_base + VU2_WPH_FOCUS_DRIVE);"),

    # Rear-LCD 60fps resolves its FPS setter at runtime.  If the symbol is
    # absent, base+0 would point at the ELF header; make readiness fail closed.
    ("modules/a7r3_rear_lcd60.c",
     "    if (!vu2_base || !obj_base) {\n        a7r3_log_hex(\"SDK_RLCD60_READY=\", 0UL);",
     "    if (!vu2_base || !obj_base || !VU2_SET_EE_FPS_NOADP) {\n"
     "        a7r3_log_hex(\"SDK_RLCD60_READY=\", 0UL);"),

    # All video rows are now backed by verified R3A kernel sites (HEVC cfg,
    # CCH, NR) and the R3A libmpr vtables.  Readiness still comes from the
    # kernel module.
    ("modules/a7r3_native_tab7.c",
     "    if ((proc_id >= PROC_ID_EXT_VID_ENABLE && proc_id <= PROC_ID_EXT_VID_CODEC) ||\n"
     "        proc_id == PROC_ID_EXT_VID_CHROMA)\n"
     "        return a7r3_video_mod_is_ready() ? 0 : 1;",
     "    /* A7R3A: all video rows are backed by verified kernel sites. */\n"
     "    if ((proc_id >= PROC_ID_EXT_VID_ENABLE && proc_id <= PROC_ID_EXT_VID_MAX_TIER) ||\n"
     "        proc_id == PROC_ID_EXT_VID_CHROMA || proc_id == PROC_ID_EXT_VID_CODEC)\n"
     "        return a7r3_video_mod_is_ready() ? 0 : 1;"),

    # R3A fw1.00 libmpr.so: the M4MainRec/M4Rec vtables are at 0xb2e050 /
    # 0xb2e1a0; the five xavcIfo_CommonRec methods are at the R3A offsets
    # below (the old R3 v3.10 offsets were 0xb3fbb8/0xb3fd08 and 0x8fc519...).
    ("modules/a7r3_hevc_mux.c",
     "/* Verified A7R3 v3.10 libmpr.so offsets (M4MainRec & M4Rec share 4KB page 0xb3f000) */\n"
     "#define VT_M4MAIN_OFF       0x00b3fbb8UL /* _ZTV17xavcIfo_M4MainRec + 8 */\n"
     "#define VT_M4REC_OFF        0x00b3fd08UL /* _ZTV13xavcIfo_M4Rec + 8 */\n"
     "\n"
     "#define FN_SETATTR3_OFF     0x008fc519UL /* xavcIfo_CommonRec::SetRecAttribute (+0x08) */\n"
     "#define FN_SETATTR2_OFF     0x008fc4b9UL /* xavcIfo_CommonRec::SetRecAttribute (+0x0c) */\n"
     "#define FN_ADDVPS_OFF       0x008fbfb5UL /* AddVideoParamSet (+0x34) */\n"
     "#define FN_ADDSPS_OFF       0x008fbf29UL /* AddSeqParamSet (+0x38) */\n"
     "#define FN_ADDPPS_OFF       0x008fbe9dUL /* AddPicParamSet (+0x3c) */\n",
     "/* A7R3A fw1.00 libmpr.so offsets (M4MainRec & M4Rec share 4KB page 0xb2e000) */\n"
     "#define VT_M4MAIN_OFF       0x00b2e050UL /* _ZTV17xavcIfo_M4MainRec + 8 */\n"
     "#define VT_M4REC_OFF        0x00b2e1a0UL /* _ZTV13xavcIfo_M4Rec + 8 */\n"
     "\n"
     "#define FN_SETATTR3_OFF     0x008ed081UL /* xavcIfo_CommonRec::SetRecAttribute (+0x08) */\n"
     "#define FN_SETATTR2_OFF     0x008ed021UL /* xavcIfo_CommonRec::SetRecAttribute (+0x0c) */\n"
     "#define FN_ADDVPS_OFF       0x008ecb1dUL /* AddVideoParamSet (+0x34) */\n"
     "#define FN_ADDSPS_OFF       0x008eca91UL /* AddSeqParamSet (+0x38) */\n"
     "#define FN_ADDPPS_OFF       0x008eca05UL /* AddPicParamSet (+0x3c) */\n"),

    # The R3A popup object's +0x6300 byte is not the max-visible count (the
    # V1.80 port explicitly used 6 there).  Reading it blindly was an
    # unresolved R3 macro in the V2 touch module and could fault in popup
    # hit-testing after the touch hooks finally install.
    ("modules/a7r3_menu_touch.c",
     "    max_vis = (int)*(const uint8_t *)(popup + VU2_POPUP_MAX_VIS_REL);",
     "    max_vis = 6; /* A7R3A: +0x6300 is not a max-visible count (V1.80 port used 6) */"),

    # PrFILE2 fsfirst/fsnext keeps its continuation state inside the find-info
    # buffer.  The full A7R3A find state is 2112 bytes (the shutter-sfx scanner
    # already uses that size).  With the upstream v3.2 128-byte buffer, fsnext
    # can only enumerate the first *.bin in LUT\ / ZVC\, so only one SD LUT
    # pack is discovered.  V1.80 fixed this regression; carry it forward.
    ("modules/a7r3_lut.c",
     "static uint8_t g_find_info[128] __attribute__((aligned(16)));",
     "/* A7R3A: PrFILE2 fsnext needs the full 2112-byte find state; 128 bytes\n"
     " * truncates directory enumeration to the first SD LUT pack (V1.80 fix). */\n"
     "static uint8_t g_find_info[2112] __attribute__((aligned(16)));"),

    # V1.80 forced the FSYS PrFILE2 branch for every filesystem (fs_type=0).
    # The user's exFAT card was proven to enumerate all six LUT packs through
    # that path.  Upstream v3.2 instead routes fs_type==0x10 to the direct
    # TNTFS branch, which on this camera only returns the first directory
    # entry.  Keep the proven PrFILE2 path so exFAT exposes every pack.
    ("modules/a7r3_lut.c",
     "    *out_fs_type = *((const uint8_t *)drv + 0x920);\n",
     "    /* A7R3A: V1.80 proved the PrFILE2 scanner enumerates all LUT packs\n"
     "     * on exFAT when given the 2112-byte find state.  The direct TNTFS\n"
     "     * branch in upstream v3.2 only returns one entry here; force the\n"
     "     * proven FSYS PrFILE2 path for every removable card. */\n"
     "    *out_fs_type = 0u;\n"),

    # V2.03: the native "切换 LUT 包" selector is populated while the add-on
    # initializes.  With the upstream startup path (RAM-only load, no SD scan)
    # its first open can expose only the trailing refresh slot; the user had
    # to drive a manual rescan before packages appeared.  Run the same proven
    # SD scan once at init so every card's packs are already in g_packs before
    # that selector is built.  The manual refresh action remains available.
    ("modules/a7r3_lut.c",
     "    if (g_kmod_ready) {\n"
     "        try_load_bundle_internal(0);\n"
     "        push_live_apply();\n"
     "    }\n",
     "    if (g_kmod_ready) {\n"
     "        try_load_bundle_internal(0);\n"
     "        push_live_apply();\n"
     "        /* V2.03: scan SD at add-on init so the native LUT pack selector\n"
     "         * contains every pack on first open; manual rescan still works. */\n"
     "        (void)try_load_bundle_internal(1);\n"
     "    }\n"),

    # V2.10 follow-up: the native "切换 LUT 包" selector listed every real
    # pack and then one extra, empty-value "刷新LUT包" sentinel at index
    # pack_count. The LUT page already owns a separate "刷新SD卡LUT包" row
    # (PROC_ID_EXT_LUT_RESCAN), so keep the pack selector to actual packs only.
    # The low-level out-of-range fallback remains harmless, but is no longer
    # exposed as a selectable option by the menu.
    ("modules/a7r3_native_tab7.c",
     "        int vis = cnt + 1; /* extra trailing slot = 刷新LUT包 */",
     "        int vis = cnt; /* A7R3A: real packs only; refresh has its own row */"),

    # V2.10 follow-up 2: when no look is loaded, a7r3_lut_count()==1 and the
    # old (cnt < 2) ? 2 : cnt expression exposes index 1 as the synthetic
    # "未找到LUT(点此重扫)" option. The LUT page already has a dedicated refresh
    # row, so keep the list to real entries (index 0 = "关闭", then the looks).
    ("modules/a7r3_native_tab7.c",
     "    if (proc_id == PROC_ID_EXT_LUT_SELECT) {\n"
     "        int cnt = a7r3_lut_count();\n"
     "        int vis = (cnt < 2) ? 2 : cnt;\n"
     "        return (val >= 0 && val < vis) ? 0 : 1;\n"
     "    }\n",
     "    if (proc_id == PROC_ID_EXT_LUT_SELECT) {\n"
     "        int vis = a7r3_lut_count(); /* A7R3A: no synthetic not-found option */\n"
     "        return (val >= 0 && val < vis) ? 0 : 1;\n"
     "    }\n"),

    # V2.10 follow-up 3: V1.80 dynamically refreshed the LUT option-list counts
    # on popup open (NODE_LUT_PACK->count / NODE_LUT_SEL->count).  The v3.3
    # port kept only the is_disable_val hook and left the node counts at their
    # initial values.  After switching LUT pack, the look list therefore kept
    # the old length (showing "未找到LUT" slots; selecting one of those old
    # slots triggered a rescan that reset the pack).  Restore the V1.80 count
    # sync before the native popup opens.
    ("modules/a7r3_native_tab7.c",
     "    if (node == NODE_LUT_SEL && a7r3_lut_count() <= 1) {\n"
     "        int cnt = a7r3_lut_rescan_sd_sync();\n"
     "        format_lut_scan_strings(cnt);\n"
     "    }\n",
     "    if (node == NODE_LUT_PACK) {\n"
     "        int n = a7r3_lut_pack_count();\n"
     "        if (NODE_LUT_PACK->count != n)\n"
     "            NODE_LUT_PACK->count = n;\n"
     "    }\n"
     "    if (node == NODE_LUT_SEL) {\n"
     "        if (a7r3_lut_count() <= 1) {\n"
     "            int cnt = a7r3_lut_rescan_sd_sync();\n"
     "            format_lut_scan_strings(cnt);\n"
     "        }\n"
     "        if (NODE_LUT_SEL->count != a7r3_lut_count())\n"
     "            NODE_LUT_SEL->count = a7r3_lut_count();\n"
     "    }\n"),

    # v3.3 moves the live audio meter on every UI update through a viewUnified2
    # vtable slot.  On A7R3A the ACT_AudioLevelMeter vtable is identifiable via
    # its RTTI (0x8b2a90 header, typeinfo 0x8b2a80) and slot 80 must still hold
    # the original thunk at 0x4a2f21 before we replace it.  Fail closed if a
    # future library no longer matches instead of overwriting another method.
    ("modules/a7r3_audio_pos.c",
     "    g_slot = (volatile unsigned long *)(vu2_base + VU2_ACT_AUDIO_SLOT80);\n"
     "    if (!a7r3_pm_writable((const void *)g_slot, 4u)) {\n"
     "        g_slot = NULL;\n"
     "        a7r3_log_str(\"SDK_AUDIOPOS=VT_RO\\n\");\n"
     "        return -2;\n"
     "    }\n",
     "    g_slot = (volatile unsigned long *)(vu2_base + VU2_ACT_AUDIO_SLOT80);\n"
     "    if (!a7r3_pm_writable((const void *)g_slot, 4u)) {\n"
     "        g_slot = NULL;\n"
     "        a7r3_log_str(\"SDK_AUDIOPOS=VT_RO\\n\");\n"
     "        return -2;\n"
     "    }\n"
     "    if (*g_slot != (vu2_base + 0x004A2F21UL)) {\n"
     "        a7r3_log_hex(\"SDK_AUDIOPOS=TARGET_MISMATCH=\", *g_slot);\n"
     "        g_slot = NULL;\n"
     "        return -3;\n"
     "    }\n"),

    # v3.3 retries the DISP histogram-X patch forever until
    # master_camera.uxc matches.  On A7R3A the resource layout is different
    # (SDK_HIST_SHIFT never appears), so the worker re-read and re-parsed
    # /proc/self/maps every 500 ms indefinitely while the UI thread contends
    # for the same maps lock.  Keep the initial install attempt and a short
    # retry window for late mapping, then stop; the state tracking for the
    # overlay bars does not depend on this patch.
    ("modules/a7r3_disp_state.c",
     "static unsigned long g_mc_base;\n"
     "static int g_mc_patched;\n"
     "static unsigned g_last_try_ms;\n",
     "static unsigned long g_mc_base;\n"
     "static int g_mc_patched;\n"
     "static unsigned g_last_try_ms;\n"
     "static unsigned g_hist_tries;\n"),
    ("modules/a7r3_disp_state.c",
     "    g_last_try_ms = 0u;\n"
     "    try_patch_hist_x();\n"
     "    a7r3_log_str(\"SDK_DISPSTATE_OK\\n\");\n",
     "    g_last_try_ms = 0u;\n"
     "    g_hist_tries = 0u;\n"
     "    try_patch_hist_x();\n"
     "    a7r3_log_str(\"SDK_DISPSTATE_OK\\n\");\n"),
    ("modules/a7r3_disp_state.c",
     "    if (g_mc_patched)\n"
     "        return;\n"
     "    now = a7r3_now_ms();\n"
     "    if ((unsigned)(now - g_last_try_ms) < 500u)\n"
     "        return;\n"
     "    g_last_try_ms = now;\n"
     "    a7r3_maps_reload();\n"
     "    try_patch_hist_x();\n",
     "    if (g_mc_patched || g_hist_tries >= 4u)\n"
     "        return;\n"
     "    now = a7r3_now_ms();\n"
     "    if ((unsigned)(now - g_last_try_ms) < 500u)\n"
     "        return;\n"
     "    g_last_try_ms = now;\n"
     "    g_hist_tries++;\n"
     "    a7r3_maps_reload();\n"
     "    try_patch_hist_x();\n"
     "    if (!g_mc_patched && g_hist_tries == 4u)\n"
     "        a7r3_log_str(\"SDK_HIST_NO_MATCH\\n\");\n"),

    # v3.3 added a VDF pre-flip overlay painter.  The A7R3A port keeps the
    # proven V2.03 generic-overlay path (ov_pre_ioctl + ov_tick(1)); that
    # path also writes all three surfaces for the non-fast A7R3A overlays.
    # VDF pre-flip still handles ghost/panel/toast; only the generic scope
    # overlay is routed back to the present hook.
    ("core/a7r3_fb.c",
     "                if (ghost_pending())\n"
     "                    ghost_pre_flip(surf);\n"
     "                if (ov_pending())\n"
     "                    ov_pre_flip(surf);\n"
     "                if (panel_has_work())\n",
     "                if (ghost_pending())\n"
     "                    ghost_pre_flip(surf);\n"
     "                if (panel_has_work())\n"),
    ("core/a7r3_fb.c",
     "    if (!vdf_hot && req == 0xc0048211UL && ov_pending())\n"
     "        ov_pre_ioctl(req);\n",
     "    if (req == 0xc0048211UL && ov_pending())\n"
     "        ov_pre_ioctl(req);\n"),
    ("core/a7r3_fb.c",
     "    rc = g_orig_ioctl(fd, req, arg);\n"
     "    if (vdf_hot)\n"
     "        return rc;\n",
     "    rc = g_orig_ioctl(fd, req, arg);\n"
     "    if (vdf_hot) {\n"
     "        if ((req == 0xc0048211UL || req == 0xc0048212UL) && ov_pending()) {\n"
     "            g_ov_last_ioctl_ms = now;\n"
     "            ov_tick(1);\n"
     "        }\n"
     "        return rc;\n"
     "    }\n"),
    ("core/a7r3_fb.c",
     "        if (ov_pending()) {\n"
     "            g_ov_last_ioctl_ms = now;\n"
     "            ov_fallback_post_blit();\n"
     "        }\n"
     "    }\n"
     "    return rc;\n",
     "        if (ov_pending()) {\n"
     "            g_ov_last_ioctl_ms = now;\n"
     "            ov_tick(1);\n"
     "        }\n"
     "    }\n"
     "    if (req == 0xc0048212UL && ov_pending()) {\n"
     "        g_ov_last_ioctl_ms = now;\n"
     "        ov_tick(1);\n"
     "    }\n"
     "    return rc;\n"),
]

# Old A7R3A build never resolved the ObjSystemSound PM slots (they are local
# symbols absent from .dynsym).  Force them to zero so the installer's
# readability/resolution check always fails closed and drains no bogus slot.
SYSSND_ZERO = [
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_STOP_SLOT", "0x011e0ba0UL"),
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_STOP_REAL", "0x0029283dUL"),
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_RESUME_SLOT", "0x011e0bc0UL"),
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_RESUME_REAL", "0x00292721UL"),
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_SUSPEND_SLOT", "0x011e0bc4UL"),
    ("modules/a7r3_shutter_sfx.c", "LIBOBJ_SYSSND_SUSPEND_REAL", "0x00292571UL"),
]

STRICT = []


def apply_one(rel: str, old: str, new: str) -> None:
    p = SRC / rel
    text = p.read_text(encoding="utf-8")
    n = text.count(old)
    if n != 1:
        raise SystemExit(f"patch anchor count {n} != 1 in {rel}: {old[:80]!r}")
    p.write_text(text.replace(old, new), encoding="utf-8")
    print(f"  patched {rel}: {old.splitlines()[0][:70]}")


def main() -> int:
    for rel, old, new in PATCHES:
        apply_one(rel, old, new)
    for rel, key, oldval in SYSSND_ZERO:
        p = SRC / rel
        text = p.read_text(encoding="utf-8")
        lines = text.splitlines(keepends=True)
        out = []
        for line in lines:
            if line.lstrip().startswith(f"#define {key}"):
                if oldval not in line:
                    raise SystemExit(f"unexpected value for {key} in {rel}: {line!r}")
                line = f"#define {key:<28} 0x00000000UL  /* A7R3A: local symbol, keep PM hook disabled */\n"
            out.append(line)
        p.write_text("".join(out), encoding="utf-8")
        print(f"  zeroed {key} in {rel}")
    print("port patches applied")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
