"""EVB-NET-06 offline tests for the deterministic channel and the authority-fence MODEL (not game code)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from lab.netsim import AuthorityFence, Channel, ChannelConfig, Event, run_scenario  # noqa: E402

LOSSY = ChannelConfig(latency_ms=50, jitter_ms=30, loss=0.1, duplicate=0.1, reorder=0.2)
SEEDS = (1, 7, 12345)


def test_same_seed_same_sequence():
    for seed in SEEDS:
        a = run_scenario(seed, LOSSY, handoff_at=200)
        b = run_scenario(seed, LOSSY, handoff_at=200)
        assert a["trace"] == b["trace"]
        assert a["channel"] == b["channel"]


def test_different_seed_differs():
    assert run_scenario(1, LOSSY)["trace"] != run_scenario(2, LOSSY)["trace"]


def test_loss_dup_reorder_observed():
    c = run_scenario(7, LOSSY, n=2000)["channel"]
    assert c.dropped_loss > 0 and c.duplicated > 0 and c.reordered > 0
    assert c.sent == 2000


def test_queue_limit_is_observable():
    ch = Channel(1, ChannelConfig(queue_limit=10, latency_ms=1000, jitter_ms=0))
    for i in range(100):
        ch.send(0.0, i)
    assert ch.in_flight() == 10
    assert ch.counters.dropped_queue == 90
    assert ch.counters.max_queue_depth == 10


def test_burst_disconnect_and_reconnect():
    ch = Channel(1, ChannelConfig(latency_ms=100, jitter_ms=0))
    for i in range(5):
        ch.send(0.0, i)
    assert ch.disconnect() == 5
    ch.send(10.0, 99)
    assert ch.advance(1000) == []
    assert ch.counters.dropped_disconnect == 6
    ch.reconnect()
    ch.send(20.0, 100)
    assert ch.advance(1000) == [100]


def test_fence_rejects_stale_and_duplicates():
    f = AuthorityFence()
    f.transfer(1, 7)
    assert f.apply(Event(1, 1, 7, 1, "a"))
    assert not f.apply(Event(1, 1, 7, 1, "a"))      # same id again
    f.transfer(1, 8)
    assert not f.apply(Event(2, 1, 7, 1, "old"))     # stale epoch
    assert not f.apply(Event(3, 1, 9, 2, "x"))       # wrong owner
    assert f.apply(Event(4, 1, 8, 2, "new"))
    assert f.state[1] == "new"
    assert (f.rejected_duplicate, f.rejected_stale, f.rejected_not_owner) == (1, 1, 1)


def test_fence_over_lossy_channel_never_applies_old_owner_after_handoff():
    for seed in SEEDS:
        r = run_scenario(seed, LOSSY, n=600, handoff_at=300)
        f = r["fence"]
        applied = [e for e, ok in r["trace"] if ok]
        assert len(applied) == len(set(applied)), "an id was applied twice"
        assert not any(e >= 100000 for e in applied), "old owner event accepted after handoff"
        assert f.rejected_stale > 0
        assert f.state[1] >= 0  # final value comes from the new owner (non-negative payloads)


def test_queue_limit_holds_under_duplication():
    cfg = ChannelConfig(latency_ms=100.0, jitter_ms=0.0, loss=0.0, duplicate=1.0, reorder=0.0, queue_limit=1)
    ch = Channel(3, cfg)
    for i in range(10):
        ch.send(0.0, i)
    assert ch.in_flight() <= 1
    c = ch.counters
    assert c.dropped_queue >= 9 and c.delivered + ch.in_flight() <= 1


def test_epoch_discipline_explicit_stale_and_new():
    """Events emitted before the handoff but delivered after are rejected; new-epoch events are applied."""
    for seed in SEEDS:
        r = run_scenario(seed, LOSSY, n=600, handoff_at=300)
        detail = r["detail"]
        for _id, ok, ev_epoch, fence_epoch in detail:
            if ok:
                assert ev_epoch == fence_epoch, "accepted an event whose epoch differs from the current epoch"
        late_old = [d for d in detail if d[2] == 1 and d[3] == 2]
        assert late_old, "scenario must deliver old-epoch events after the handoff"
        assert not any(d[1] for d in late_old)
        assert any(d[1] and d[2] == 2 for d in detail), "new-epoch event never applied"
