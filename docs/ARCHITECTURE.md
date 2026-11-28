# Architecture

Status: conceptual baseline + proposed target. This is not a full source-code audit. Paths and roles below are drawn from upstream documentation; inspect the pinned revision for exact contracts before changes.

## Current topology

```mermaid
flowchart TD
    G[Skyrim engine] <--> H[Client hooks and game types]
    H <--> C[Client services and systems]
    UI[CEF overlay / Angular UI] <--> C
    C <--> E[Shared message definitions]
    E <-->|Network| S[Dedicated server]
    L[Launcher and early loader] --> G
```

| Path | Role |
| --- | --- |
| `Code/client` | Engine integration and replication |
| `Code/client/Games`, `Services`, `Systems` | Engine-specific types/hooks; gameplay services; processing such as interpolation |
| `Code/server`, `Code/server_runner` | Server logic and executable host |
| `Code/encoding` | Shared messages and serialization |
| `Code/base`, `Code/common`, `Code/components` | Shared infrastructure and components |
| `Code/immersive_launcher`, `Code/immersive_elf` | Startup and early loading |
| `Code/tp_process`, `Code/skyrim_ui` | Overlay process and UI |
| `Code/tests` | Existing tests |
| `GameFiles`, `Libraries`, `Tools` | Game assets, external libraries, development tools |

## Target topology (proposed)

```mermaid
flowchart TD
    G[Creation Engine] <--> B[EngineBridge / validated hooks]
    B <--> C[Client gameplay services]
    D[Diagnostics and lifecycle guards] -.-> B
    D -.-> C
    C <--> N[NetSync / versioned messages]
    N <-->|Session transport| S[Server coordination]
    S --> A[Authority and ownership registry]
    S --> Q[Quest / inventory coordination]
    S --> P[Optional persistence journal]
    D -.-> S
```

EngineBridge: isolate runtime-specific assumptions, verify relocation and thread context, resolve references at use time. Start with one high-risk hook family, retain existing path as fallback only if safe. CommonLibSSE is a candidate; no dependency migration is approved yet.

Stability Core: lifecycle guards, bounded work queues, diagnostics and explicit failure handling across existing services. It is a cross-cutting responsibility, not a mandatory new global singleton.

NetSync: extend existing transport and serialization with versioned operations, ownership epochs, bounded snapshots and idempotent critical events. See [NETWORK.md](NETWORK.md).

Quest Engine: coordinate shared progress; separate personal quests; map a quest-specific event to validated local actions. Never assume stage equality implies equivalent script, alias or scene state. Unknown quest transitions fail closed or remain manual, with clear diagnostics. Do not bulk replay SetStage on reconnect.

Inventory Transactions: server validates shared item moves, source/destination revisions, identity and quantities; clients apply only committed effects and acknowledge. Local inventory and save data are not overwritten wholesale. Preserve enchantments, ownership and quest-item constraints through explicit supported schemas.

World / AI Authority: an eligible loaded client simulates engine-dependent NPCs and physics; server arbitrates ownership and shared state. Transfer with epoch fencing and timeout; no client may publish authoritative updates after losing ownership. Track dynamic IDs separately from local FormIDs; do not persist raw pointers.

Persistence / Recovery: consider SQLite and a bounded event journal only after protocol semantics stabilize. Server stores approved shared fields and committed operations, not entire Creation Engine state. Version schema, coordinate checkpoints with client save markers and test rollback. Never automatically delete or overwrite original saves.

## Responsibility boundaries

| Domain | Proposed authority | Failure policy |
| --- | --- | --- |
| Player input/motion | Client prediction; server validates envelope | Drop invalid update, reconcile remote view |
| NPC behavior/physics | Eligible client with server lease | Fence old owner, snapshot/handoff |
| Shared inventory and item identity | Server | Reject conflict, reconcile from committed state |
| Shared quest events | Server ordering; client engine execution | Mark divergence, stop unsafe replay |
| Personal quest state | Local client | Do not force synchronization |
| Time/weather | Server policy with local application | Resync on cell/session change |
| Sessions/permissions | Server | Reject unauthorized or stale events |

## Non-functional constraints

Do not block engine tick on network or storage I/O. Marshal engine calls to their verified execution context. Bound queue lengths, snapshot size, entity count and diagnostic cardinality. Keep protocol parsing independent of engine pointers. Keep UI out of authoritative gameplay logic. Instrument before optimizing. Prefer incremental modifications and feature flags with tested disable paths.

## Decisions

Record alternatives, tradeoffs, migration plan and validation evidence using [ADR template](adr/0000-template.md). [ADR-0001](adr/0001-incremental-fork.md) is the proposed baseline decision; [ADR-0002](adr/0002-hybrid-authority.md) records the proposed authority model.
