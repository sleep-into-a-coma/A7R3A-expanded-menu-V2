"""Rebase the latest upstream A7R3 v3.10 source tree onto A7R3A fw1.00.

Every offset the upstream code owns is a `#define NAME 0x...` line.  This
script rebuilds `build/src` by rewriting those values from:

  * offsets_r3a.json   verified A7R3A ELF/relocation resolutions (old port)
  * carry_map.json     values already proven by the old A7R3A port / research
  * rt_map.json        addresses resolved at runtime from the camera's own
                       A7R3A ELF files (exported symbol / GOT slot by name)
  * unchanged libs     CautionConfig / libBizFw / libInfraFsys / media were
                       proven bit-identical; their v3.10 values are kept.

A key not listed in any table is left untouched and reported for audit.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
BASE = ROOT / "vendor" / "upstream-src"
OUT = ROOT / "build" / "src"

DEFINE = re.compile(r"^(\s*#define\s+)([A-Z0-9_]+)(\s+)(0x[0-9A-Fa-f]+)(UL|u|)\b(.*)$")
NON_ADDR_HINTS = ("F32_", "MASK", "BACKUP", "BEEP", "QID_", "RES_ID", "RES_ST_",
                  "HIST_X_OFF", "AI_MSG_NOSIGNAL", "SONY_", "KEY_",
                  "FD_", "FLAG", "SIZE", "COUNT", "LEN", "MAGIC", "SANITY", "PROC_ID",
                  "STR_SYN", "STR_ID", "WID_", "PARAM_ID", "PARAMID_", "BKID_", "BK4_",
                  "BKP_ID", "ISS_", "ADF_", "APP_", "ICON_", "GLOM", "BCMDHD", "WIFI5G_",
                   "VID_", "MPR_CAT", "VPH_", "MAP_", "MV_", "LV_", "PB_", "F32", "LUT_",
                   "EXP_MODE", "SHUTTER_", "QID", "TRANSITION_", "MAX_SS",
                   "FTP_SIOC")

UNCHANGED_PREFIX = ("CC_", "FSYS_", "MC_", "BIZ_", "LIBBIZFW_")

TAG_FILE = {
    "libObj.so": "libObj.so", "vu2": "viewUnified2.so", "vu4": "viewUnified4.so",
    "vu7": "viewUnified7.so", "libmpr.so": "libmpr.so", "libBizFw.so": "libBizFw.so",
    "libInfraFsys.so": "libInfraFsys.so", "media": "libInfraMediaCommon.so",
    "cc": "CautionConfig.so", "bkp": "libbackup.so", "wlr": "libWlanResource.so",
    "ns": "libNetService.so", "nfc": "libInfraNfc.so", "osal": "libosal_uipc.so",
}


def is_addr_key(k: str, v: int) -> bool:
    if v < 0x1000 or v > 0x08000000:
        return False
    if k in ("LIBOBJ_SET_KEY_REPEAT", "VU2_GOT_SET_KEY_REPEAT"):
        return True
    return not any(h in k for h in NON_ADDR_HINTS)


def main() -> int:
    table_rows = json.loads((HERE / "offsets_r3a.json").read_text(encoding="utf-8"))
    table = {}
    for r in table_rows:
        if r.get("resolved") and r.get("verdict") in ("PASS", "FIX", "STRUCT_OK", "BYTES_OK"):
            table[r["k"]] = r
        elif r.get("verdict") == "REJECT":
            table[r["k"]] = r
    carry = json.loads((HERE / "carry_map.json").read_text(encoding="utf-8"))
    rt = json.loads((HERE / "rt_map.json").read_text(encoding="utf-8"))

    stats = {"VERIFIED": 0, "CARRIED": 0, "RT": 0, "UNCHANGED": 0, "TODO": 0}
    todo: list[tuple[str, int, Path]] = []
    used_unresolved: set[str] = set()

    files = sorted(list(BASE.rglob("*.c")) + list(BASE.rglob("*.h")))
    for f in files:
        rel = f.relative_to(BASE)
        text = f.read_text(encoding="utf-8", errors="replace").splitlines(keepends=True)
        out = []
        for line in text:
            m = DEFINE.match(line)
            if not m:
                out.append(line)
                continue
            key, val = m.group(2), int(m.group(4), 16)
            if key in table:
                r = table[key]
                if r.get("verdict") == "REJECT" or not r.get("resolved"):
                    new = 0
                    tag = "REJECT"
                else:
                    new = int(r["resolved"])
                    tag = r.get("verdict", "FIX")
                out.append(f"{m.group(1)}{key}{m.group(3)}0x{new:08X}{m.group(5) or 'UL'}"
                           f"  /* A7R3A {tag}: was 0x{val:08X} */\n")
                stats["VERIFIED"] += 1
            elif key in carry:
                c = carry[key]
                new = int(c["value"])
                out.append(f"{m.group(1)}{key}{m.group(3)}0x{new:08X}{m.group(5) or 'UL'}"
                           f"  /* A7R3A CARRIED ({c.get('source','')}): was 0x{val:08X} */\n")
                stats["CARRIED"] += 1
            elif key in rt:
                e = rt[key]
                if e.get("kind") == "got":
                    fn = "a7r3_rt_got"
                    lib = TAG_FILE.get(e["lib"], e["lib"])
                elif e.get("from_plt"):
                    fn = "a7r3_rt_plt"
                    lib = TAG_FILE.get(e["from_plt"], e["from_plt"])
                else:
                    fn = "a7r3_rt_func"
                    lib = TAG_FILE.get(e["lib"], e["lib"])
                sym = e["sym"].replace("\\", "\\\\").replace('"', '\\"')
                out.append(f"{m.group(1)}{key}{m.group(3)}({fn}(\"{lib}\", \"{sym}\"))"
                           f"  /* A7R3A RT ({e.get('kind')}): was 0x{val:08X} */\n")
                stats["RT"] += 1
            elif not is_addr_key(key, val):
                # Not an address and not in a verified table (backup IDs,
                # resource IDs, key codes, masks ...): leave untouched.
                out.append(line)
                continue
            elif key.startswith(UNCHANGED_PREFIX):
                out.append(line.rstrip("\n") + "  /* A7R3A: library unchanged from v3.10 */\n")
                stats["UNCHANGED"] += 1
            else:
                stats["TODO"] += 1
                todo.append((key, val, rel))
                out.append(line)
        dst = OUT / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text("".join(out), encoding="utf-8", newline="\n")

    # report only keys which are actually referenced in code (not just declared)
    for key, val, rel in todo:
        used = False
        for f in files:
            for line in f.read_text(encoding="utf-8", errors="replace").splitlines():
                if line.lstrip().startswith("#define"):
                    continue
                if re.search(r"\b" + re.escape(key) + r"\b", line):
                    used = True
                    break
            if used:
                break
        if used:
            used_unresolved.add(key)

    report = [f"files: {len(files)}  {stats}",
              f"unresolved-but-used: {len(used_unresolved)}"]
    for key in sorted(used_unresolved):
        report.append("  " + key)
    (ROOT / "build" / "rebase_report.txt").write_text("\n".join(report) + "\n", encoding="utf-8")
    print("\n".join(report[:40]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
