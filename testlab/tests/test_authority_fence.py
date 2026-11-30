"""Server authority-fence regressions (NET-02), driven by testlab/headless on loopback.

Verifies the server-side authority and deduplication guards in Code/server/Services/CharacterService.cpp:
1. RequestOwnershipTransfer with a non-existent ServerId or obsolete/wrong OwnershipEpoch is
   ignored without crashing or changing ownership (verified via server debug log).
2. Replaying a duplicate AssignCharacterRequest (for an NPC or player) does not duplicate
   the entity or emit duplicate CharacterSpawnRequest broadcasts.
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
BUILD_HINT = "build testlab/headless first"


def _client_args(port: int, mode: str, timeout_ms: int, password: str = "") -> list[str]:
    return [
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
    ]


def _run_client(port: int, mode: str, timeout_ms: int = 8000, password: str = "") -> subprocess.CompletedProcess:
    return subprocess.run(
        _client_args(port, mode, timeout_ms, password=password),
        capture_output=True,
        text=True,
        timeout=30,
    )


@pytest.fixture
def debug_server(run_dir):
    if not HEADLESS.exists():
        pytest.skip(f"BLOCKED: headless client not built ({BUILD_HINT})")
    srv = DedicatedServer(run_dir / "server-auth-fence", extra={"General": {"sLogLevel": "debug"}})
    srv.password = ""
    srv.start()
    yield srv
    srv.stop()


@pytest.mark.server
def test_ownership_transfer_rejects_missing_server_id_and_stale_epoch(debug_server, report):
    """NET-02 (1): RequestOwnershipTransfer with missing ServerId or mismatched OwnershipEpoch
    is ignored without crashing or changing ownership."""
    r = _run_client(debug_server.port, "stale-ownership", timeout_ms=8000)
    time.sleep(2.5)  # the server flushes its log every 2 s
    alive = debug_server.proc.poll() is None
    log = debug_server.log_text()

    missing_logged = bool(re.search(r"Ignored ownership release from player [0-9A-Fa-f]+ for missing actor DEADBEEF", log))
    epoch_logged = bool(
        re.search(
            r"Ignored ownership release from player [0-9A-Fa-f]+ for actor [0-9A-Fa-f]+; "
            r"current owner is [0-9A-Fa-f]+ and requested epoch \d+ does not match \d+",
            log,
        )
    )
    followup = _run_client(debug_server.port, "valid", timeout_ms=6000) if alive else None
    followup_ok = bool(followup and followup.returncode == 0)

    passed = r.returncode == 0 and alive and missing_logged and epoch_logged and followup_ok
    report.add(
        "NET-02-stale-ownership-epoch",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "missing_actor_logged": missing_logged,
            "epoch_mismatch_logged": epoch_logged,
            "followup_client_ok": followup_ok,
        },
        "RequestOwnershipTransfer with missing ServerId and wrong OwnershipEpoch",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died after invalid RequestOwnershipTransfer"
    assert missing_logged, "expected missing-actor debug log line not found"
    assert epoch_logged, "expected epoch-mismatch debug log line not found"
    assert followup_ok, "server stopped accepting valid clients"


@pytest.mark.server
def test_duplicate_assign_character_does_not_duplicate_npc_entity(debug_server, report):
    """NET-02 (2a): Replaying the same NPC AssignCharacterRequest returns the existing ServerId
    and logs 'is already managed' without creating a second entity."""
    r = _run_client(debug_server.port, "dup-assign-npc", timeout_ms=8000)
    time.sleep(2.5)  # the server flushes its log every 2 s

    alive = debug_server.proc.poll() is None
    log = debug_server.log_text()

    server_ids = re.findall(r"AssignCharacterResponse: Cookie=\d+ ServerId=(\d+)", r.stdout)
    already_managed = "FormId: 0:22345 is already managed" in log
    created_count = len(re.findall(r"FormId: 0:22345 - NpcId: 0:6789 assigned to", log))
    followup = _run_client(debug_server.port, "valid", timeout_ms=6000) if alive else None
    followup_ok = bool(followup and followup.returncode == 0)

    passed = (
        r.returncode == 0
        and alive
        and len(server_ids) == 2
        and server_ids[0] == server_ids[1]
        and already_managed
        and created_count == 1
        and followup_ok
    )
    report.add(
        "NET-02-dup-assign-npc",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "server_ids": server_ids,
            "already_managed_logged": already_managed,
            "created_count": created_count,
            "followup_client_ok": followup_ok,
        },
        "duplicate NPC AssignCharacterRequest returns same ServerId without duplicating entity",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died after duplicate NPC AssignCharacterRequest"
    assert len(server_ids) == 2 and server_ids[0] == server_ids[1], f"unexpected ServerIds: {server_ids}"
    assert already_managed, "expected 'is already managed' log line not found"
    assert created_count == 1, f"expected 1 entity creation, saw {created_count}"
    assert followup_ok, "server stopped accepting valid clients"


@pytest.mark.server
def test_duplicate_assign_player_does_not_duplicate_player_entity(debug_server, report):
    """NET-02 (2b): Replaying the player AssignCharacterRequest (0:14) is rejected with a warning
    and does not create a second player entity."""
    r = _run_client(debug_server.port, "dup-assign-player", timeout_ms=8000)
    time.sleep(2.5)  # the server flushes its log every 2 s
    alive = debug_server.proc.poll() is None
    log = debug_server.log_text()

    warn_logged = bool(re.search(r"Player [0-9A-Fa-f]+ sent duplicate player AssignCharacterRequest", log))
    created_count = len(re.findall(r"FormId: 0:14 - NpcId: 0:0 assigned to", log))
    followup = _run_client(debug_server.port, "valid", timeout_ms=6000) if alive else None
    followup_ok = bool(followup and followup.returncode == 0)

    passed = r.returncode == 0 and alive and warn_logged and created_count == 1 and followup_ok
    report.add(
        "NET-02-dup-assign-player",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "duplicate_player_warn_logged": warn_logged,
            "created_count": created_count,
            "followup_client_ok": followup_ok,
        },
        "duplicate player AssignCharacterRequest does not duplicate player entity",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died after duplicate player AssignCharacterRequest"
    assert warn_logged, "expected duplicate player warning log line not found"
    assert created_count == 1, f"expected 1 player entity creation, saw {created_count}"
    assert followup_ok, "server stopped accepting valid clients"


@pytest.mark.server
def test_duplicate_dynamic_assign_adopts_existing_entity(debug_server, report):
    """STAB-5 (Dragon Rising duplicates): a script-created (temporary) actor that registers again
    from the same client with the same local ref id and NPC base must adopt the existing server
    entity instead of creating a second one. Old replicas of a re-created dynamic actor were the
    source of duplicated guards in the 2026-11-29 session."""
    r = _run_client(debug_server.port, "dup-assign-dynamic", timeout_ms=8000)
    time.sleep(2.5)  # the server flushes its log every 2 s

    alive = debug_server.proc.poll() is None
    log = debug_server.log_text()

    server_ids = re.findall(r"AssignCharacterResponse: Cookie=\d+ ServerId=(\d+)", r.stdout)
    created_count = len(re.findall(r"FormId: ffffffff:ef0 - NpcId: 0:aa901 assigned to", log))
    adopted = bool(re.search(r"Adopted dynamic actor [0-9A-Fa-f]+ for player [0-9A-Fa-f]+ \(local ref EF0", log))
    followup = _run_client(debug_server.port, "valid", timeout_ms=6000) if alive else None
    followup_ok = bool(followup and followup.returncode == 0)

    passed = (
        r.returncode == 0
        and alive
        and len(server_ids) == 2
        and server_ids[0] == server_ids[1]
        and created_count == 1
        and adopted
        and followup_ok
    )
    report.add(
        "STAB-5-dup-assign-dynamic",
        "PASS" if passed else "FAIL",
        {
            "client_rc": r.returncode,
            "server_alive": alive,
            "server_ids": server_ids,
            "created_count": created_count,
            "adopted_logged": adopted,
            "followup_client_ok": followup_ok,
        },
        "re-registering the same dynamic actor returns the same ServerId (no second entity)",
    )
    assert r.returncode == 0, f"headless client failed: {r.stdout}\n{r.stderr}"
    assert alive, "server died after duplicate dynamic AssignCharacterRequest"
    assert len(server_ids) == 2 and server_ids[0] == server_ids[1], f"unexpected ServerIds: {server_ids}"
    assert created_count == 1, f"expected 1 entity creation, saw {created_count}"
    assert adopted, "expected 'Adopted dynamic actor' log line not found"
    assert followup_ok, "server stopped accepting valid clients"


@pytest.mark.server
def test_dynamic_ref_reused_for_different_npc_creates_new_entity(debug_server, report):
    """STAB-33 identity audit: the same local ref id registered again for a DIFFERENT NPC base must be a new
    entity (the creator reused the id for another actor); adoption must key on the NPC base too."""
    r = _run_client(debug_server.port, "dyn-diff-base", timeout_ms=8000)
    time.sleep(2.5)
    log = debug_server.log_text()
    ids = re.findall(r"AssignCharacterResponse: Cookie=\d+ ServerId=(\d+)", r.stdout)
    adopted = bool(re.search(r"Adopted dynamic actor", log))
    passed = r.returncode == 0 and len(ids) == 2 and ids[0] != ids[1] and not adopted
    report.add("STAB-33-ref-reuse-different-npc", "PASS" if passed else "FAIL",
               {"client_rc": r.returncode, "server_ids": ids, "adopted_logged": adopted},
               "same local ref + different NPC base -> distinct entities, no adoption")
    assert r.returncode == 0, f"{r.stdout}\n{r.stderr}"
    assert len(ids) == 2 and ids[0] != ids[1], ids
    assert not adopted, "must not adopt when the NPC base differs"


@pytest.mark.server
def test_dynamic_ref_after_reconnect_is_a_new_entity(debug_server, report):
    """STAB-33 identity audit: a reconnect is a new player identity; the same local ref registered by it must not
    adopt the previous session's entity (the old session's actors are not the new client's live references)."""
    r1 = _run_client(debug_server.port, "dyn-register-once", timeout_ms=8000)
    time.sleep(1.0)
    r2 = _run_client(debug_server.port, "dyn-register-once", timeout_ms=8000)
    time.sleep(2.5)
    log = debug_server.log_text()
    ids = re.findall(r"AssignCharacterResponse: Cookie=\d+ ServerId=(\d+)", r1.stdout + r2.stdout)
    created = len(re.findall(r"FormId: ffffffff:ef0 - NpcId: 0:aa901 assigned to", log))
    adopted = bool(re.search(r"Adopted dynamic actor", log))
    passed = r1.returncode == 0 and r2.returncode == 0 and created == 2 and not adopted
    report.add("STAB-33-reconnect-new-identity", "PASS" if passed else "FAIL",
               {"rc": [r1.returncode, r2.returncode], "server_ids": ids, "created": created, "adopted_logged": adopted},
               "reconnect registers the same dynamic ref as a new entity")
    assert r1.returncode == 0 and r2.returncode == 0, f"{r1.stdout}\n{r2.stdout}"
    assert created == 2, f"expected 2 creations, saw {created}"
    assert not adopted, "reconnect must not adopt the previous session's entity"


@pytest.mark.server
def test_stale_epoch_weapon_and_action_events_are_rejected(debug_server, report):
    """STAB-32 / protocol v3 audit: for a negotiated v3 peer the epoch is REQUIRED. Stale, zero and omitted epochs are
    rejected (omitting must not bypass the check); only the current epoch is applied."""
    r = _run_client(debug_server.port, "stale-epoch-events", timeout_ms=9000)
    time.sleep(2.5)
    log = debug_server.log_text()
    alive = debug_server.proc.poll() is None

    stale = len(re.findall(r"Rejected weapon drawn update for actor [0-9a-f]+ at stale epoch \d+ \(current \d+\)", log))
    missing = len(re.findall(r"Rejected weapon drawn update for actor [0-9a-f]+: missing ownership epoch from a v3 peer", log))
    zero = len(re.findall(r"Rejected weapon drawn update for actor [0-9a-f]+: invalid ownership epoch 0", log))
    applied = len(re.findall(r"Updating weapon drawn state [0-9a-f]+:(?:1|true)", log))
    applied_false = len(re.findall(r"Updating weapon drawn state [0-9a-f]+:(?:0|false)", log))
    action_stale = len(re.findall(r"sent 1 action\(s\) for [0-9a-f]+ at stale epoch \d+ \(current \d+\); dropped", log))
    action_missing = len(re.findall(r"sent 1 action\(s\) for [0-9a-f]+ without an ownership epoch \(v3 peer\); dropped", log))

    passed = (r.returncode == 0 and alive and stale == 1 and missing == 1 and zero == 1 and applied == 1 and applied_false == 0
              and action_stale == 1 and action_missing == 1)
    report.add("STAB-32-v3-epoch-required", "PASS" if passed else "FAIL",
               {"client_rc": r.returncode, "server_alive": alive, "stale": stale, "missing": missing, "zero": zero, "applied": applied,
                "applied_false": applied_false, "action_stale": action_stale, "action_missing": action_missing},
               "v3 peer: stale, zero and omitted epochs rejected; current applied")
    assert r.returncode == 0, f"{r.stdout}\n{r.stderr}"
    assert alive
    assert stale == 1 and missing == 1 and zero == 1, (stale, missing, zero)
    assert applied == 1 and applied_false == 0, "only the current-epoch request may be applied"
    assert action_stale == 1 and action_missing == 1, (action_stale, action_missing)


@pytest.mark.server
def test_legacy_peer_epoch_policy_is_explicit(debug_server, report):
    """Compatibility policy: a peer that negotiated no ownership-epoch capability (legacy) is accepted on the owner
    check alone, but an epoch it does send is still validated."""
    r = _run_client(debug_server.port, "legacy-epoch-events", timeout_ms=9000)
    time.sleep(2.5)
    log = debug_server.log_text()
    alive = debug_server.proc.poll() is None
    omitted_applied = len(re.findall(r"Updating weapon drawn state [0-9a-f]+:(?:0|false)", log))
    stale_rejected = len(re.findall(r"Rejected weapon drawn update for actor [0-9a-f]+ at stale epoch", log))
    missing_rejected = len(re.findall(r"missing ownership epoch from a v3 peer", log))
    capability = bool(re.search(r"protocol 0 capabilities 0x0 negotiated 0x0", log))
    passed = r.returncode == 0 and alive and omitted_applied == 1 and stale_rejected == 1 and missing_rejected == 0 and capability
    report.add("STAB-32-legacy-epoch-policy", "PASS" if passed else "FAIL",
               {"client_rc": r.returncode, "omitted_applied": omitted_applied, "stale_rejected": stale_rejected,
                "missing_rejected": missing_rejected, "legacy_handshake_logged": capability},
               "legacy peer: omitted epoch accepted (owner check), provided stale epoch rejected")
    assert r.returncode == 0, f"{r.stdout}\n{r.stderr}"
    assert alive
    assert capability, "the legacy handshake must negotiate no capabilities"
    assert omitted_applied == 1 and stale_rejected == 1 and missing_rejected == 0, (omitted_applied, stale_rejected, missing_rejected)
