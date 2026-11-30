"""QER pilot (MQ104 quest-created actors): canonical identity (quest, alias, instance, generation), driven by the headless
client on loopback. Several clients that run the same quest alias fill must map to ONE server entity; different aliases,
forged provenance, quest restarts and respawns must NOT be merged."""
import re
import subprocess
import time
from pathlib import Path

import pytest

from lab.server import DedicatedServer

HEADLESS = (Path(__file__).resolve().parents[1] / "headless" / "build" / "windows" / "x64" / "releasedbg" / "everbound_headless.exe")
RESP = re.compile(r"AssignCharacterResponse: Cookie=(\d+) ServerId=(\d+) OwnershipEpoch=(\d+) Owner=(\d)")


def _args(port, mode, timeout_ms):
    return [str(HEADLESS), "--host", "127.0.0.1", "--port", str(port), "--mode", mode, "--timeout-ms", str(timeout_ms), "--password", ""]


def _run(port, mode, timeout_ms=8000):
    return subprocess.run(_args(port, mode, timeout_ms), capture_output=True, text=True, timeout=40)


def _responses(out):
    return [(int(c), int(s), int(e), int(o)) for c, s, e, o in RESP.findall(out)]


@pytest.fixture
def qer_server(run_dir):
    if not HEADLESS.exists():
        pytest.skip("BLOCKED: headless client not built (xmake -P testlab/headless)")
    srv = DedicatedServer(run_dir / "server-qer", extra={"General": {"sLogLevel": "debug"}})
    srv.password = ""
    srv.start()
    yield srv
    srv.stop()


def _hold(port, mode):
    p = subprocess.Popen(_args(port, mode, 14000), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    time.sleep(2.0)  # let it register
    return p


def _finish(p):
    try:
        out, _ = p.communicate(timeout=30)
    except subprocess.TimeoutExpired:
        p.kill()
        out, _ = p.communicate()
    return out


@pytest.mark.server
def test_same_alias_on_two_clients_is_one_entity(qer_server, report):
    a = _hold(qer_server.port, "qer-hold:25:ef0:a27cc")
    b = _run(qer_server.port, "qer-reg:25:123:a27cc")
    out_a = _finish(a)
    ra, rb = _responses(out_a), _responses(b.stdout)
    time.sleep(2.5)
    passed = len(ra) == 1 and len(rb) == 1 and ra[0][1] == rb[0][1] and ra[0][3] == 1 and rb[0][3] == 0
    report.add("QER-same-alias-two-clients", "PASS" if passed else "FAIL", {"a": ra, "b": rb},
               "the second client adopts the canonical entity as a replica holder (Owner=0)")
    assert len(ra) == 1 and len(rb) == 1, (out_a, b.stdout)
    assert ra[0][1] == rb[0][1], "both clients must map to the same server entity"
    assert ra[0][3] == 1 and rb[0][3] == 0, "first registrant owns, second adopts"


@pytest.mark.server
def test_different_aliases_sharing_an_npc_base_stay_distinct(qer_server, report):
    a = _hold(qer_server.port, "qer-hold:25:ef0:a27cc")  # Soldier1
    b = _run(qer_server.port, "qer-reg:44:ef1:a27cc")  # Soldier6 shares the base 0xA27CC
    out_a = _finish(a)
    ra, rb = _responses(out_a), _responses(b.stdout)
    passed = len(ra) == 1 and len(rb) == 1 and ra[0][1] != rb[0][1] and rb[0][3] == 1
    report.add("QER-different-aliases-same-base", "PASS" if passed else "FAIL", {"a": ra, "b": rb}, "aliases are never merged by NPC base")
    assert passed, (ra, rb)


@pytest.mark.server
def test_forged_alias_provenance_is_ignored(qer_server, report):
    a = _hold(qer_server.port, "qer-hold:999:ef0:a27cc")
    b = _run(qer_server.port, "qer-reg:999:123:a27cc")
    out_a = _finish(a)
    ra, rb = _responses(out_a), _responses(b.stdout)
    time.sleep(2.5)
    log = qer_server.log_text()
    ignored = len(re.findall(r"Ignored unverified quest provenance", log))
    passed = len(ra) == 1 and len(rb) == 1 and ra[0][1] != rb[0][1] and rb[0][3] == 1 and ignored >= 2
    report.add("QER-forged-alias", "PASS" if passed else "FAIL", {"a": ra, "b": rb, "ignored": ignored}, "unknown alias gives no canonical identity")
    assert passed, (ra, rb, ignored)


@pytest.mark.server
def test_local_ref_reuse_for_another_alias_is_not_adopted(qer_server, report):
    a = _hold(qer_server.port, "qer-hold:25:ef0:a27cc")
    b = _run(qer_server.port, "qer-reg:30:ef0:a4a3b")  # same local ref id EF0 on another client, other alias and base
    out_a = _finish(a)
    ra, rb = _responses(out_a), _responses(b.stdout)
    passed = len(ra) == 1 and len(rb) == 1 and ra[0][1] != rb[0][1] and rb[0][3] == 1
    report.add("QER-local-ref-reuse", "PASS" if passed else "FAIL", {"a": ra, "b": rb}, "dynamic FormID reuse is never an identity")
    assert passed, (ra, rb)


@pytest.mark.server
def test_quest_restart_opens_a_new_instance(qer_server, report):
    r = _run(qer_server.port, "qer-restart:25:ef0:a27cc", timeout_ms=12000)
    rs = _responses(r.stdout)
    # 1st (pending run 1) and 2nd (run 1 started) are the same actor; 3rd (after the stop: run 2) is a new entity.
    passed = r.returncode == 0 and len(rs) == 3 and rs[0][1] == rs[1][1] and rs[2][1] != rs[0][1]
    report.add("QER-quest-restart", "PASS" if passed else "FAIL", {"responses": rs}, "a restarted quest never reuses the previous run's entity")
    assert r.returncode == 0, r.stdout
    assert len(rs) == 3, r.stdout
    assert rs[0][1] == rs[1][1], "pre-start registration and the same run must map to one entity"
    assert rs[2][1] != rs[0][1], "a new quest instance must create a new entity"


@pytest.mark.server
def test_respawn_after_death_starts_a_new_generation(qer_server, report):
    r = _run(qer_server.port, "qer-respawn:25:ef0:a27cc", timeout_ms=10000)
    rs = _responses(r.stdout)
    time.sleep(2.5)
    log = qer_server.log_text()
    respawned = bool(re.search(r"Quest alias Soldier1 \(25\) respawned", log))
    passed = r.returncode == 0 and len(rs) == 2 and rs[0][1] != rs[1][1] and respawned
    report.add("QER-respawn-generation", "PASS" if passed else "FAIL", {"responses": rs, "respawn_logged": respawned}, "a dead alias actor respawned by the quest is a new generation")
    assert passed, (rs, respawned)


@pytest.mark.server
def test_reconnect_after_entity_removal_creates_a_fresh_owner(qer_server, report):
    first = _run(qer_server.port, "qer-reg:25:ef0:a27cc")
    time.sleep(1.0)
    second = _run(qer_server.port, "qer-reg:25:ef0:a27cc")
    r1, r2 = _responses(first.stdout), _responses(second.stdout)
    passed = len(r1) == 1 and len(r2) == 1 and r1[0][3] == 1 and r2[0][3] == 1
    report.add("QER-reconnect", "PASS" if passed else "FAIL", {"first": r1, "second": r2}, "after the only owner left, a reconnect registers as owner again")
    assert passed, (r1, r2)
