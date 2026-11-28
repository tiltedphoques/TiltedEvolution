"""Protect personal saves around a test round. The game rotates autosaves even when you "only test",
which can delete old .ess files. This script copies; it never overwrites or deletes anything in Saves.

  python scripts/saves_guard.py backup  --to D:\\tmp\\everbound-qa
  python scripts/saves_guard.py verify  --backup D:\\tmp\\everbound-qa\\backup-YYYYmmdd-HHMMSS [--restore-missing]
"""
from __future__ import annotations

import argparse
import shutil
import sys
import time
from pathlib import Path

SAVES = Path.home() / "Documents" / "My Games" / "Skyrim Special Edition"


def backup(dest_root: Path) -> Path:
    dest = dest_root / f"backup-{time.strftime('%Y%m%d-%H%M%S')}"
    dest.mkdir(parents=True)
    for ini in SAVES.glob("*.ini"):
        shutil.copy2(ini, dest / ini.name)
    shutil.copytree(SAVES / "Saves", dest / "Saves", copy_function=shutil.copy2)
    a = sorted((SAVES / "Saves").iterdir())
    b = sorted((dest / "Saves").iterdir())
    ok = len(a) == len(b) and sum(f.stat().st_size for f in a) == sum(f.stat().st_size for f in b)
    print(f"backup {dest}: {len(b)} files, verified={ok}")
    return dest


def verify(bk: Path, restore: bool) -> int:
    live = {f.name: f for f in (SAVES / "Saves").iterdir() if f.is_file()}
    base = {f.name: f for f in (bk / "Saves").iterdir() if f.is_file()}
    missing = [n for n in base if n not in live]
    changed = [n for n in base if n in live and (live[n].stat().st_size != base[n].stat().st_size)]
    new = [n for n in live if n not in base]
    print(f"backup={len(base)} live={len(live)} missing={len(missing)} size_changed={len(changed)} new={len(new)}")
    for n in missing:
        print("  missing:", n)
    for n in changed:
        print("  CHANGED (not touched by this script):", n)
    if restore and missing:
        for n in missing:
            shutil.copy2(base[n], SAVES / "Saves" / n)
        print(f"restored {len(missing)} missing file(s) by copy")
    return 1 if changed else 0


def main() -> int:
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("backup")
    b.add_argument("--to", type=Path, required=True)
    v = sub.add_parser("verify")
    v.add_argument("--backup", type=Path, required=True)
    v.add_argument("--restore-missing", action="store_true")
    a = ap.parse_args()
    if a.cmd == "backup":
        backup(a.to)
        return 0
    return verify(a.backup, a.restore_missing)


if __name__ == "__main__":
    sys.exit(main())
