# Technical Audit Summary — v1.8.4 Baseline

Full detail lives in `docs-everbound/ARQUITETURA-AUDITORIA.md` (architecture map, hook inventory, 34 findings) and `docs-everbound/FND-02-SOURCE-MAP.md` (build targets, opcode tables, service inventories, call graphs). This file is the canonical in-repo index `CLAUDE.md` calls for; it summarizes, it does not replace them.

**Method:** static read-only inspection of `v1.8.4` (`54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`). No build, no execution, except where noted below. Severity labels (P0–P3) are the auditor's proposal, not test results.

## Verification status

Only these findings were independently re-checked against the source by a second reviewer (Claude Code #2), line by line:

| ID | File:line | Confirmed |
| --- | --- | --- |
| A-01 | `Code/client/Games/Skyrim/Actor.cpp:460-474,1296` | `HookCharacterDestructor` exists but is never installed; `~ActorExtension()` never runs |
| A-13 | `Code/server/GameServer.cpp:904-905`, `Game/PlayerManager.cpp:27-40` | `PlayerManager::Create` returns `nullptr` on duplicate connection; caller doesn't check — **reproduced live** via a loopback-only probe client (`docs-everbound/EVB-HEADLESS-CLIENT-viabilidade.md`): a second `AuthenticationRequest` on the same connection crashes the server with an access violation at `Player::SetEndpoint`, symbolized with the paired PDB |
| A-14 | `Code/encoding/Messages/ClientReferencesMoveRequest.cpp:21-27` | `uint64_t count` vs `uint32_t` loop index, no cap, from untrusted network input |
| A-16 | `Code/server/Services/CommandService.cpp:30-36` | Admin check trusts client-supplied `Packet.PlayerId` |
| A-17 | `Code/server/GameServer.cpp:602` | Uses entity `0` instead of `entt::null` as the "no character" sentinel |

All other findings (A-02 through A-12, A-15, A-18 through A-34) come from the auditor's report only and have not been independently re-verified. Treat them as leads, not confirmed defects, until reproduced.

## Cross-reference with upstream leads

See `docs-everbound/EVB-FND-03-fix-sha-check.md` for the full SHA-ancestry check. Summary: #952, #610, #817 have no fix anywhere (not in `v1.8.4`, not in `dev`); #929, #891, #913 are open, unmerged PRs whose described defects are confirmed present in the code.

## Scope not covered by this audit

- Runtime/dynamic behavior (requires the game running — blocked, see `PROGRESS.md`).
- Thread-safety claims (A-29, A-18) are hypotheses pending reproduction under load.
- Full file-by-file coverage of `Code/client/Services/*` and `Code/server/Services/*` beyond what `FND-02-SOURCE-MAP.md` lists.

## Follow-up

Findings map to backlog items in `docs-everbound/BACKLOG-v0.1-ESTABILIDADE-RASCUNHO.md` (STAB-001 through STAB-017). The 0.1 Stability milestone's rule is: reproduce before fixing, smallest safe patch, regression test added.
