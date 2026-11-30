"""Isolated dedicated-server runner.

Copies the server binaries into a throw-away run directory (so config/logs/saves never touch the
build tree or any real server), picks a free UDP port, a random password and disables announcing.
"""
from __future__ import annotations

import re
import secrets
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

import psutil

from .discover import BUILD

READY = re.compile(r"Server v[\w.\-]+ started on port (\d+)")


def free_udp_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class DedicatedServer:
    def __init__(self, run_dir: Path, startup_timeout: float = 150.0, extra: dict | None = None,
                 build_dir: Path | None = None):
        # build_dir: where SkyrimTogetherServer.exe + STServer.dll are copied from (default: current build).
        # Point it at a saved v1.8.4 baseline copy to prove a regression test fails before its fix.
        self.build_dir = build_dir or BUILD
        # extra: {"Section": {"key": value}} appended to STServer.ini (e.g. Gameplay settings)
        self.extra = extra or {}
        self.quit_attempted = False
        self.run_dir = run_dir
        self.port = free_udp_port()
        self.password = secrets.token_hex(8)
        self.startup_timeout = startup_timeout
        self.proc: subprocess.Popen | None = None
        self.startup_s: float | None = None
        self.log_path = run_dir / "logs" / "STServerOut.log"

    def _prepare(self):
        self.run_dir.mkdir(parents=True, exist_ok=True)
        for name in ("SkyrimTogetherServer.exe", "STServer.dll"):
            shutil.copy2(self.build_dir / name, self.run_dir / name)
        (self.run_dir / "config").mkdir(exist_ok=True)
        extra = "".join(f"[{sec}]\n" + "".join(f"{k}={v}\n" for k, v in kv.items()) for sec, kv in self.extra.items())
        (self.run_dir / "config" / "STServer.ini").write_text(
            f"[GameServer]\nuPort={self.port}\nsPassword={self.password}\n"
            "[LiveServices]\nbAnnounceServer=false\n" + extra,
            "utf-8",
        )

    def start(self) -> float:
        self._prepare()
        if self.log_path.exists():
            previous = self.log_path.with_name(f"STServerOut.previous-{time.time_ns()}.log")
            self.log_path.rename(previous)
        t0 = time.perf_counter()
        # Keep native console handles so libuv can read /quit. Read the server's own logfile.
        self.proc = subprocess.Popen(
            [str((self.run_dir / "SkyrimTogetherServer.exe").resolve())],
            cwd=self.run_dir,
            creationflags=subprocess.CREATE_NEW_CONSOLE,
        )
        deadline = t0 + self.startup_timeout
        while time.perf_counter() < deadline:
            if self.proc.poll() is not None:
                raise RuntimeError(f"server exited early with code {self.proc.returncode}")
            if self.listening():
                self.startup_s = time.perf_counter() - t0
                return self.startup_s
            time.sleep(0.5)
        raise TimeoutError("server did not open its UDP port in time")

    def listening(self) -> bool:
        try:
            return any(c.laddr.port == self.port for c in psutil.Process(self.proc.pid).net_connections(kind="udp"))
        except psutil.Error:
            return False

    def log_text(self) -> str:
        return self.log_path.read_text("utf-8", "replace") if self.log_path.exists() else ""

    def quit_graceful(self, timeout: float = 8.0) -> int | None:
        """Type /quit into the server's own console (AttachConsole + WriteConsoleInputW, as in EVB-004).
        Runs in a helper process because a process can attach to only one console. Returns the exit
        code, or None if the server did not exit in time (caller may then hard-stop)."""
        if not self.proc or self.proc.poll() is not None:
            return self.proc.returncode if self.proc else None
        if self.quit_attempted:
            return None
        self.quit_attempted = True
        helper = Path(__file__).with_name("console_quit.py")
        subprocess.run([sys.executable, str(helper), str(self.proc.pid)], timeout=timeout + 10, check=False)
        try:
            return self.proc.wait(timeout)
        except subprocess.TimeoutExpired:
            return None

    def stop(self):
        if self.proc and self.proc.poll() is None:
            if self.quit_graceful() is not None:
                return
            self.proc.terminate()  # graceful quit failed: hard stop, recorded as such
            try:
                self.proc.wait(10)
            except subprocess.TimeoutExpired:
                self.proc.kill()

    def __enter__(self):
        self.start()
        return self

    def __exit__(self, *exc):
        self.stop()
