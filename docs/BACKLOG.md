# Initial engineering backlog

All items are proposed / TODO. IDs are local planning references, not created GitHub issues. Upstream links are investigation leads from the preliminary audit, not verified root causes or a complete issue census. Re-check current state, affected versions and merged fixes before importing anything.

| ID | Priority | Task | Acceptance evidence |
| --- | --- | --- | --- |
| EVB-001 | P0 | Create fork, preserve history, pin v1.8.4 | Full SHA and submodules recorded |
| EVB-002 | P0 | Reproduce baseline build | Build log, packaged client/server, two-client smoke |
| EVB-003 | P0 | Export and triage all upstream issues/PRs | Dated archive, dedup map, status and reproducibility |
| EVB-004 | P0 | Establish performance baseline | QA report with raw results and denominators |
| EVB-005 | P0 | Review CI/build jobs | Verified targets, required checks, artifact provenance |
| EVB-006 | P0 | Diagnostic infrastructure | Symbolized crash signature and redaction workflow |
| EVB-007 | P0 | Investigate Linux server crypto crash [#952](https://github.com/tiltedphoques/TiltedEvolution/issues/952) | Reproduction, dependency audit and regression |
| EVB-008 | P0 | Review pointer-validation PR [#929](https://github.com/tiltedphoques/TiltedEvolution/pull/929) | Diff/ABI review, regression or reject rationale |
| EVB-009 | P0 | Review reference sync PR [#891](https://github.com/tiltedphoques/TiltedEvolution/pull/891) | Cell/reference lifecycle tests |
| EVB-010 | P0 | Review dropped items PR [#913](https://github.com/tiltedphoques/TiltedEvolution/pull/913) | Concurrent loot/identity tests |
| EVB-011 | P0 | Audit engine lifetime and hooks | Inventory of call sites, lifetime and thread assumptions |
| EVB-012 | P1 | Investigate CommonLibSSE [#817](https://github.com/tiltedphoques/TiltedEvolution/issues/817) | ADR with pilot, ABI and dependency tradeoffs |
| EVB-013 | P1 | EngineBridge pilot | Small independently tested hook family |
| EVB-014 | P1 | Network simulation harness | Repeatable RTT/loss/reorder/fuzz coverage |
| EVB-015 | P1 | Investigate invisible players [#610](https://github.com/tiltedphoques/TiltedEvolution/issues/610) | Reproduce on current baseline; cell regression |
| EVB-016 | P1 | Audit ownership | State diagram, stale owner regression |
| EVB-017 | P1 | Entity reconciliation | Bounded snapshots; no duplicate network IDs |
| EVB-018 | P1 | Recovery diagnostics | Detect, classify and safely recover supported divergences |
| EVB-019 | P1 | Quest problem catalog | Quest IDs, stages, alias/scene/trigger reports |
| EVB-020 | P1 | Quest divergence detection | Traceable event revisions; no unsafe replay |
| EVB-021 | P1 | Inventory transaction pilot | Duplicate/retry/ack loss invariants |
| EVB-022 | P1 | Safe reconnection | Validated snapshot/resume and expiry handling |
| EVB-023 | P1 | Persistence feasibility | ADR, backup/restore and migration test |
| EVB-024 | P2 | Mod profile verifier | Exact version and manifest checks |
| EVB-025 | P2 | UI redesign | Usability and stability regression |

## Import procedure

With authenticated GitHub CLI, run from a private working directory:

```bash
gh issue list --repo tiltedphoques/TiltedEvolution --state all --limit 10000 --json number,title,body,state,labels,comments,createdAt,updatedAt,closedAt,url > upstream-issues.json
gh pr list --repo tiltedphoques/TiltedEvolution --state all --limit 10000 --json number,title,body,state,labels,comments,files,url > upstream-prs.json
```

Check exit codes, counts and pagination against repository/API totals; use paginated API retrieval if necessary. Export may include personal information: keep raw archives local and share only sanitized summaries. Record capture date. For each report, record number, current state, upstream fix SHA if any, baseline applicability, reproducibility, subsystem, severity, dependency, test plan and disposition (duplicate, fixed upstream, stale/unverified, confirmed, planned, out of scope). Do not create duplicate public issues for every historical report. For PRs review diff, license, dependencies, conflicts and tests; preserve author attribution and avoid blind merges.

## First sprint order

EVB-001 → EVB-002 → EVB-003/004/005 → EVB-006. No invasive engine/network rewrite before baseline evidence. P0 design enablers are priorities, not necessarily P0 incidents.
