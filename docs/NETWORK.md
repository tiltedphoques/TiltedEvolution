# Networking and recovery contracts

Proposed design, not an implemented wire format. Audit `Code/encoding`, server and client services first; reuse existing mechanisms where they satisfy these contracts. Do not change protocol compatibility without a versioned migration.

## Session state machine

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Handshake
    Handshake --> Syncing: compatible
    Handshake --> Disconnected: rejected
    Syncing --> Active: snapshot validated
    Active --> Recovering: timeout or divergence
    Recovering --> Syncing: resume accepted
    Recovering --> Disconnected: expired or unsafe
    Active --> Disconnected: leave
    Syncing --> Disconnected: invalid snapshot
```

Handshake negotiates protocol version, game runtime, required capabilities and mod policy. Reject incompatible peers with actionable reasons; do not downgrade silently. Authentication and authorization must be distinct; bind operations to a server-side session and group membership. Disconnect cancels pending local work or marks it unresolved; never grant success without confirmation.

## Replication classes

| Class | Examples | Semantics |
| --- | --- | --- |
| Ephemeral | Movement, animation samples | Sequenced, coalescible, newest valid state wins |
| Critical | Item transfer, quest event, ownership handoff | Reliable delivery plus application-level deduplication and acknowledgement |
| Snapshot | Authoritative shared state at revision R | Bounded, versioned, validated; apply only when consistent |
| Control | Join, leave, permissions, capability | Reliable, authenticated as applicable, rate limited |

Proposed logical envelope: protocol version, message type, session ID, stream sequence, payload length; critical messages additionally carry operation ID and entity revision/epoch as applicable. Define integer widths, max sizes and encoding rules in a separate reviewed wire specification after auditing upstream. No binary layout is implied here.

## Ownership transfer

Server assigns entity network ID, owner session and monotonically increasing epoch. Handoff: freeze or fence previous epoch, obtain a validated state snapshot where possible, choose eligible new owner, publish new epoch, then resume. Reject stale updates even if sender reconnects. If owner disappears, expire lease and use last trusted snapshot or mark entity unavailable. Never allow two valid owners for the same entity simultaneously. Define ID reuse and wrap behavior before implementation.

## Reliable operations

Use operation IDs scoped to session/campaign with a defined retention window. Server verifies authorization, expected revision and preconditions, commits exactly one logical effect, returns result and new revision. Duplicate requests return prior result, not a second effect. Transport reliability alone is insufficient. After timeout, query operation status rather than blindly reapply. A durable confirmation must not be sent before the durable commit when persistence is enabled.

## Reconnection

Server issues a bounded resume capability with expiry; validate campaign and identity. Client reports last acknowledged revision. Send missing operations only if retention and compatibility allow; otherwise send a full supported-state snapshot. Buffer newer updates with strict limits, validate snapshot, apply on appropriate engine thread, acknowledge revision, then resume. On mismatch, stop affected shared operations and offer diagnostics; never forcibly repair arbitrary quest scripts or overwrite a save.

## Fault handling

Test packet delay, loss, duplicates, reorder, disconnect at every transaction step, stale ownership, malformed payload, server restart and slow clients. Measure bandwidth per client, queue backlog, p95 update age, operation latency and resync rates. Prefer improvements to current transport; replacement requires profiling and an ADR.
