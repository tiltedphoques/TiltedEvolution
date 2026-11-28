# Development roadmap

Status: proposed, 2026-11-27. Milestones are gated by evidence, not calendar dates. No task below is claimed complete.

| Milestone | Scope | Exit gate | Depends on |
| --- | --- | --- | --- |
| 0.0.1 Foundation | Pin upstream, build, issue audit, CI review, baseline | Clean build on supported toolchain; two-client smoke test; baseline artifacts | — |
| 0.1 Stability | Crash diagnosis, lifetime, startup and disconnect fixes | P0 reproductions addressed or explicitly excluded; regression evidence | 0.0.1 |
| 0.2 Engine | Audit hooks and ABI; pilot EngineBridge | Pilot passes runtime validation; no new crash/perf regressions; ADR | 0.1 |
| 0.3 Network | Ownership revisions, reconnect, snapshots, protocol validation | Fault-injection matrix passes; bounded queues; compatibility negotiation | 0.1, 0.2 pilot |
| 0.4 World | Actor lifecycle, cell transitions, doors, containers, followers | No duplicates or missing actors in registered scenarios; handoff tests | 0.3 |
| 0.5 Quests | Shared-event coordinator and quest-specific adapters | Main campaign and selected high-risk quest tests pass | 0.4 |
| 0.6 Combat / inventory | Damage, effects, death and transactions | No duplicate/lost confirmed transfers; combat replay tests | 0.3, 0.4, 0.5 item rules |
| 0.7 Persistence | Checkpoints, journal and recovery | Crash/restart recovery and backup/restore drills pass | 0.5, 0.6 |
| 0.9 Public beta | UI, support profiles, documentation, community testing | Release candidate matrix passes; no known P0/P1 in supported scope | 0.7 |
| 1.0 Stable | Quality certification and packaging | Full [release gates](docs/TESTING.md#release-gates) met | 0.9 |

## Scope policy

P0: corruption, exploitable security issue, reproducible crash or unrecoverable progress loss. P1: critical desync, quest blocker or failure of core supported behavior. P2: limited-impact functional/performance bug. P3: polish or feature request. Severity and implementation priority may differ; assign both during triage.

No broad CommonLibSSE rewrite, transport replacement, new persistence format or mod API without a measured need and approved ADR. New features are deferred until relevant reliability gates pass. MMORPG scale, voice chat, alternate runtimes and full mod compatibility are not v1.0 requirements.

## Quality objectives

Relative to a measured v1.8.4 baseline: target at least 3× mean time between mod-attributable crashes (a 200% increase), 90% reduction in reproducible critical desync/blocker rates, 40% lower network overhead and 30% lower mod CPU overhead where feasible. These are aspirational targets, not claims; record workload, denominators and confidence. If baseline is zero or sample size is insufficient, report raw counts and exposure, not a percentage. See testing for hard release gates.

## Change control

Each milestone has an owner (to be assigned), linked backlog tasks, regression tests and a sign-off record. Move unfinished work forward rather than waive P0/P1 gates. Review scope after every release candidate. The initial backlog is in [BACKLOG.md](docs/BACKLOG.md).
