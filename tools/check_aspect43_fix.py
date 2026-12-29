#!/usr/bin/env python3
"""Regression guard for issue #1 / upstream e6e04c8 (aspect43 JPEG space bug).

The A7R3A build used to shadow the upstream module with a stale copy in
local/modules/a7r3_aspect43.c, so a plain source rebase appeared to contain
the fix while the produced .so still had the old cache-invalidation code.
This check runs after compile and inspects both the generated source and the
final binary for the new cache-rebuild/revert paths and the resolved A7R3A
offsets.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "build" / "src" / "modules" / "a7r3_aspect43.c"

EXPECTED_CONSTANTS = {
    "LIBBIZFW_CANVAS_CREATE_REAL": "0x00033511",
    "LIBBIZFW_CANVAS_RESET_REAL": "0x00033811",
    "LIBMPRCTRL_STILLMGR_PTR": "0x00045A88",
    "LIBMPRCTRL_STILLDATA_GUARD": "0x00045C68",
    "LIBMPRCTRL_GET_BK_SIZE_REAL": "0x0001B0F1",
    "LIBMPRCTRL_CREATE_DATA_REAL": "0x0001C16D",
    "LIBMPRCTRL_ZDA_PV_GOT": "0x0004348C",
    "VU2_NEW_PLT": "0x00153A9C",
    "VU2_PRMLONG_CTOR_REAL": "0x0015CA35",
    "VU2_PS_ADD_PLT": "0x00157AF0",
    "VU2_REQ_EXEC_PLT": "0x00155DEC",
    "VU2_MODEL_STILL_STR": "0x0062C8AE",
}
BINARY_MARKERS = (
    b"SDK_ASPECT43_CANVAS=",
    b"SDK_ASPECT43_STILLMGR=",
    b"SDK_ASPECT43_REVERT=",
    b"SDK_ASPECT43_CUR_ASP=",
    b"SDK_ASPECT43_NOOP=",
)


def fail(message: str) -> None:
    print("[FAIL] aspect43 fix: " + message, file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    if len(sys.argv) != 2:
        fail("usage: check_aspect43_fix.py <addon_lut.so>")
    binary = Path(sys.argv[1])
    if not binary.is_file() or not SRC.is_file():
        fail("binary or generated source missing")
    text = SRC.read_text(encoding="utf-8")
    for function in ("refresh_canvas_size_table", "refresh_mprctrl_still_mgr",
                     "revert_aspect_to_3_2"):
        if function + "(" not in text:
            fail("generated source lacks %s()" % function)
    if "invalidate_canvas_size_cache(" in text:
        fail("generated source still contains stale invalidate-only path")
    if "if (g_aspect43_enabled == want)" not in text:
        fail("generated source lacks the aspect43 already-in-state no-op guard")
    if 'SDK_ASPECT43_NOOP=' not in text:
        fail("generated source lacks the aspect43 no-op log marker")
    for name, expected in EXPECTED_CONSTANTS.items():
        if "#define " + name not in text:
            fail("missing generated constant " + name)
        line = next((ln for ln in text.splitlines() if ln.lstrip().startswith("#define " + name + " ")), "")
        if expected.lower() not in line.lower():
            fail("%s is not the A7R3A value %s" % (name, expected))
    data = binary.read_bytes()
    for marker in BINARY_MARKERS:
        if marker not in data:
            fail("compiled addon lacks marker " + marker.decode("ascii"))
    print("[OK] aspect43 fix markers + A7R3A cache/revert offsets present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
