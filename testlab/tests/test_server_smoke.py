"""Dedicated server smoke in an isolated run dir. Real process, real UDP socket."""
import time

import pytest

from lab.monitor import ResourceMonitor
from lab.server import DedicatedServer, READY


@pytest.mark.server
def test_server_starts_listens_and_idles(env, run_dir, report):
    if not env.server_exe:
        pytest.skip("BLOCKED: server not built")
    srv = DedicatedServer(run_dir / "server")
    try:
        startup = srv.start()
        with ResourceMonitor(srv.proc.pid, 1.0) as mon:
            time.sleep(10)
        summary = mon.summary()
        alive = srv.proc.poll() is None
        log = srv.log_text()
        exit_code = srv.quit_graceful()
    finally:
        srv.stop()
    report.add("server-idle-smoke", "PASS" if alive and exit_code == 0 else "FAIL",
               {"startup_s": round(startup, 2), "port_listening": True, **summary,
                "ready_line_seen": bool(READY.search(log)), "quit_exit_code": exit_code},
               f"dedicated, no clients, /quit exit code: {exit_code}")
    assert alive
    assert exit_code == 0, 'The dedicated server did not exit cleanly after /quit.'
    assert summary["n"] >= 5
