"""Supervised multi-client round: starts an isolated dedicated server with chosen settings, profiles the
server and every SkyrimTogether.exe that appears (psutil, 1 Hz), then scans the client logs.

It does NOT drive the game: the owner plays. Stop it with Ctrl+C, by creating the STOP file printed at
start, or when --duration seconds pass or the server exits.

  python scripts/round.py --out D:\\tmp\\everbound-qa\\round3 --duration 1800 --item-drops --time-scale 20
"""
from __future__ import annotations

import argparse
import json
import sys
import time
from datetime import datetime
from pathlib import Path

import psutil

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from lab import logscan  # noqa: E402
from lab.monitor import ResourceMonitor  # noqa: E402
from lab.server import DedicatedServer  # noqa: E402

CLIENT_LOGS = Path(__file__).resolve().parents[2] / "distrib-latest" / "bin" / "logs"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True, type=Path)
    ap.add_argument("--duration", type=float, default=1800)
    ap.add_argument("--port", type=int, default=10578)
    ap.add_argument("--item-drops", action="store_true", help="Gameplay:bEnableItemDrops=true")
    ap.add_argument("--no-misc-quests", action="store_true", help="leave bEnableMiscQuestSync at its default (false)")
    ap.add_argument("--no-calendar", action="store_true", help="leave bSyncPlayerCalendar at its default (false)")
    ap.add_argument("--log-level", default="debug")
    ap.add_argument("--server-build", type=Path, help="dir with SkyrimTogetherServer.exe + STServer.dll (default: current build)")
    ap.add_argument("--client-logs", type=Path, default=CLIENT_LOGS, help="client bin/logs dir to scan")
    ap.add_argument("--client-exe", type=Path, help="monitor only clients launched from this staged executable")
    a = ap.parse_args()
    client_exe = a.client_exe.resolve(strict=True) if a.client_exe else None

    gameplay = {"bAutoPartyJoin": "true", "bEnableItemDrops": str(a.item_drops).lower()}
    if not a.no_misc_quests:
        gameplay["bEnableMiscQuestSync"] = "true"
    if not a.no_calendar:
        gameplay["bSyncPlayerCalendar"] = "true"
    settings = {"General": {"sLogLevel": a.log_level}, "Gameplay": gameplay}

    out = a.out
    out.mkdir(parents=True, exist_ok=True)
    stop_file = out / "STOP"
    stop_file.unlink(missing_ok=True)
    srv = DedicatedServer(out / "server", extra=settings, build_dir=a.server_build)
    srv.port, srv.password = a.port, ""
    t_wall = time.time()
    startup = srv.start()
    print(f"server up on {a.port} in {startup:.2f}s; settings={json.dumps(settings)}")
    print(f"STOP file: {stop_file}  (create it to end the round)", flush=True)

    monitors: dict[int, ResourceMonitor] = {}
    labels: dict[int, str] = {}
    srv_mon = ResourceMonitor(srv.proc.pid, 1.0).__enter__()
    monitors[srv.proc.pid], labels[srv.proc.pid] = srv_mon, "server"
    n_clients = 0
    deadline = time.time() + a.duration
    try:
        while time.time() < deadline and not stop_file.exists() and srv.proc.poll() is None:
            for p in psutil.process_iter(["pid", "name"]):
                if p.info["name"] != "SkyrimTogether.exe" or p.info["pid"] in monitors:
                    continue
                try:
                    if client_exe is not None and Path(p.exe()).resolve() != client_exe:
                        continue
                    monitor = ResourceMonitor(p.info["pid"], 1.0).__enter__()
                except (psutil.NoSuchProcess, psutil.AccessDenied):
                    continue
                n_clients += 1
                monitors[p.info["pid"]], labels[p.info["pid"]] = monitor, f"client{n_clients}"
                print(f"monitoring client{n_clients} pid {p.info['pid']}", flush=True)
            time.sleep(2)
    except KeyboardInterrupt:
        print("interrupted")
    finally:
        for m in monitors.values():
            m.__exit__(None, None, None)
        quit_code = srv.quit_graceful()
        srv.stop()

    t_end = time.time()
    result = {"started_epoch": t_wall, "ended_epoch": t_end, "server_startup_s": round(startup, 2), "settings": settings,
              "server_quit_exit_code": quit_code, "processes": {}}
    for pid, m in monitors.items():
        result["processes"][labels[pid]] = {"pid": pid, "summary": m.summary(), "samples": m.samples}
    (out / "round.json").write_text(json.dumps(result, indent=1), "utf-8")

    start_at = datetime.fromtimestamp(t_wall)
    end_at = datetime.fromtimestamp(t_end)
    scans = {}
    log_paths = (
        ("Server", srv.log_path),
        ("A", a.client_logs / "tp_client.log"),
        ("B", a.client_logs / "tp_client_instance_2.log"),
    )
    for label, path in log_paths:
        if path.exists():
            scans[label] = logscan.scan(path, start_at=start_at, end_at=end_at)
    (out / "logscan.md").write_text(logscan.to_markdown(scans), "utf-8")
    print(f"done: {out / 'round.json'}  {out / 'logscan.md'}")
    for label, p in result["processes"].items():
        print(label, p["summary"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
