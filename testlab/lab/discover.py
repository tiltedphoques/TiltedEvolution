"""Locate Skyrim, SKSE, Everbound binaries and tools. Read-only."""
from __future__ import annotations

import os
import re
import shutil
import winreg
from dataclasses import asdict, dataclass
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
BUILD = REPO / "build" / "windows" / "x64" / "releasedbg"


def _steam_libraries() -> list[Path]:
    libs: list[Path] = []
    for hive, key, val in (
        (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
        (winreg.HKEY_CURRENT_USER, r"SOFTWARE\Valve\Steam", "SteamPath"),
    ):
        try:
            with winreg.OpenKey(hive, key) as k:
                p = Path(winreg.QueryValueEx(k, val)[0])
        except OSError:
            continue
        libs.append(p)
        vdf = p / "steamapps" / "libraryfolders.vdf"
        if vdf.exists():
            text = vdf.read_text("utf-8", "ignore")
            libs += [Path(m.replace("\\\\", "\\")) for m in re.findall(r'"path"\s+"([^"]+)"', text)]
    return libs


def find_skyrim() -> Path | None:
    override = os.environ.get("EVB_SKYRIM_DIR")
    if override:
        p = Path(override)
        return p if (p / "SkyrimSE.exe").exists() else None
    try:
        with winreg.OpenKey(
            winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Bethesda Softworks\Skyrim Special Edition"
        ) as k:
            p = Path(winreg.QueryValueEx(k, "Installed Path")[0])
            if (p / "SkyrimSE.exe").exists():
                return p
    except OSError:
        pass
    for lib in _steam_libraries():
        p = lib / "steamapps" / "common" / "Skyrim Special Edition"
        if (p / "SkyrimSE.exe").exists():
            return p
    return None


def file_version(path: Path) -> str | None:
    try:
        import win32api

        i = win32api.GetFileVersionInfo(str(path), "\\")
        ms, ls = i["FileVersionMS"], i["FileVersionLS"]
        return f"{ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}"
    except Exception:
        return None


@dataclass
class Env:
    skyrim_dir: str | None
    skyrim_version: str | None
    skse_loader: str | None
    skse_version: str | None
    client_exe: str | None
    server_exe: str | None
    server_dll: str | None
    ui_dir: str | None
    ffmpeg: str | None
    docs_saves: str | None

    def asdict(self):
        return asdict(self)


def discover() -> Env:
    sk = find_skyrim()
    skse = sk / "skse64_loader.exe" if sk else None
    skse_ok = bool(skse and skse.exists())

    def exe(name: str) -> str | None:
        return str(BUILD / name) if (BUILD / name).exists() else None

    docs = Path.home() / "Documents" / "My Games" / "Skyrim Special Edition"
    ui = REPO / "distrib-latest" / "bin" / "UI"
    return Env(
        skyrim_dir=str(sk) if sk else None,
        skyrim_version=file_version(sk / "SkyrimSE.exe") if sk else None,
        skse_loader=str(skse) if skse_ok else None,
        skse_version=file_version(skse) if skse_ok else None,
        client_exe=exe("SkyrimTogether.exe"),
        server_exe=exe("SkyrimTogetherServer.exe"),
        server_dll=exe("STServer.dll"),
        ui_dir=str(ui) if (ui / "index.html").exists() else None,
        ffmpeg=shutil.which("ffmpeg"),
        docs_saves=str(docs / "Saves") if (docs / "Saves").exists() else None,
    )


if __name__ == "__main__":
    import json

    print(json.dumps(discover().asdict(), indent=2))
