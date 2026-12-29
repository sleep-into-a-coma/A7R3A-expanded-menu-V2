#!/usr/bin/env python3
"""Regression guard for the restored A7R3A LIRO ("插灯曝光模拟") feature.

Checks the R3A-mapped LIRO constants and the safe menu-off restore path:
  * the OFF toggle only records a deferred restore request;
  * the LIRO tick waits for the settings menu to close and live view to
    settle before issuing any restore command;
  * the bounded retry logs and final binary markers are present.

The historical converter table and mode-8 command path remain unchanged.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "build" / "src" / "modules" / "a7r3_liro.c"
TAB7 = ROOT / "build" / "src" / "modules" / "a7r3_native_tab7.c"

EXPECTED_CONSTANTS = {
    "LIRO_STROBE_ORIG": "0x00A7B65D",
    "LIRO_LVD_ORIG": "0x00A7B3FD",
    "LIRO_NOTIFY_OFF": "0x00A4E918",
    "LIRO_RET_DISPATCH": "0x00A913C9",
    "LIRO_VU2_CAP_ST": "0x003CE801",
    "LIRO_OBJIF_FN": "0x0034D840",
    "LIRO_SEND_OFF": "0x00AD22E4",
    "LIRO_RESTORE_SETTLE_MS": "300u",
}
SOURCE_MARKERS = (
    "g_restore_pending",
    "liro_cmd_restore_step",
    "static int liro_key_cb(unsigned code, unsigned status)",
    "g_s1_down = down;",
    "g_s2_down = down;",
    "LIRO_RESTORE_TRIES",
    "LIRO_RESTORE_SETTLE_MS",
    "a7r3_menu_touch_menu_open()",
    "a7r3_pb_focus_is_liveview()",
    'LIRO_RESTORE_DEFER\\n',
    'LIRO_RESTORE_WAIT_MENU\\n',
    'LIRO_RESTORE_WAIT_LIVE\\n',
    'LIRO_RESTORE_SETTLE\\n',
    'LIRO_RESTORE_TRY=',
    'LIRO_RESTORE_DONE=',
    'LIRO_RESTORE_GIVEUP=',
)
FORBIDDEN_SOURCE = (
    "LIRO_PRB_",
    "liro_prb_",
    "g_prb_",
    "PRB_C1_",
    "PRB_VU2",
    "Shot Result Preview memory probe",
    "a7r3_liro_menu_commit",
)
BINARY_MARKERS = (
    b"LIRO_MENU_MODE",
    b"LIRO_HOOKED=",
    b"LIRO_MODE=",
    b"LIRO_RESTORE_DEFER",
    b"LIRO_RESTORE_WAIT_MENU",
    b"LIRO_RESTORE_WAIT_LIVE",
    b"LIRO_RESTORE_SETTLE",
    b"LIRO_RESTORE_TRY=",
    b"LIRO_RESTORE_DONE=",
    b"LIRO_RESTORE_GIVEUP=",
)


def fail(message: str) -> None:
    print("[FAIL] liro build: " + message, file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    if len(sys.argv) != 2:
        fail("usage: check_liro_fix.py <addon_lut.so>")
    binary = Path(sys.argv[1])
    if not binary.is_file() or not SRC.is_file() or not TAB7.is_file():
        fail("binary or generated LIRO source missing")
    text = SRC.read_text(encoding="utf-8")
    for name, expected in EXPECTED_CONSTANTS.items():
        if "#define " + name not in text:
            fail("missing generated constant " + name)
        line = next((ln for ln in text.splitlines()
                     if ln.lstrip().startswith("#define " + name + " ")), "")
        if expected.lower() not in line.lower():
            fail("%s is not the verified A7R3A value %s" % (name, expected))
    for marker in SOURCE_MARKERS:
        if marker not in text:
            fail("generated source lacks " + marker)
    if "liro_cmd_restore_step(now);" not in text:
        fail("menu-off retry is not called from the LIRO tick")
    if "liro_cmd_restore_step(a7r3_now_ms());" in text:
        fail("menu-off restore is still issued synchronously from the menu callback")
    start = text.find("void a7r3_liro_menu_set_enabled(int on)")
    end = text.find("static void liro_gate_step", start)
    if start < 0 or end < 0:
        fail("cannot locate the menu setter / gate step boundary")
    setter = text[start:end]
    if "a7r3_now_ms()" in setter or "liro_cmd_strobe(" in setter:
        fail("menu toggle still sends a camera command synchronously")
    if "a7r3_liro_menu_commit" in text:
        fail("new-preview-route commit hook leaked into the restored LIRO source")
    for marker in FORBIDDEN_SOURCE:
        if marker in text:
            fail("release source still contains debug/probe code: " + marker)
    tab7 = TAB7.read_text(encoding="utf-8")
    if "a7r3_liro_menu_commit" in tab7:
        fail("Tab7 still calls the experimental preview-route commit hook")

    data = binary.read_bytes()
    for marker in BINARY_MARKERS:
        if marker not in data:
            fail("compiled addon lacks marker " + marker.decode("ascii"))
    for marker in (b"PRB_C1_DOWN", b"PRB_C1_UP", b"PRB_VU2P_F",
                   b"PRB_OBJP_F", b"SHOT_PREVIEW_ROUTE="):
        if marker in data:
            fail("compiled addon still contains debug marker " + marker.decode("ascii"))
    print("[OK] LIRO R3A constants, menu/live-view deferred OFF restore and runtime markers present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
