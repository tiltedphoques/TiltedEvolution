"""ADR-0012 phase (a): the server logs the protocol version a client announces. Headless client, loopback, no game."""
import re
import subprocess
from pathlib import Path

import pytest

from lab.server import DedicatedServer

CLIENT = Path(__file__).resolve().parents[1] / "headless/build/windows/x64/releasedbg/everbound_headless.exe"


@pytest.mark.server
def test_server_logs_client_protocol_version(run_dir):
    if not CLIENT.exists():
        pytest.skip("BLOCKED: headless client not built (xmake -P testlab/headless)")
    srv = DedicatedServer(run_dir / "server-protocol", extra={"General": {"sLogLevel": "info"}})
    try:
        srv.start()
        out = subprocess.run([str(CLIENT), "--host", "127.0.0.1", "--port", str(srv.port), "--password", srv.password,
                              "--mode", "valid", "--timeout-ms", "4000"], capture_output=True, text=True, timeout=30)
        assert "kAccepted" in out.stdout
        srv.quit_graceful()  # flushes the server log
        log = srv.log_text()
    finally:
        srv.stop()
    assert re.search(r"protocol 3 capabilities 0x3 negotiated 0x3", log), "server must log the announced protocol version"


@pytest.mark.server
def test_server_announces_shutdown_to_capable_client(run_dir):
    """A negotiated client is told the shutdown is deliberate, instead of finding out by timeout (~10 s)."""
    import time
    if not CLIENT.exists():
        pytest.skip("BLOCKED: headless client not built (xmake -P testlab/headless)")
    srv = DedicatedServer(run_dir / "server-shutdown", extra={"General": {"sLogLevel": "info"}})
    try:
        srv.start()
        client = subprocess.Popen([str(CLIENT), "--host", "127.0.0.1", "--port", str(srv.port), "--password", srv.password,
                                   "--mode", "wait", "--timeout-ms", "15000"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        time.sleep(2.5)  # authenticated and idle
        srv.quit_graceful()
        out, _ = client.communicate(timeout=30)
        log = srv.log_text()
    finally:
        srv.stop()
    assert "kAccepted" in out
    assert re.search(r"ServerShutdownNotice grace_ms=500", out), out[-600:]
    assert re.search(r"Shutdown notice sent to 1 client", log), log[-600:]
