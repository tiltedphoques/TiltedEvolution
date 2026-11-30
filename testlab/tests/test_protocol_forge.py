"""EVB-NET-01 N5: forged packets over a real loopback connection must not kill the dedicated server.
Uses the headless client (xmake -P testlab/headless). BLOCKED/skipped when it is not built."""
import subprocess
import time
from pathlib import Path

import pytest

from lab.server import DedicatedServer

CLIENT = Path(__file__).resolve().parents[1] / "headless/build/windows/x64/releasedbg/everbound_headless.exe"


def _run(srv, mode, offset=0):
    cmd = [str(CLIENT), "--host", "127.0.0.1", "--port", str(srv.port), "--password", srv.password,
           "--mode", mode, "--timeout-ms", "4000"]
    if mode == "forge-auth":
        cmd += ["--forge-offset", str(offset)]
    return subprocess.run(cmd, capture_output=True, text=True, timeout=30)


@pytest.mark.server
@pytest.mark.parametrize("mode,offset", [("forge-anim", 0)] + [("forge-auth", o) for o in (0, 8, 16, 24, 32, 40, 48)])
def test_forged_packet_does_not_kill_server(run_dir, mode, offset):
    if not CLIENT.exists():
        pytest.skip("BLOCKED: headless client not built (xmake -P testlab/headless)")
    srv = DedicatedServer(run_dir / f"server-{mode}-{offset}")
    try:
        srv.start()
        control = _run(srv, "valid")
        assert "kAccepted" in control.stdout, "control connection must be accepted before forging"
        _run(srv, mode, offset)
        time.sleep(0.5)
        assert srv.proc.poll() is None, f"server died on {mode} offset={offset}: exit {srv.proc.returncode}"
        again = _run(srv, "valid")
        assert "kAccepted" in again.stdout, "server must keep accepting valid clients after the forged packet"
    finally:
        srv.stop()
