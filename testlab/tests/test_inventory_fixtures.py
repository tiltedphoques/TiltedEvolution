"""Inventory characterization tests (EVB-021 / item 4), driven by testlab/headless on loopback.

Characterizes the current server behavior in Code/server/Services/InventoryService.cpp using
AssignObjectsRequest, AssignCharacterRequest, and RequestInventoryChanges:
1. Conservation under balanced add/remove deltas.
2. Duplicate delta replay (documents whether the server applies 2x — finding, not fixed here).
3. Ordering and OwnershipEpoch guard (stale epoch rejected, current epoch applied).
4. Client disconnect mid-sequence (server remains alive and accepts new clients).
"""
import re
import subprocess
import time
from pathlib import Path

import pytest

from lab.server import DedicatedServer

HEADLESS = (
    Path(__file__).resolve().parents[1]
    / "headless"
    / "build"
    / "windows"
    / "x64"
    / "releasedbg"
    / "everbound_headless.exe"
)
# While a long soak holds everbound_headless.exe open, a fresh build is placed next to it under another name.
_NEWER = HEADLESS.with_name("everbound_headless_quest.exe")
if _NEWER.exists() and _NEWER.stat().st_mtime > HEADLESS.stat().st_mtime:
    HEADLESS = _NEWER
BUILD_HINT = "build testlab/headless first"


def _run_client(port: int, mode: str, timeout_ms: int = 8000, password: str = "") -> subprocess.CompletedProcess:
    return subprocess.run(
        [
            str(HEADLESS),
            "--host",
            "127.0.0.1",
            "--port",
            str(port),
            "--mode",
            mode,
            "--timeout-ms",
            str(timeout_ms),
            "--password",
            password,
        ],
        capture_output=True,
        text=True,
        timeout=30,
    )


@pytest.fixture
def inv_server(run_dir):
    if not HEADLESS.exists():
        pytest.skip(f"BLOCKED: headless client not built ({BUILD_HINT})")
    srv = DedicatedServer(run_dir / "server-inv", extra={"General": {"sLogLevel": "debug"}})
    srv.password = ""
    srv.start()
    yield srv
    srv.stop()


@pytest.mark.server
def test_inventory_conservation_balanced_deltas(inv_server, report):
    """Balanced -25 / +25 deltas across two containers preserve the total count (100)."""
    r = _run_client(inv_server.port, "inv-conservation", timeout_ms=8000)
    alive = inv_server.proc.poll() is None
    m = re.search(r"INV_CONSERVATION_ORACLE: g1=(\d+) g2=(\d+) sum=(\d+)", r.stdout)
    g1, g2, total = (int(m.group(1)), int(m.group(2)), int(m.group(3))) if m else (None, None, None)

    passed = r.returncode == 0 and alive and (g1, g2, total) == (75, 25, 100)
    report.add(
        "EVB-INV-conservation",
        "PASS" if passed else "FAIL",
        {"client_rc": r.returncode, "server_alive": alive, "g1": g1, "g2": g2, "sum": total},
        "balanced -25/+25 RequestInventoryChanges across two containers",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died during inv-conservation"
    assert (g1, g2, total) == (75, 25, 100), f"unexpected conservation oracle: g1={g1} g2={g2} sum={total}"


@pytest.mark.server
def test_inventory_duplicate_delta_characterization(inv_server, report):
    """Re-sending the exact same -10 RequestInventoryChanges twice characterizes non-idempotency:
    documents whether the server applies it 2x (final=80) or deduplicates (final=90)."""
    r = _run_client(inv_server.port, "inv-dup-delta", timeout_ms=8000)
    alive = inv_server.proc.poll() is None
    m = re.search(r"INV_DUP_DELTA_ORACLE: initial=100 final_after_2x_minus_10=(-?\d+)", r.stdout)
    final_val = int(m.group(1)) if m else None
    applied_twice = final_val == 80

    passed = r.returncode == 0 and alive and final_val in (80, 90)
    report.add(
        "EVB-INV-dup-delta-char",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "initial": 100,
            "final_after_2x_minus_10": final_val,
            "applied_twice_finding": applied_twice,
        },
        f"duplicate -10 delta applied {'2x (finding: non-idempotent)' if applied_twice else '1x'} -> final={final_val}",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died during inv-dup-delta"
    assert final_val in (80, 90), f"unexpected final value: {final_val}"


@pytest.mark.server
def test_inventory_order_and_stale_epoch_guard(inv_server, report):
    """Stale OwnershipEpoch (-30) is rejected and logged while current OwnershipEpoch (-15)
    applies, leaving 85 from initial 100."""
    r = _run_client(inv_server.port, "inv-order", timeout_ms=8000)
    time.sleep(2.5)  # wait for 2s spdlog flush
    alive = inv_server.proc.poll() is None
    log = inv_server.log_text()

    m = re.search(r"INV_ORDER_ORACLE: final_gold=(-?\d+)", r.stdout)
    final_gold = int(m.group(1)) if m else None
    stale_logged = bool(
        re.search(
            r"Rejected inventory change from player [0-9A-Fa-f]+ for actor [0-9A-Fa-f]+ at stale epoch \d+",
            log,
        )
    )

    passed = r.returncode == 0 and alive and final_gold == 85 and stale_logged
    report.add(
        "EVB-INV-order-stale-epoch",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "final_gold": final_gold,
            "stale_epoch_logged": stale_logged,
        },
        "stale-epoch -30 rejected, valid-epoch -15 applied -> final=85",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died during inv-order"
    assert final_gold == 85, f"expected final_gold=85, got {final_gold}"
    assert stale_logged, "expected stale-epoch rejection log line not found"


@pytest.mark.server
def test_inventory_disconnect_mid_sequence_keeps_server_alive(inv_server, report):
    """Abrupt disconnect right after sending RequestInventoryChanges leaves server alive
    and able to accept subsequent clients."""
    r = _run_client(inv_server.port, "inv-disconnect-mid", timeout_ms=8000)
    time.sleep(0.5)
    alive = inv_server.proc.poll() is None
    followup = _run_client(inv_server.port, "valid", timeout_ms=6000) if alive else None
    followup_ok = bool(followup and followup.returncode == 0)

    passed = r.returncode == 0 and alive and followup_ok
    report.add(
        "EVB-INV-disconnect-mid",
        "PASS" if passed else "FAIL",
        {"client_rc": r.returncode, "server_alive": alive, "followup_client_ok": followup_ok},
        "disconnect mid-sequence keeps server alive and accepting clients",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died after mid-sequence disconnect"
    assert followup_ok, "server stopped accepting valid clients after mid-sequence disconnect"


@pytest.mark.server
def test_duplicate_delta_with_operation_id_is_applied_once(inv_server, report):
    """With an OperationId the same -10 sent twice is applied once (final=90); without one (legacy) it still applies
    twice (final=80, covered by the characterization test above)."""
    r = subprocess.run(
        [str(HEADLESS), "--host", "127.0.0.1", "--port", str(inv_server.port), "--mode", "inv-dup-delta",
         "--timeout-ms", "8000", "--password", "", "--op-id", "777"],
        capture_output=True, text=True, timeout=60,
    )
    time.sleep(2.5)
    log = inv_server.log_text()
    m = re.search(r"INV_DUP_DELTA_ORACLE: initial=100 final_after_2x_minus_10=(-?\d+)", r.stdout)
    final_val = int(m.group(1)) if m else None
    report.add("EVB-INV-dup-delta-opid", "PASS" if final_val == 90 else "FAIL",
               {"final": final_val}, f"duplicate -10 with OperationId -> final={final_val}")
    assert r.returncode == 0, r.stdout
    assert final_val == 90, f"duplicate with OperationId must apply once, got {final_val}"
    assert "Ignored duplicate inventory operation 777" in log
