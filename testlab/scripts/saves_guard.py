"""Copy and verify Skyrim saves and INIs without overwriting the live profile."""

from __future__ import annotations

import argparse
import hashlib
import shutil
import time
from pathlib import Path

SAVES = Path.home() / "Documents" / "My Games" / "Skyrim Special Edition"


def profile_files(root: Path) -> dict[Path, tuple[int, str]]:
    saves = root / "Saves"
    if not saves.is_dir():
        raise FileNotFoundError(f"No Saves directory under {root}")

    paths = list(root.glob("*.ini")) + list(saves.rglob("*"))
    result = {}
    for path in paths:
        if not path.is_file():
            continue
        digest = hashlib.sha256()
        with path.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(block)
        result[path.relative_to(root)] = (path.stat().st_size, digest.hexdigest())
    return result


def compare(live: Path, copied: Path) -> tuple[set[Path], set[Path], set[Path]]:
    current = profile_files(live)
    expected = profile_files(copied)
    missing = expected.keys() - current.keys()
    changed = {name for name in expected.keys() & current.keys() if expected[name] != current[name]}
    extra = current.keys() - expected.keys()
    print(f"backup={len(expected)} live={len(current)} missing={len(missing)} "
          f"content_changed={len(changed)} new={len(extra)}")
    return missing, changed, extra


def backup(dest_root: Path, live: Path = SAVES) -> Path:
    if dest_root.resolve().is_relative_to(live.resolve()):
        raise ValueError("Backup destination must be outside the live Skyrim profile.")
    dest_root.mkdir(parents=True, exist_ok=True)
    dest = dest_root / f"backup-{time.strftime('%Y%m%d-%H%M%S')}"
    dest.mkdir()
    for ini in live.glob("*.ini"):
        shutil.copy2(ini, dest / ini.name)
    shutil.copytree(live / "Saves", dest / "Saves", copy_function=shutil.copy2)

    if any(compare(live, dest)):
        raise RuntimeError(f"Backup differs from the live profile: {dest}")
    print(f"Content-verified backup: {dest}")
    return dest


def verify(bk: Path, restore: bool, live: Path = SAVES) -> int:
    if bk.resolve() == live.resolve():
        raise ValueError("Backup and live Skyrim profile must be different directories.")
    missing, changed, extra = compare(live, bk)
    if restore:
        for name in missing:
            if name.parts[0] != "Saves":
                continue
            restored = live / name
            restored.parent.mkdir(parents=True, exist_ok=True)
            try:
                with (bk / name).open("rb") as source, restored.open("xb") as target:
                    shutil.copyfileobj(source, target)
            except FileExistsError:
                continue
        missing, changed, extra = compare(live, bk)
    return int(bool(missing or changed or extra))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--game-documents", type=Path, default=SAVES,
                        help="Skyrim directory containing the Saves folder and game INIs")
    commands = parser.add_subparsers(dest="cmd", required=True)
    backup_cmd = commands.add_parser("backup")
    backup_cmd.add_argument("--to", type=Path, required=True)
    verify_cmd = commands.add_parser("verify")
    verify_cmd.add_argument("--backup", type=Path, required=True)
    verify_cmd.add_argument("--restore-missing", action="store_true")
    args = parser.parse_args()
    if args.cmd == "backup":
        backup(args.to, args.game_documents)
        return 0
    return verify(args.backup, args.restore_missing, args.game_documents)


if __name__ == "__main__":
    raise SystemExit(main())
