# ADR-0001: Incremental fork from a pinned upstream baseline

Status: Proposed. Date: 2026-11-27.

## Context
The upstream engine integration is complex and recent releases already fix several important problems. Rewriting before reproducing the current behavior would hide regressions.

## Options
- Rewrite client/server: maximal freedom but high reverse-engineering cost, compatibility risk and long time without a testable product.
- Follow moving upstream dev: early fixes but unstable baseline for measurement.
- Pin v1.8.4 and selectively merge upstream: reproducible comparison and preserved functionality, at cost of integration work.

## Decision
Propose the third option. Keep C++20, xmake, existing runtime identifiers and upstream history. Introduce new abstractions only when measured or justified by a reproduced problem. Review CommonLibSSE in a separate ADR after a pilot.

## Validation
Record full SHA and dependency revisions; build and run two-client baseline; compare changes with same workloads. Revert isolated patches if they regress supported scenarios. Acceptance requires maintainer approval and EVB-001/002 evidence.
