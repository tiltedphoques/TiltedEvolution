"""Server input-hardening regressions, driven by the loopback-only headless client (testlab/headless).

Each test starts an isolated server, sends one hostile/odd client behaviour, then asserts the server is
still alive and still behaves. They are written to FAIL on the v1.8.4 baseline when the defect is real,
and PASS once fixed. Set EVB_SERVER_BUILD_DIR to a saved baseline copy (SkyrimTogetherServer.exe +
STServer.dll) to re-prove "fails before the fix".
"""
import os
import re
import subprocess
import time
from pathlib import Path

import pytest

from lab.server import DedicatedServer

HEADLESS = Path(__file__).resolve().parents[1] / "headless" / "build" / "windows" / "x64" / "releasedbg" / "everbound_headless.exe"
BUILD_HINT = "run `xmake -P . -y` in testlab/headless to build the client"
SERVER_BUILD = Path(os.environ["EVB_SERVER_BUILD_DIR"]) if os.environ.get("EVB_SERVER_BUILD_DIR") else None


def client_args(port: int, mode: str, timeout_ms: int, password: str = "", claim_id: int | None = None) -> list[str]:
    a = [str(HEADLESS), "--host", "127.0.0.1", "--port", str(port), "--mode", mode,
         "--timeout-ms", str(timeout_ms), "--password", password]
    if claim_id is not None:
        a += ["--claim-id", str(claim_id)]
    return a


def run_client(port: int, mode: str, timeout_ms: int = 6000, **kw) -> subprocess.CompletedProcess:
    return subprocess.run(client_args(port, mode, timeout_ms, **kw), capture_output=True, text=True, timeout=30)


def make_server(run_dir: Path, name: str, extra: dict | None = None) -> DedicatedServer:
    s = DedicatedServer(run_dir / name, extra=extra, build_dir=SERVER_BUILD)
    s.password = ""
    return s


@pytest.fixture
def server(run_dir):
    if not HEADLESS.exists():
        pytest.skip(f"BLOCKED: headless client not built ({BUILD_HINT})")
    s = make_server(run_dir, "server-sec")
    s.start()
    yield s
    s.stop()


@pytest.mark.server
def test_duplicate_authentication_request_does_not_crash_server(server, report):
    """STAB-002 / audit A-13: a second AuthenticationRequest on the same connection made
    PlayerManager::Create return nullptr and the server dereferenced it (0xC0000005)."""
    r = run_client(server.port, "dup-auth")
    time.sleep(1.0)
    alive = server.proc.poll() is None
    exit_code = server.proc.returncode
    ok = run_client(server.port, "valid") if alive else None  # a normal client must still be accepted
    accepted = bool(ok and ok.returncode == 0)
    report.add("A-13-duplicate-auth", "PASS" if alive and accepted else "FAIL",
               {"server_alive": alive, "server_exit_code": exit_code, "followup_client_accepted": accepted,
                "client_stdout_tail": r.stdout[-300:]},
               "duplicate AuthenticationRequest on one connection")
    assert alive, f"server died (exit code {exit_code})"
    assert accepted, "server alive but did not accept a normal client afterwards"


@pytest.mark.server
def test_non_admin_cannot_set_time_by_claiming_an_admin_player_id(run_dir, report):
    """STAB-002 / audit A-16: OnSetTimeCommand compared the client-supplied PlayerId against admins' ids,
    so any client could claim an admin's PlayerId and set the server time."""
    if not HEADLESS.exists():
        pytest.skip(f"BLOCKED: headless client not built ({BUILD_HINT})")
    admin_pw = "adm-" + os.urandom(4).hex()
    srv = make_server(run_dir, "server-a16", extra={"GameServer": {"sAdminPassword": admin_pw}})
    srv.start()
    # The admin connects first, so it gets the lowest PlayerId; it stays connected while the forger acts.
    admin = subprocess.Popen(client_args(srv.port, "hold", 9000, password=admin_pw),
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(2.0)
        # Control: the admin asking for its own id is allowed (checked in a separate admin client below).
        admin_id = None
        forger = run_client(srv.port, "settime", 5000, claim_id=1)  # PlayerId 1 = the admin's id
        forger_result = re.search(r"SetTimeResult=(\w+)", forger.stdout)
        legit = run_client(srv.port, "settime", 5000, password=admin_pw)  # admin, claims its own id
        legit_result = re.search(r"SetTimeResult=(\w+)", legit.stdout)
    finally:
        admin.kill()
        alive = srv.proc.poll() is None
        srv.stop()
    f = forger_result.group(1) if forger_result else None
    l = legit_result.group(1) if legit_result else None
    status = "PASS" if (f == "kNoPermission" and l == "kSuccess" and alive) else "FAIL"
    report.add("A-16-forged-admin-id", status,
               {"forger_result": f, "legit_admin_result": l, "server_alive": alive},
               "non-admin claims admin PlayerId; admin session still allowed")
    assert alive
    assert f == "kNoPermission", f"non-admin forged an admin id and got {f}"
    assert l == "kSuccess", f"legitimate admin was denied: {l}"


@pytest.mark.server
def test_oversized_element_count_does_not_hang_server(server, report):
    """STAB-002 / audit A-14: a decoder loop driven by an unbounded varint count (here 2^40 entries in a
    ClientReferencesMoveRequest) spun the network thread at 100% CPU and the server stopped serving."""
    import psutil
    proc = psutil.Process(server.proc.pid)
    proc.cpu_percent(None)
    run_client(server.port, "bigcount", 8000)
    time.sleep(2.0)
    cpu = proc.cpu_percent(interval=2.0)  # % of one core over 2 s after the attack
    alive = server.proc.poll() is None
    followup = run_client(server.port, "valid", 6000) if alive else None
    accepted = bool(followup and followup.returncode == 0)
    report.add("A-14-oversized-count", "PASS" if alive and accepted and cpu < 50 else "FAIL",
               {"server_alive": alive, "cpu_core_pct_after_attack": cpu, "followup_client_accepted": accepted},
               "ClientReferencesMoveRequest with a forged 2^40 element count")
    assert alive, "server died"
    assert cpu < 50, f"server busy-looping after the attack ({cpu:.0f}% of a core)"
    assert accepted, "server did not accept a normal client after the attack"


@pytest.mark.server
def test_chat_before_spawn_does_not_crash_server(server, report):
    """STAB-002 / audit A-15: OverlayService::HandleChatMessage dereferenced the player's empty
    std::optional<entt::entity> when a client chatted before its character spawned (undefined behaviour;
    it may or may not crash depending on the stack contents, so a pass on the baseline is possible)."""
    run_client(server.port, "chat-prespawn", 6000)
    time.sleep(1.0)
    alive = server.proc.poll() is None
    followup = run_client(server.port, "valid", 6000) if alive else None
    accepted = bool(followup and followup.returncode == 0)
    report.add("A-15-chat-before-spawn", "PASS" if alive and accepted else "FAIL",
               {"server_alive": alive, "followup_client_accepted": accepted},
               "chat before the player has a character")
    assert alive, f"server died (exit code {server.proc.returncode})"
    assert accepted


@pytest.mark.server
def test_server_honors_sloglevel_from_ini(run_dir, report):
    """STAB-019 diagnostics: STServer.ini's sLogLevel was never applied (the logger was created before the
    settings were loaded), so the server's debug lines could not be enabled. With sLogLevel=debug the log must
    contain debug lines once a client has connected."""
    if not HEADLESS.exists():
        pytest.skip(f"BLOCKED: headless client not built ({BUILD_HINT})")
    srv = make_server(run_dir, "server-loglevel", extra={"General": {"sLogLevel": "debug"}})
    srv.start()
    try:
        run_client(srv.port, "valid", 6000)
        time.sleep(2.5)  # the server flushes its log every 2 s
        log = (srv.run_dir / "logs" / "STServerOut.log").read_text("utf-8", "replace")
    finally:
        srv.stop()
    debug_lines = log.count("[debug]")
    report.add("sLogLevel-from-ini", "PASS" if debug_lines > 0 else "FAIL", {"debug_lines": debug_lines},
               "STServer.ini sLogLevel=debug applied at startup")
    assert debug_lines > 0, "sLogLevel=debug in STServer.ini produced no debug lines"
