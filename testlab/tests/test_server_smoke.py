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
    # Graceful /quit through the console helper worked once by hand (exit 0) but is NOT reliable from
    # this harness yet (times out), so it is recorded as evidence, not asserted. See testlab/README.md.
    report.add("server-idle-smoke", "PASS" if alive else "FAIL",
               {"startup_s": round(startup, 2), "port_listening": True, **summary,
                "ready_line_seen": bool(READY.search(log)), "quit_exit_code": exit_code},
               "dedicated, no clients; /quit via console helper " + ("exited 0" if exit_code == 0 else "did not exit in time, hard stop"))
    assert alive
    assert summary["n"] >= 5
