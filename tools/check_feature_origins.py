"""Check the feature ledger against named Tab 7 nodes, without a camera or build."""
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def check(menu, guide):
    props = re.findall(r"zero_node\(\s*&g_\w+_nodes\[[^\]]+\][^;]*?&g_(\w+)_props\s*\);", menu)
    expected = {name for name in props if not name.startswith("opt_")}
    if not expected or "page1" not in expected:
        raise ValueError("Tab 7 node format not recognized")
    declared = Counter()
    active = False
    for line in guide.splitlines():
        if not line.startswith("|"):
            active = False
            continue
        cols = [col.strip() for col in line.strip("|").split("|")]
        if cols[-1] == "菜单标识":
            active = True
        elif active and not line.startswith("|---"):
            if len(cols) != 5 or not all(cols) or "—" in cols[:3]:
                raise ValueError(f"missing attribution in {line}")
            if cols[-1] != "—":
                declared.update(cols[-1].split())
    missing = expected - declared.keys()
    stale = declared.keys() - expected
    dup = {name for name, count in declared.items() if count > 1}
    if missing or stale or dup:
        raise ValueError(f"missing={sorted(missing)} stale={sorted(stale)} duplicate={sorted(dup)}")
    return len(expected)


if __name__ == "__main__":
    total = check((ROOT / "vendor/upstream-src/modules/a7r3_native_tab7.c").read_text(encoding="utf8"),
                  (ROOT / "docs/FEATURE-ORIGINS.md").read_text(encoding="utf8"))
    print(f"OK: {total} named Tab 7 nodes have feature records")
