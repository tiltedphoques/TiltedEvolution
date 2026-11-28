# Progress — v0.0.1 Foundation

Status: **Foundation incomplete.** This file consolidates evidence already collected under `docs-everbound/` and the owner's Obsidian vault (`FOUNDATION-0.0.1-PROGRESSO.md`). It does not replace those sources; it is the canonical in-repo summary `CLAUDE.md` calls for.

Baseline: `v1.8.4` = `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`, branch `everbound-dev` (not pushed). `dev` untouched, 23 commits ahead of the tag.

## Completed and independently verified

| Task | Evidence | Verified by |
| --- | --- | --- |
| Pin source/submodules (EVB-001) | `docs-everbound/EVB-001-baseline.md`: full SHA + 4 submodule SHAs recorded | Neon 2 |
| Build baseline, 1.6.1170 and `latest`/1.7.104.0 (EVB-002) | `docs-everbound/EVB-002-build-baseline.md`: exit codes, SHA-256 of binaries/PDBs; MSVC 14.44 required (14.52 fails with C2127 in `MemoryLayout.cpp:35`) | Neon 2; binaries + `TPTests`/`Console_Tests`/`Resources_Tests` re-run by Claude Code #2 |
| Upstream issue/PR triage (EVB-003) | `docs-everbound/EVB-003-resumo-sanitizado.md`, `EVB-FND-03-fix-sha-check.md`: 428 issues, 521 PRs; fix SHAs checked with `git merge-base --is-ancestor` | Sonnet #2; 3 SHAs spot-checked by Claude Code #2 |
| CI review (EVB-005) | `docs-everbound/EVB-005-ci-review.md`: no workflow runs unit tests on v1.8.4 | Sonnet #2; confirmed empty grep by Claude Code #2 |
| Source/architecture map (EVB-FND-02) | `docs-everbound/FND-02-SOURCE-MAP.md`: 23 build targets, 52 ClientOpcodes/55 ServerOpcodes, service inventories | Carbon #2; target/service counts spot-checked |
| Static architecture audit (EVB-011) | `docs-everbound/ARQUITETURA-AUDITORIA.md`: 34 findings, severity P0–P3 | Carbon #2; 5 P0 findings (A-01, A-13, A-14, A-16, A-17) verified line-by-line |
| Diagnostics/crash validation (EVB-006) | `docs-everbound/EVB-006-validacao.md`: PDB GUID/Age pairing, symbolized minidumps in a controlled environment, redaction script tested | Sol 6.2 #2 |
| Partial QA measurements (EVB-004, Part A) | `docs-everbound/EVB-004-medicoes-parciais.md`: dedicated server idle startup/CPU/memory, **no clients, no game** | Sol 6.2 #2 |
| Headless protocol probe (not in original backlog) | `docs-everbound/EVB-HEADLESS-CLIENT-viabilidade.md`: loopback-only test client confirmed auth handshake and version rejection; confirmed with real evidence (not just static reading) that finding A-13 is an exploitable null-pointer crash | Neon 2 |
| Unit test runner + CI proposal (EVB-FND-05) | `Tools/Scripts/run-unit-tests.ps1` (untracked), `docs-everbound/PROPOSTA-CI-TESTES.md`; proposal not activated | Sonnet #2; script re-run by Claude Code #2 |
| v0.1 Stability backlog draft | `docs-everbound/BACKLOG-v0.1-ESTABILIDADE-RASCUNHO.md`: 17 items (STAB-001..017), reproduce-before-fix rule | Carbon #2 + Claude Code #2 review |

## Execução em jogo (1 cliente) — PASS parcial, relato do dono (2026-11-28)

O cliente `latest` (1.7.104) abriu o Skyrim, a UI carregou (após copiar `UI` para `distrib-latestbin`) e um quicksave foi carregado até a criação de personagem sem crash. Sem servidor e sem 2º cliente. Detalhes e ressalvas: `docs-everbound/EVB-004-smoke-2-clientes.md` seção 5.

## TestLab (2026-11-28) — infrastructure PASS, in-game NOT_RUN

`testlab/` (untracked): isolated venv (pytest 9.2.0, dxcam 0.3.0, PyDirectInput 1.0.4, opencv-headless, psutil 7.2.2, pywin32, pillow; pinned in `requirements.txt`; `dxcam` and `pytest` were NOT installed beforehand and were added to the venv only). Verified by execution: `pytest tests/test_environment.py` 12 passed (Skyrim 1.7.104.0 at `F:\SteamLibrary\...`, SKSE 0.2.3.1, client/server/STServer.dll built, UI packaged in `distrib-latest`, ffmpeg 9.0.2), `tests/test_server_smoke.py` 1 passed (isolated copy, free UDP port, 10 samples, CPU 0.17% of one core, private max 71.1 MiB). In-game and two-client tests are skipped as BLOCKED by design.

Open discrepancy: TestLab measured server "startup" at 0.51 s (UDP port listening) vs 53.6 s in EVB-004 (stdout ready message). Different criteria; not explained, not to be compared. Screenshot/video capture code (`lab/capture.py`) is written but NOT yet executed. Windows-MCP connected late in the session; `windows-computer-use` and the Obsidian MCP failed to connect (ECONNREFUSED / cached failure).

### TestLab in-game attempt #1 (2026-11-28, owner authorized, away from PC)

Evidence in `D:\tmp\everbound-qa\run1\` (outside repo; screenshots may show personal data). Backup before: `D:\tmp\everbound-qa\backup-20261128-072819` (2014 saves, INIs).

- **PASS (screenshot)**: `distrib-latest\bin\SkyrimTogether.exe` launched Skyrim SE 1.7.104 to the main menu; SKSE hooks + Address Library init in the Tilted console. Isolated server (port 10578) started and kept its UDP port open.
- **Input findings**: Windows-MCP `Shortcut`/`Click` did not register in-game; PyDirectInput **key presses** did (main-menu navigation worked); PyDirectInput relative mouse moves moved the in-game cursor inconsistently (not calibrated). A modal "content not present" dialog ignored Enter/Tab/Esc/arrows, so it could not be dismissed. The game also minimized itself once (restored via win32).
- **Overlay (Right Ctrl)**: NOT observed at the main menu (not verified in-game; may need a loaded save).
- **Save choice**: "Continue" targets the owner's modded save (missing SkyrimTogether.esp and other plugins). Not a valid Everbound test; declined/never confirmed loading. A clean test profile (separate save path, or a new game) is still needed.
- **Result**: two-client smoke remains **NOT_RUN**; gate still open. Game/server processes were force-killed at the end; saves/INIs verified byte-count/mtime/hash identical to backup (0 modified, 0 new).
- **Not tested**: connect to server, party, movement, combat, inventory, clean disconnect, video, crash dumps (none produced).

## Blocked (external, human action required)

- **Two-client smoke test** (join, party, movement, cell transition, combat, inventory, clean disconnect): requires interactive control of two game windows. No computer-use tool is loaded in this session; Maestri Computer Use is off. See `docs-everbound/EVB-004-smoke-2-clientes.md` section 4 for the exact 5 manual steps, or enable Maestri Computer Use for an agent to conduct it with the agreed safeguards (save/INI backup first, test copies only).
- In-game/network/sync baseline metrics: depend on the smoke test above.
- Support profile: depends on the smoke test above.
- `CrashHandler` validation inside the actual game: depends on the game running.

## Decisions recorded

- Local test/build runtime target: **1.7.104** (`--skyrim_version=latest`), per owner decision 2026-11-28. See `05-Principios-e-Decisoes/Registro-de-decisoes.md` in the vault. README, README.pt-BR, COMPATIBILITY and CLAUDE.md were corrected to 1.7.104 on 2026-11-28; 1.6.1170 compiles but is not validated.
- Documentation set (README, ROADMAP, CONTRIBUTING, SECURITY, `docs/*`, `docs/adr/`, the 0.1→1.0 expansion pack) imported from the owner's vault into `everbound-dev` with explicit approval, 2026-11-27/28. Not committed.
- Game saves may be used for the smoke test, with mandatory backup-first and copy-only safeguards, per owner approval 2026-11-28.

## Next action on resume

**Foundation 0.0.1 is CLOSED by owner decision (2026-11-28) with recorded caveats.** Read docs-everbound/GATE-FOUNDATION-0.0.1-REVISAO.md and the approved prioritized backlog (docs-everbound/BACKLOG-v0.1-ESTABILIDADE-RASCUNHO.md). First work items for 0.1: STAB-024 (finish the smoke items: explicit movement, death propagation, item hand-off and drops with `bEnableItemDrops=true`, in-game profiling, same-save retest; tooling in `testlab/`: `scripts/round.py`, `scripts/saves_guard.py`, `lab/logscan.py`) and STAB-002 (reproduce, then fix, the A-13 duplicate-AuthenticationRequest server crash). Reproduce before fixing. No tag/release/push without explicit authorization.

## 2 clientes (dono, 2026-11-28): PASS PARCIAL
Join x2, spawn remoto mutuo e troca de celula (teleportToPlayer) evidenciados nos logs. Party, movimento, combate, inventario e desconexao limpa sem evidencia. Gate 0.0.1 ainda aberto. Detalhes e anomalias provisorias: docs-everbound/EVB-004-smoke-2-clientes.md (ultima secao).

## UI em resolução pequena (2026-11-28, pedido do dono)

- **Problema relatado:** em resolução pequena não dá para clicar em "Create party".
- **Causa (por leitura de código, não reproduzida no jogo):** `popup.component.scss` limita o `app-window` com `max-height` mas sem `overflow`; `styles.scss` tem `body { overflow: hidden }` e `font-size` raiz fixo em 16px. O botão fica depois de vários parágrafos de diretrizes em `party-menu`, então é cortado e não rola.
- **Correção (2 linhas de CSS, não commitada):** `popup.component.scss`: `overflow-y: auto; overflow-x: hidden` no `app-window`. `styles.scss`: `:root { font-size: clamp(11px, calc(100vh / 67.5), 16px) }` (16px em 1080p, reduz em telas baixas, piso 11px).
- **Verificado:** `ng build` (develop e production) compilou sem erro; as duas regras estão no CSS gerado. UI de produção instalada em `distrib-latest/bin/UI` (backup do anterior em `D:\tmp\everbound-qa\UI-backup-*`).
- **NÃO verificado:** comportamento visual em jogo ou no navegador, em qualquer resolução. Teste de regressão automatizado não criado. Pendente: dono testar no jogo na resolução pequena.

## Bugs dos 2 clientes (dono, 2026-11-28)
1) Boss Draugr Overlord animou so em B: nao confirmado, causa desconhecida, precisa de repro com logs trace. 2) Quest 'Golden Claw' diferente: quest misc descartada pelo servidor com bEnableMiscQuestSync=false (padrao); calendario tambem (bSyncPlayerCalendar=false). Falta retestar com as opcoes ligadas. Detalhes: docs-everbound/EVB-004-smoke-2-clientes.md.

## Checkpoint 2026-11-28 (meta /goal): revisão do gate e alvo 1.7.104
- Alvo 1.7.104 formalizado em README, README.pt-BR, COMPATIBILITY e CLAUDE.md (repo e vault). KNOWN_ISSUES #6 e PROGRESS atualizados.
- Startup do servidor: 3 execuções quentes 0,17–0,19 s (porta e linha 'started' coincidem); o 53,6 s do EVB-004 foi execução fria, causa não verificada.
- Hipótese do boss: saves de A e B não eram equivalentes (prints da quest). Repetir smoke com o MESMO save nos dois clientes.
- Revisão do gate e protocolo de 7 passos: docs-everbound/GATE-FOUNDATION-0.0.1-REVISAO.md (vault: docs/GATE-FOUNDATION-0.0.1-REVISAO.md). Gate continua NÃO atendido. STAB-018..021 propostos (provisório).

## Correção (2026-11-28): UI em resolução pequena
A regra de font-size (clamp) que registrei antes era ineficaz (root.component.ts:106 aplica font-size inline) e foi removida. Só o overflow-y:auto no popup permanece. Verificado em Chromium headless: sem a correção o botão Launch party fica fora da tela e não clicável em 800x450 e 640x480; com ela é clicável. Não verificado no jogo. Detalhes: docs-everbound/GATE-FOUNDATION-0.0.1-REVISAO.md §6.

## Rodada 2 de 2 clientes (2026-11-28 13:32-13:45)
Join, party (indireto), troca de celula e desconexao PASS; combate e inventario PARCIAL; drop de item reproduzido e explicado por bEnableItemDrops=false (padrao); movimento, profiling e save identico pendentes. Gate ainda aberto. 4 autosaves antigos apagados pela rotacao do jogo foram restaurados do backup. Detalhes: docs-everbound/EVB-004-smoke-2-clientes.md (secao Rodada 2).

## Decisões do dono em 2026-11-28 (aprovadas explicitamente por Luiz)
1. **Correção de UI em resolução pequena: validada no jogo** (`popup.component.scss`, `overflow-y:auto`). Status: PASS por confirmação do dono.
2. **Backlog 0.1 Estabilidade aprovado como lista priorizada** (STAB-001..023, ordem em `GATE-FOUNDATION-0.0.1-REVISAO.md` seção 5) e **Foundation 0.0.1 encerrada por decisão do dono**. Ressalva registrada: o critério "smoke de 2 clientes" NÃO foi totalmente verificado (movimento explícito, propagação da morte, entrega de item, drop com `bEnableItemDrops=true`, profiling em jogo e save idêntico seguem pendentes). Esses itens passam a ser as primeiras tarefas da 0.1 (STAB-024), sem declará-los como atendidos.
3. **Commit local autorizado** na branch `everbound-dev` (sem push, sem tag, sem release). `CLAUDE.md`, `distrib-latest/`, `logs/` e dados pessoais ficam fora do commit.
