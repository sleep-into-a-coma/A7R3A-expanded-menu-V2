#!/usr/bin/env python3
"""Generate the Android injector's Git-delivered payload manifest.

Only three camera payloads are advertised: the menu addon, WB FL4 and DMA.
The RAM loader (a7r3_ramload) is deliberately NOT part of this manifest; it
stays pinned in the APK.  The Android app downloads the files listed here from
the fixed V2 repository, checks size + SHA-256 and validates their ARM ELF
types before activating them in app-private storage.
"""
from __future__ import annotations

import argparse
import datetime as _datetime
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "update" / "manifest.json"

PAYLOADS = (
    ("addon", "dist/addon_lut.so"),
    ("kernel", "dist/a7r3_fl4_r3a.ko"),
    ("dma", "prebuilt/a7r3_dma.ko"),
)
MENU_VERSION = "V2.25"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while True:
            block = f.read(1 << 20)
            if not block:
                break
            h.update(block)
    return h.hexdigest()


def git_head() -> str:
    try:
        out = subprocess.check_output(["git", "rev-parse", "--short=7", "HEAD"],
                                      cwd=str(ROOT), text=True, stderr=subprocess.DEVNULL)
        return out.strip()
    except Exception:
        return "unknown"


def build(update_id: str, min_app_version_code: int, commit: str, menu_version: str) -> dict:
    if not re.fullmatch(r"[A-Za-z0-9._-]{3,80}", update_id):
        raise SystemExit("update_id must match [A-Za-z0-9._-]{3,80}")
    if not re.fullmatch(r"[0-9a-fA-F]{7,40}", commit):
        raise SystemExit("payload commit must be 7-40 hex characters")
    if not re.fullmatch(r"[A-Za-z0-9._+-]{1,32}", menu_version):
        raise SystemExit("menu version must match [A-Za-z0-9._+-]{1,32}")
    assets = {}
    for key, rel in PAYLOADS:
        path = ROOT / rel
        if not path.is_file():
            raise SystemExit("missing payload: %s" % rel)
        assets[key] = {
            "path": rel,
            "size": path.stat().st_size,
            "sha256": sha256(path),
        }
    return {
        "schema": 1,
        "update_id": update_id,
        "menu_version": menu_version,
        "payload_commit": commit,
        "min_app_version_code": min_app_version_code,
        "assets": assets,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update-id", default=None,
                        help="stable update id (default: YYYYMMDD-<short commit>)")
    parser.add_argument("--min-app-version-code", type=int, default=16,
                        help="minimum Android versionCode able to use this payload")
    parser.add_argument("--commit", default=None,
                        help="payload source commit recorded in the manifest")
    parser.add_argument("--menu-version", default=MENU_VERSION,
                        help="menu version shown by the Android app")
    parser.add_argument("--check", action="store_true",
                        help="verify update/manifest.json matches the current payloads")
    args = parser.parse_args()

    commit = args.commit or git_head()
    update_id = args.update_id or (_datetime.datetime.now().strftime("%Y%m%d") + "-" + commit)
    manifest = build(update_id, args.min_app_version_code, commit, args.menu_version)
    text = json.dumps(manifest, ensure_ascii=False, indent=2) + "\n"
    if args.check:
        if not OUT.is_file():
            print("MISSING %s" % OUT, file=sys.stderr)
            return 1
        if OUT.read_text(encoding="utf-8") != text:
            print("MISMATCH %s" % OUT, file=sys.stderr)
            return 1
        print("[OK] %s matches current payloads" % OUT.relative_to(ROOT))
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print("wrote %s" % OUT.relative_to(ROOT))
    for key, asset in manifest["assets"].items():
        print("  %-6s %-24s %10d  %s" % (key, asset["path"], asset["size"],
                                          asset["sha256"][:16] + "..."))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
