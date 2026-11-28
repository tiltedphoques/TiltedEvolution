# ADR-0002: Hybrid authority for shared state

Status: Proposed. Date: 2026-11-27.

## Context
The dedicated server cannot be assumed to execute the proprietary Creation Engine. Multiple clients may simulate divergent world state; purely relayed events are insufficient for some shared invariants.

## Options
- Full server simulation: costly engine reimplementation and semantic mismatch.
- Client-only authority: low integration cost but conflicting events and weak recovery.
- Hybrid: server arbitrates identity, ownership, sessions and supported shared operations; eligible clients perform engine-dependent simulation.

## Decision
Propose hybrid authority with versioned ownership and idempotent critical operations. Preserve local engine semantics; do not claim cheat-proof simulation. Do not persist arbitrary quest or engine state.

## Consequences and validation
More state and protocol complexity, migration and queue bounds required. Pilot one entity handoff and one shared item transaction; inject duplicates, stale owners, disconnect and restart. Reject unsafe state and disable pilot when invariants fail. Approval requires measured results and reviewed protocol contract.
