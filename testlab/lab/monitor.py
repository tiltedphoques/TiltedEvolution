"""Process resource sampler (psutil)."""
from __future__ import annotations

import threading
import time

import psutil


class ResourceMonitor:
    def __init__(self, pid: int, interval: float = 1.0):
        self.p = psutil.Process(pid)
        self.interval = interval
        self.samples: list[dict] = []
        self._stop = threading.Event()
        self._t: threading.Thread | None = None

    def _run(self):
        t0 = time.perf_counter()
        while not self._stop.is_set():
            try:
                c = self.p.cpu_times()
                m = self.p.memory_info()
                self.samples.append(
                    {
                        "t": round(time.perf_counter() - t0, 3),
                        "cpu_s": c.user + c.system,
                        "rss": m.rss,
                        "private": getattr(m, "private", None),
                        "threads": self.p.num_threads(),
                    }
                )
            except psutil.Error:
                break
            self._stop.wait(self.interval)

    def __enter__(self):
        self._t = threading.Thread(target=self._run, daemon=True)
        self._t.start()
        return self

    def __exit__(self, *exc):
        self._stop.set()
        if self._t:
            self._t.join(2)

    def summary(self) -> dict:
        s = self.samples
        if len(s) < 2:
            return {"n": len(s)}
        dt = s[-1]["t"] - s[0]["t"]
        return {
            "n": len(s),
            "window_s": dt,
            "cpu_core_pct": round(100 * (s[-1]["cpu_s"] - s[0]["cpu_s"]) / dt, 3) if dt else None,
            "rss_max": max(x["rss"] for x in s),
            "private_max": max((x["private"] or 0) for x in s),
        }
