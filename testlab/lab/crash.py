"""Collect crash evidence created after a timestamp. Copies; never deletes or moves."""
from __future__ import annotations

import shutil
from pathlib import Path

KEYWORDS = ("skse", "everbound", "skyrimtogether", "crash", "stserver")


def candidates(skyrim_dir: str | None) -> list[Path]:
    home = Path.home()
    dirs = [
        home / "Documents" / "My Games" / "Skyrim Special Edition" / "SKSE",
        home / "AppData" / "Local" / "CrashDumps",
    ]
    if skyrim_dir:
        dirs += [Path(skyrim_dir) / "logs", Path(skyrim_dir) / "Data" / "SKSE" / "Plugins"]
    return dirs


def collect(since: float, dest: Path, skyrim_dir: str | None = None) -> list[str]:
    """Copy .dmp/.log/.txt files modified after `since` (epoch). Raw logs may hold personal
    data (paths, user names): run lab.redact before sharing or committing anything."""
    found: list[str] = []
    for d in candidates(skyrim_dir):
        if not d.exists():
            continue
        for f in d.rglob("*"):
            if not f.is_file() or f.suffix.lower() not in {".dmp", ".log", ".txt"}:
                continue
            st = f.stat()
            if st.st_mtime < since or st.st_size > 200_000_000:
                continue
            if f.suffix.lower() == ".dmp" or any(k in f.name.lower() for k in KEYWORDS):
                dest.mkdir(parents=True, exist_ok=True)
                shutil.copy2(f, dest / f.name)
                found.append(str(f))
    return found
