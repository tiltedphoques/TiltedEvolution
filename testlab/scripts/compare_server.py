"""Server baseline-vs-current comparison under headless-client load (loopback only, no game needed).

For each build (baseline v1.8.4 copy, current tree) and each repetition: start an isolated server, connect N
headless clients that authenticate and stay connected for --hold seconds, sample the server (CPU, RSS,
private memory, threads) at 1 Hz, then stop it. Reports medians so a single noisy run does not decide.

  python scripts/compare_server.py --baseline D:\\tmp\\everbound-headless\\server-copy --clients 4 --hold 30 --reps 3
"""
from __future__ import annotations

import argparse
import json
import statistics as st
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from lab.discover import BUILD  # noqa: E402
from lab.monitor import ResourceMonitor  # noqa: E402
from lab.server import DedicatedServer  # noqa: E402

HEADLESS = Path(__file__).resolve().parents[1] / "headless" / "build" / "windows" / "x64" / "releasedbg" / "everbound_headless.exe"


def one_run(label: str, build_dir: Path, run_dir: Path, clients: int, hold: int) -> dict:
    srv = DedicatedServer(run_dir / label, build_dir=build_dir)
    srv.password = ""
    srv.start()
    try:
        with ResourceMonitor(srv.proc.pid, 1.0) as mon:
            procs = [
                subprocess.Popen([str(HEADLESS), "--host", "127.0.0.1", "--port", str(srv.port), "--mode", "hold",
                                  "--timeout-ms", str(hold * 1000)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                for _ in range(clients)
            ]
            time.sleep(hold + 2)
            for p in procs:
                p.poll()
        alive = srv.proc.poll() is None
        summ = mon.summary()
        log = srv.log_text()
        accepted = log.count("connected with")
    finally:
        srv.stop()
    return {"label": label, "alive": alive, "accepted_clients": accepted, **summ}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--baseline", type=Path, required=True)
    ap.add_argument("--clients", type=int, default=4)
    ap.add_argument("--hold", type=int, default=30)
    ap.add_argument("--reps", type=int, default=3)
    ap.add_argument("--out", type=Path, required=True)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)

    runs = []
    for rep in range(a.reps):  # interleave to spread machine noise across both builds
        for label, build in (("baseline", a.baseline), ("current", BUILD)):
            r = one_run(label, build, a.out / f"rep{rep}", a.clients, a.hold)
            print(rep, r, flush=True)
            runs.append(r)

    summary = {}
    for label in ("baseline", "current"):
        rs = [r for r in runs if r["label"] == label]
        summary[label] = {
            "runs": len(rs),
            "all_alive": all(r["alive"] for r in rs),
            "accepted_clients_median": st.median(r["accepted_clients"] for r in rs),
            "cpu_core_pct_median": round(st.median(r["cpu_core_pct"] for r in rs), 3),
            "rss_max_median_MiB": round(st.median(r["rss_max"] for r in rs) / 2**20, 2),
            "private_max_median_MiB": round(st.median(r["private_max"] for r in rs) / 2**20, 2),
        }
    (a.out / "compare.json").write_text(json.dumps({"params": {"clients": a.clients, "hold_s": a.hold, "reps": a.reps},
                                                    "runs": runs, "summary": summary}, indent=1), "utf-8")
    print(json.dumps(summary, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
