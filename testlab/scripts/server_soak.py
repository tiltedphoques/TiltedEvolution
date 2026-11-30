"""Loopback dedicated-server soak test using DedicatedServer, ResourceMonitor, and everbound_headless.exe.

Runs N simultaneous headless clients (split between steady hold clients and reconnecting churn
workers) over loopback (127.0.0.1) for a configurable duration while sampling server CPU, RSS,
and threads. Fails if the server dies, 'Couldn't parse' appears in the server log, RSS growth
or thread count exceeds limits, or connected hold clients do not receive ServerShutdownNotice
(grace_ms=500) on graceful /quit.

Note: Does NOT cover QA-013 (NPC/ID churn) or 24-hour endurance runs.
"""
from __future__ import annotations

import argparse
import os
import json
import re
import subprocess
import sys
import threading
import time
from pathlib import Path

TESTLAB_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TESTLAB_ROOT))

from lab.discover import BUILD  # noqa: E402
from lab.monitor import ResourceMonitor  # noqa: E402
from lab.server import DedicatedServer  # noqa: E402

HEADLESS = (
    TESTLAB_ROOT
    / "headless"
    / "build"
    / "windows"
    / "x64"
    / "releasedbg"
    / "everbound_headless.exe"
)
MIB = 1024 * 1024


def _client_cmd(port: int, password: str, mode: str, timeout_ms: int) -> list[str]:
    return [
        str(HEADLESS),
        "--host",
        "127.0.0.1",
        "--port",
        str(port),
        "--password",
        password,
        "--mode",
        mode,
        "--timeout-ms",
        str(timeout_ms),
    ]


def _run_client_cycle(
    port: int, password: str, timeout_ms: int
) -> tuple[bool, int | None, str]:
    cmd = _client_cmd(port, password, "valid", timeout_ms)
    proc_timeout = max(10.0, timeout_ms / 1000.0 + 5.0)
    try:
        res = subprocess.run(
            cmd, capture_output=True, text=True, timeout=proc_timeout
        )
        ok = res.returncode == 0
        tail = (res.stdout or res.stderr or "").strip()[-240:]
        return ok, res.returncode, tail
    except subprocess.TimeoutExpired:
        return False, None, f"client subprocess timed out after {proc_timeout:.1f}s"
    except OSError as exc:
        return False, None, f"client launch error: {exc}"


def run_soak(
    clients: int = 4,
    hold_clients: int | None = None,
    duration: float = 60.0,
    interval: float = 1.0,
    max_rss_growth_mib: float = 64.0,
    max_threads: int = 64,
    client_timeout_ms: int = 5000,
    pause_ms: int = 50,
    run_dir: Path | None = None,
) -> dict:
    if not HEADLESS.exists():
        raise FileNotFoundError(f"headless client not found at {HEADLESS}")
    for bin_name in ("SkyrimTogetherServer.exe", "STServer.dll"):
        if not (BUILD / bin_name).exists():
            raise FileNotFoundError(f"server binary not found at {BUILD / bin_name}")

    if clients < 1:
        raise ValueError("--clients must be >= 1")
    n_hold = hold_clients if hold_clients is not None else max(1, clients // 2)
    n_hold = max(0, min(n_hold, clients))
    n_churn = clients - n_hold

    out_dir = run_dir or (
        TESTLAB_ROOT / "runs" / f"{time.strftime('%Y%m%d-%H%M%S')}-server-soak"
    )
    out_dir.mkdir(parents=True, exist_ok=True)

    srv = DedicatedServer(out_dir / "server", build_dir=Path(os.environ["EVB_SERVER_BUILD"]) if os.environ.get("EVB_SERVER_BUILD") else None)
    stop_event = threading.Event()
    lock = threading.Lock()
    stats = {
        "cycles_total": 0,
        "cycles_ok": 0,
        "cycles_failed": 0,
        "sample_errors": [],
    }

    def churn_worker() -> None:
        while not stop_event.is_set() and time.monotonic() < deadline:
            if srv.proc is None or srv.proc.poll() is not None:
                stop_event.set()
                break
            ok, rc, tail = _run_client_cycle(
                srv.port, srv.password, client_timeout_ms
            )
            with lock:
                stats["cycles_total"] += 1
                if ok:
                    stats["cycles_ok"] += 1
                else:
                    stats["cycles_failed"] += 1
                    if len(stats["sample_errors"]) < 10:
                        stats["sample_errors"].append({"returncode": rc, "tail": tail})
            if pause_ms > 0:
                stop_event.wait(pause_ms / 1000.0)

    startup_s = srv.start()
    soak_t0 = time.monotonic()
    deadline = soak_t0 + duration
    alive_during_soak = True
    quit_exit_code: int | None = None
    hold_procs: list[subprocess.Popen] = []
    hold_results: list[dict] = []

    try:
        hold_timeout_ms = int((duration + 5.0) * 1000)
        with ResourceMonitor(srv.proc.pid, interval) as mon:
            for _ in range(n_hold):
                hold_procs.append(
                    subprocess.Popen(
                        _client_cmd(srv.port, srv.password, "hold", hold_timeout_ms),
                        stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT,
                        text=True,
                    )
                )

            threads = [
                threading.Thread(
                    target=churn_worker, name=f"soak-churn-{i}", daemon=True
                )
                for i in range(n_churn)
            ]
            for t in threads:
                t.start()

            while time.monotonic() < deadline:
                if srv.proc.poll() is not None:
                    alive_during_soak = False
                    stop_event.set()
                    break
                time.sleep(min(0.5, max(0.05, deadline - time.monotonic())))

            stop_event.set()
            for t in threads:
                t.join(timeout=max(10.0, client_timeout_ms / 1000.0 + 5.0))

        actual_duration_s = round(time.monotonic() - soak_t0, 3)
        alive_after_soak = srv.proc.poll() is None
        if alive_after_soak:
            quit_exit_code = srv.quit_graceful()
        else:
            alive_during_soak = False
            quit_exit_code = srv.proc.returncode

        for p in hold_procs:
            try:
                out, _ = p.communicate(timeout=15)
            except subprocess.TimeoutExpired:
                p.kill()
                out, _ = p.communicate(timeout=5)
            m = re.search(r"ServerShutdownNotice grace_ms=(\d+)", out or "")
            hold_results.append(
                {
                    "returncode": p.returncode,
                    "shutdown_grace_ms": int(m.group(1)) if m else None,
                }
            )
    finally:
        for p in hold_procs:
            if p.poll() is None:
                p.kill()
        srv.stop()

    log_text = srv.log_text()
    parse_errors = log_text.count("Couldn't parse")
    samples = mon.samples
    mon_summary = mon.summary()

    rss_start_mib = round(samples[0]["rss"] / MIB, 3) if samples else None
    rss_end_mib = round(samples[-1]["rss"] / MIB, 3) if samples else None
    rss_max_mib = round(max(s["rss"] for s in samples) / MIB, 3) if samples else None
    rss_growth_mib = (
        round(rss_max_mib - rss_start_mib, 3)
        if rss_start_mib is not None and rss_max_mib is not None
        else None
    )
    rss_net_growth_mib = (
        round(rss_end_mib - rss_start_mib, 3)
        if rss_start_mib is not None and rss_end_mib is not None
        else None
    )
    private_max_mib = (
        round(mon_summary["private_max"] / MIB, 3)
        if mon_summary.get("private_max") is not None
        else None
    )
    threads_max = max((s["threads"] for s in samples), default=None)

    shutdown_notices_ok = sum(
        1 for h in hold_results if h["shutdown_grace_ms"] == 500 and h["returncode"] == 0
    )

    failures: list[str] = []
    if not alive_during_soak:
        failures.append(f"server died during soak (exit_code={quit_exit_code})")
    if quit_exit_code != 0:
        failures.append(f"graceful /quit returned {quit_exit_code}, expected 0")
    if parse_errors > 0:
        failures.append(f"found {parse_errors} 'Couldn't parse' lines in server log")
    if len(samples) < 2 or rss_growth_mib is None:
        failures.append(f"insufficient ResourceMonitor samples (n={len(samples)})")
    else:
        if rss_growth_mib > max_rss_growth_mib:
            failures.append(
                f"RSS growth {rss_growth_mib:.3f} MiB exceeded limit {max_rss_growth_mib:.3f} MiB"
            )
        if threads_max is not None and threads_max > max_threads:
            failures.append(
                f"threads_max {threads_max} exceeded limit {max_threads}"
            )
    if n_churn > 0:
        if stats["cycles_ok"] == 0:
            failures.append("no successful churn client connect/disconnect cycles")
        if stats["cycles_failed"] > 0:
            failures.append(
                f"{stats['cycles_failed']}/{stats['cycles_total']} churn cycles failed"
            )
    if n_hold > 0 and shutdown_notices_ok != n_hold:
        failures.append(
            f"only {shutdown_notices_ok}/{n_hold} hold clients received ServerShutdownNotice grace_ms=500"
        )

    passed = len(failures) == 0
    result = {
        "status": "PASS" if passed else "FAIL",
        "params": {
            "clients": clients,
            "hold_clients": n_hold,
            "churn_clients": n_churn,
            "duration_s": duration,
            "interval_s": interval,
            "max_rss_growth_mib": max_rss_growth_mib,
            "max_threads": max_threads,
            "client_timeout_ms": client_timeout_ms,
            "pause_ms": pause_ms,
        },
        "server": {
            "run_dir": str(out_dir),
            "port": srv.port,
            "startup_s": round(startup_s, 3),
            "alive_during_soak": alive_during_soak,
            "quit_exit_code": quit_exit_code,
            "parse_errors": parse_errors,
        },
        "hold_clients": {
            "total": n_hold,
            "shutdown_notices_grace_500": shutdown_notices_ok,
            "details": hold_results,
        },
        "cycles": {
            "total": stats["cycles_total"],
            "ok": stats["cycles_ok"],
            "failed": stats["cycles_failed"],
            "sample_errors": stats["sample_errors"],
        },
        "resources": {
            "samples_n": len(samples),
            "window_s": round(mon_summary.get("window_s", 0.0), 3),
            "cpu_core_pct": mon_summary.get("cpu_core_pct"),
            "rss_start_mib": rss_start_mib,
            "rss_max_mib": rss_max_mib,
            "rss_end_mib": rss_end_mib,
            "rss_growth_mib": rss_growth_mib,
            "rss_net_growth_mib": rss_net_growth_mib,
            "private_max_mib": private_max_mib,
            "threads_max": threads_max,
            "actual_duration_s": actual_duration_s,
        },
        "failures": failures,
    }

    out_json = out_dir / "soak_result.json"
    out_json.write_text(
        json.dumps({**result, "samples": samples}, indent=2), encoding="utf-8"
    )
    return result


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Loopback dedicated-server soak test with steady hold + churn clients."
    )
    ap.add_argument(
        "--clients",
        type=int,
        default=4,
        help="Total simultaneous clients (split into hold + churn; default: 4).",
    )
    ap.add_argument(
        "--hold-clients",
        type=int,
        default=None,
        help="Number of steady hold clients (default: max(1, clients // 2)).",
    )
    ap.add_argument(
        "--duration",
        type=float,
        default=60.0,
        help="Soak duration in seconds (default: 60).",
    )
    ap.add_argument(
        "--interval",
        type=float,
        default=1.0,
        help="ResourceMonitor sampling interval in seconds (default: 1.0).",
    )
    ap.add_argument(
        "--max-rss-growth-mib",
        type=float,
        default=64.0,
        help="Fail if peak RSS minus initial RSS exceeds this MiB threshold (default: 64.0).",
    )
    ap.add_argument(
        "--max-threads",
        type=int,
        default=64,
        help="Fail if server thread count exceeds this threshold (default: 64).",
    )
    ap.add_argument(
        "--client-timeout-ms",
        type=int,
        default=5000,
        help="Per-churn-client timeout in ms (default: 5000).",
    )
    ap.add_argument(
        "--pause-ms",
        type=int,
        default=50,
        help="Pause between reconnect cycles per churn worker in ms (default: 50).",
    )
    ap.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Run output directory (default: testlab/runs/<timestamp>-server-soak).",
    )
    args = ap.parse_args()

    try:
        result = run_soak(
            clients=args.clients,
            hold_clients=args.hold_clients,
            duration=args.duration,
            interval=args.interval,
            max_rss_growth_mib=args.max_rss_growth_mib,
            max_threads=args.max_threads,
            client_timeout_ms=args.client_timeout_ms,
            pause_ms=args.pause_ms,
            run_dir=args.out,
        )
    except FileNotFoundError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

    print(json.dumps(result, indent=2))
    return 0 if result["status"] == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
