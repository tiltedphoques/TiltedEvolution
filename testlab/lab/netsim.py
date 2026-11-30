"""EVB-NET-06: deterministic network channel simulator and authority-fence reference MODEL.

Pure Python, no game code. Everything is driven by one seeded RNG and a virtual clock, so the same seed and the
same inputs always give the same delivery sequence. The AuthorityFence is a MODEL of the intended rule (owner +
epoch + idempotent ids); it is NOT the game's implementation and proves nothing about the game.
"""
from __future__ import annotations

import heapq
import random
from dataclasses import dataclass, field
from typing import Any, List, Optional, Tuple


@dataclass
class ChannelConfig:
    latency_ms: float = 40.0
    jitter_ms: float = 10.0
    loss: float = 0.0          # probability a packet is dropped
    duplicate: float = 0.0     # probability a packet is delivered twice
    reorder: float = 0.0       # probability a packet gets extra delay (arrives after later ones)
    reorder_extra_ms: float = 80.0
    queue_limit: int = 1024    # max packets in flight; excess is dropped and counted


@dataclass
class Counters:
    sent: int = 0
    delivered: int = 0
    dropped_loss: int = 0
    dropped_queue: int = 0
    dropped_disconnect: int = 0
    duplicated: int = 0
    reordered: int = 0
    max_queue_depth: int = 0


class Channel:
    """One-way lossy channel. send() at virtual time t, advance(t) returns packets due by t, in order."""

    def __init__(self, seed: int, config: Optional[ChannelConfig] = None):
        self.cfg = config or ChannelConfig()
        self._rng = random.Random(seed)
        self._heap: List[Tuple[float, int, Any]] = []
        self._tie = 0
        self.connected = True
        self.counters = Counters()

    def _push(self, due: float, payload: Any) -> None:
        self._tie += 1
        heapq.heappush(self._heap, (due, self._tie, payload))
        self.counters.max_queue_depth = max(self.counters.max_queue_depth, len(self._heap))

    def send(self, now_ms: float, payload: Any) -> None:
        c, cfg, r = self.counters, self.cfg, self._rng
        c.sent += 1
        # Draw every random number unconditionally so the stream does not depend on earlier outcomes' branches.
        u_loss, u_dup, u_reo = r.random(), r.random(), r.random()
        jit = r.uniform(-cfg.jitter_ms, cfg.jitter_ms)
        if not self.connected:
            c.dropped_disconnect += 1
            return
        if u_loss < cfg.loss:
            c.dropped_loss += 1
            return
        if len(self._heap) >= cfg.queue_limit:
            c.dropped_queue += 1
            return
        due = now_ms + max(0.0, cfg.latency_ms + jit)
        if u_reo < cfg.reorder:
            # NOTE: counts an injected extra delay, not an observed overtaking (see EVB-NET-06 limits).
            due += cfg.reorder_extra_ms
            c.reordered += 1
        self._push(due, payload)
        if u_dup < cfg.duplicate:
            # A duplicate also needs a queue slot; the limit must hold under duplication.
            if len(self._heap) >= cfg.queue_limit:
                c.dropped_queue += 1
            else:
                c.duplicated += 1
                self._push(due + 1.0, payload)

    def disconnect(self, drop_in_flight: bool = True) -> int:
        """Burst disconnect. Returns how many in-flight packets were lost."""
        self.connected = False
        lost = 0
        if drop_in_flight:
            lost = len(self._heap)
            self._heap.clear()
            self.counters.dropped_disconnect += lost
        return lost

    def reconnect(self) -> None:
        self.connected = True

    def advance(self, now_ms: float) -> List[Any]:
        out = []
        while self._heap and self._heap[0][0] <= now_ms:
            out.append(heapq.heappop(self._heap)[2])
            self.counters.delivered += 1
        return out

    def in_flight(self) -> int:
        return len(self._heap)


@dataclass
class Event:
    event_id: int
    entity: int
    owner: int
    epoch: int
    value: Any = None


@dataclass
class AuthorityFence:
    """MODEL of the rule: accept an event only from the current owner at the current epoch, apply each id once."""
    owners: dict = field(default_factory=dict)   # entity -> (owner, epoch)
    seen: set = field(default_factory=set)
    state: dict = field(default_factory=dict)
    accepted: int = 0
    rejected_stale: int = 0
    rejected_not_owner: int = 0
    rejected_duplicate: int = 0

    def transfer(self, entity: int, new_owner: int) -> int:
        _, epoch = self.owners.get(entity, (None, 0))
        self.owners[entity] = (new_owner, epoch + 1)
        return epoch + 1

    def apply(self, ev: Event) -> bool:
        if ev.event_id in self.seen:
            self.rejected_duplicate += 1
            return False
        owner, epoch = self.owners.get(ev.entity, (None, 0))
        if ev.epoch < epoch:
            self.rejected_stale += 1
            return False
        if ev.owner != owner or ev.epoch != epoch:
            self.rejected_not_owner += 1
            return False
        self.seen.add(ev.event_id)
        self.state[ev.entity] = ev.value
        self.accepted += 1
        return True


def run_scenario(seed: int, cfg: ChannelConfig, n: int = 500, interval_ms: float = 10.0,
                 handoff_at: Optional[int] = None) -> dict:
    """Entity 1 is owned by client 7 (epoch 1) and sends n updates. Optionally ownership moves to client 8 at
    event index handoff_at while old owner's packets are still in flight. Returns trace and counters."""
    ch = Channel(seed, cfg)
    fence = AuthorityFence()
    fence.transfer(1, 7)
    trace = []
    detail = []  # (event_id, accepted, event_epoch, fence_epoch_at_delivery)
    t = 0.0
    owner, epoch = 7, 1
    for i in range(n):
        if handoff_at is not None and i == handoff_at:
            epoch = fence.transfer(1, 8)
            owner = 8
        # a lagging old owner keeps sending with its old epoch for a while after the handoff
        ch.send(t, Event(i, 1, owner, epoch, i))
        if handoff_at is not None and i >= handoff_at and i % 3 == 0:
            ch.send(t, Event(100000 + i, 1, 7, 1, -i))
        t += interval_ms
        for ev in ch.advance(t):
            fe = fence.owners[1][1]
            ok = fence.apply(ev)
            trace.append((ev.event_id, ok))
            detail.append((ev.event_id, ok, ev.epoch, fe))
    for ev in ch.advance(t + 10_000):
        fe = fence.owners[1][1]
        ok = fence.apply(ev)
        trace.append((ev.event_id, ok))
        detail.append((ev.event_id, ok, ev.epoch, fe))
    return {"trace": trace, "detail": detail, "channel": ch.counters, "fence": fence}
