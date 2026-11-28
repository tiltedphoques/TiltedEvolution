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

## STAB-002 / A-13 corrigido (2026-11-28, não commitado)
- **Causa raiz (confirmada em código e em execução):** `GameServer::HandleAuthenticationRequest` chamava `PlayerManager::Create` e desreferenciava o resultado; `Create` devolve `nullptr` se a conexão já tem `Player`. Um 2º `AuthenticationRequest` na mesma conexão derrubava o servidor (`0xC0000005`, leitura em `0x78`). O 2º pedido também alterava estado antes (`m_adminSessions`, registro de mods).
- **Teste que falha na baseline:** `testlab/tests/test_server_security.py::test_duplicate_authentication_request_does_not_crash_server` (cliente headless `testlab/headless`, loopback). Baseline: servidor morre com 3221225477. 
- **Correção (`Code/server/GameServer.cpp`):** rejeita e kicka antes de tocar em qualquer estado se a conexão já tem `Player`; e checa o retorno de `Create` (kick + return).
- **Após a correção:** servidor vivo, cliente duplicado recebe `kKicked`, um cliente normal é aceito depois. Suíte: 14 passed, 2 skipped. Build: xmake, toolset 14.44, `STServer.dll` reconstruída.
- Pendente em STAB-002: A-14 (ReadVarInt), A-15, A-16, A-17, A-23.

## STAB-002 progresso (2026-11-28, NÃO commitado)
| Achado | Causa raiz (confirmada) | Correção | Teste (baseline → corrigido) |
| --- | --- | --- | --- |
| A-13 | `Create` devolve nullptr p/ conexão existente; desreferenciado | kick do 2º pedido antes de tocar estado + checagem de `Create` (`GameServer.cpp`) | servidor morre `0xC0000005` → vivo e aceita novo cliente |
| A-16 | `OnSetTimeCommand` comparava o `PlayerId` do PACOTE (forjável) com ids de admins | autoriza a sessão do REMETENTE (`GetAdminSessions().count(connId)`) (`CommandService.cpp`) | não admin forjando id de admin recebe `kSuccess` → `kNoPermission`; admin legítimo segue `kSuccess` |
| A-14 | varint de contagem de 64 bits sem limite guiando laços/resize | `Code/encoding/ReadCount.h`: `ReadBoundedCount` limita a contagem aos bits restantes do pacote; aplicado em 14 pontos | contador 2^40: servidor a 97,7% de CPU e sem aceitar clientes → responde normalmente |
| A-15 | `*GetCharacter()` sem checar optional (chat antes do spawn) | retorna se não há personagem (`OverlayService.cpp`) | sem teste automatizado ainda; correção por leitura |
| A-17 | `value_or(entity 0)`: entidade 0 é válida | `entt::null` (`GameServer.cpp`) | sem teste automatizado ainda; correção por leitura |
Testes: `testlab/tests/test_server_security.py` (3 passed com servidor corrigido; A-13/A-14/A-16 falham na baseline). Cliente headless estendido (`testlab/headless`: modos `settime`, `bigcount`). Pendente: A-23; teste de A-15/A-17; build completo do cliente com `ReadCount.h`; revisão.
Método: baseline = cópia do servidor v1.8.4 (`EVB_SERVER_BUILD_DIR`), sha256 da DLL `94fc282c...`.
Delegado (Maestri, em paralelo, sem editar `Code/`): Carbon #2 STAB-003/004; Sol 6.2 #2 STAB-006; Sonnet #2 STAB-015/021; Neon 2 STAB-005/007/008/017.

## STAB-015 e STAB-021 (2026-11-28, não commitado; patches do Sonnet #2, aplicados e verificados por mim)
- **STAB-021 (UI no pacote):** causa = `after_install` de `Code/client/xmake.lua` só copiava DLLs/cursor e não `skyrim_ui/dist/UI`. Patch aplicado. **Verificado:** `xmake install -o D:\tmp\everbound-qa\inst-test` agora cria `bin\UI\index.html` e `assets`. O caminho "UI ausente" (aviso) não foi exercitado.
- **STAB-015 (testes na CI):** patch aplicado em `.github/workflows/windows.yml` (YAML válido; toolset 14.44, passo `run-unit-tests.ps1`, upload de logs). **NÃO verificado:** execução real na CI do GitHub (não há runner aqui). Falta trigger para a branch `everbound-dev`.
- **Testes unitários locais (`Tools/Scripts/run-unit-tests.ps1`, exit 0):** `TPTests` PASS (63 asserções/6 casos), `Console_Tests` PASS (6), `Resources_Tests` PASS (13). KNOWN-FAIL com causa: `ESLoader_Tests` (8 falhas; precisa de `Data\` do Skyrim + loadorder.txt) e `TiltedReverse_Tests` (carrega DLL.dll não construída e faz GetProcAddress sem null check; SIGSEGV `0xC0000005`). A segunda é defeito do próprio teste/biblioteca, não corrigido.
- **Build completo (`xmake -y`)** com `ReadCount.h`: 0 erros; o cliente compila.
- **A-15:** teste `test_chat_before_spawn_does_not_crash_server` PASSA no servidor corrigido E na baseline (comportamento indefinido sem falha observável). Serve de proteção, **não** prova "falha antes". A-17: sem teste.

## Atualização 2 (2026-11-28) — rodada de workers 2 e comparação de servidor

**Incidente de qualidade de patch (corrigido, sem perda):** `STAB-023-notify-actor-teleport-log.patch` e `STAB-009-run-spawn-updates-interiors.patch` (Neon 2) continham a remoção espúria de `Code/client/Services/Generic/ActorValueService.cpp` (diff gerado contra uma cópia incompleta). Ao aplicar o STAB-023 o link do cliente quebrou (`ActorValueService` não resolvido). Reverti o patch inteiro (`git apply -R`), restaurei o arquivo e reaproveitei só o hunk de `CharacterService.cpp` (`git apply --include`). Verificado: 0 arquivos removidos no diff e build OK. **Lição:** todo patch de worker é revisado e compilado antes de valer; `git apply --check` não detecta remoções indevidas.
- STAB-023: **APLICADO (só log)**, **C**. STAB-019: patch **inválido** (caminho inexistente) — precisa ser regenerado. STAB-009: patch com a mesma remoção espúria e muda a lógica de spawn (**J**) — NÃO aplicado.
- STAB-016/018/022: docs editados por Sonnet #2 (`DEVELOPMENT.md`, `TESTING.md`, `NETWORK.md`, `COMPATIBILITY.md`); os padrões documentados conferem com as declarações `Console::Setting` do código (só opções gerais — senha, nome, nível de log — ficaram fora). STAB-025: patch só para o submódulo `Libraries/TiltedUI`, NÃO aplicado (afeta o acesso CDP do TestLab; decisão de design pendente: env `TP_CEF_DEBUG_PORT`).

**Comparação de servidor sob carga headless (`testlab/scripts/compare_server.py`, 4 clientes retidos 20 s, 3 repetições intercaladas, loopback):**
| Build | Clientes aceitos (mediana) | CPU mediana (% de 1 núcleo) | RSS máx (MiB) | Privada máx (MiB) | Vivo |
| --- | --- | --- | --- | --- | --- |
| baseline v1.8.4 | 4 | 0,739 | 18,45 | 71,13 | 3/3 |
| atual (patches) | 4 | 0,369 | 18,56 | 71,15 | 3/3 |
Leitura honesta: CPU e memória são **equivalentes dentro do ruído** (valores de CPU entre 0,3% e 1,1% de um núcleo; a diferença das medianas não é evidência de melhora). Carga muito leve (4 clientes idle). Não é métrica de gameplay nem de rede.

## Atualização 3 (2026-11-28): STAB-013/014/A-23 aplicados e pacotes A/B

- **Aplicados (Sol 6.2 #2; revisados por mim: sem remoção de arquivos; build OK; unit e TestLab sem regressão):** `STAB-A23` (rejeita pacote cuja leitura do opcode falha; payload truncado continua sem propagação de erro), `STAB-013-hygiene`, `STAB-013-server-list-tls`, `STAB-014` (CrashHandler: grava o dump novo antes de apagar o anterior, `CREATE_NEW`, trata falhas e filtro nulo). Sol relata captura fatal controlada do servidor com CDB e PDBs pareados = PASS (não reexecutei). **NÃO exercitado:** crash do cliente em jogo, WER, Linux. A-34 parcial (summon adiado: mover para .cpp ativaria um hook hoje sem include).
- **STAB-010 (Carbon #2):** patch recebido (`STAB-010-discovery-and-hook-thread-safety.patch`, 8 arquivos, hooks/threads do cliente): NÃO aplicado, aguarda revisão e **J**.
- **Pacotes para A/B em jogo (mesma máquina):**
  - baseline = `distrib-latest\bin` (`SkyrimTogether.exe` sha256 `989230be…`, `STServer.dll` `94fc282c…`)
  - patched = `D:\tmp\everbound-qa\pkg-patched\bin` (`SkyrimTogether.exe` `85be2d03…`, `STServer.dll` `dabde622…`), com `UI\` instalada pelo `xmake install`
  - `testlab/scripts/round.py` agora aceita `--server-build` e `--client-logs` para observar cada pacote.
- Verificação da árvore atual: unit (3 PASS, 2 KNOWN-FAIL como antes) e TestLab 17 passed, 2 skipped.

## Atualização 4 (2026-11-28): revisão independente, perfil isolado e rascunhos

**Revisão independente (Carbon #2, `REVISAO-INDEPENDENTE-0.1.md`) e o que fiz:** B-01 (`#include <cmath>` em `ActorValueService.cpp`) corrigido com o patch dele. **B-02** (`enable_server_certificate_verification(true)` sem CA store, introduzido pelo patch do STAB-006): **revertido para `false`** com TODO, porque não dá para testar um anúncio real sem publicar num serviço externo; vira pendência de segurança. I-01 (null-check em `MagicTarget.cpp`) e I-03 (`int` vs `uint32_t` nos laços) corrigidos. **Adiados (backlog):** I-02 (checagem de range em `OnHealthChangeBroadcast`/`OnAddTargetRequest`: spoofing de dano entre células) e I-04 (destrutor do `ServerListService` pode bloquear até 30 s no shutdown). 4 NITs registrados no relatório. Build OK, unit e TestLab sem regressão (3 PASS + 2 KNOWN-FAIL; 17 passed, 2 skipped).

**Perfil isolado (Neon 2, `PERFIL-ISOLADO-TESTLAB.md`, `testlab/profile/make_profile.ps1`) — testado por mim, resultado NEGATIVO:**
- Experimento: backup novo dos saves (2029), perfil com `bUseMyGamesDirectory=0` e INI em 1280x720, `SkyrimTogether.exe --exePath <perfil>\game\SkyrimSE.exe`, janela fechada com `WM_CLOSE`.
- Resultado: a janela abriu em 816x489 (não 1280x720) e o `SkyrimPrefs.ini` **real** teve o horário regravado, enquanto o do perfil ficou intacto. **Conclusão: o Skyrim SE 1.7.104 ignora `bUseMyGamesDirectory=0`; o isolamento por INI no perfil NÃO funciona.** A pasta `Data` por junction e o `bin` isolado funcionaram, mas INIs e `Saves` continuam sendo os reais.
- Efeito colateral e verificação: conteúdo de `Skyrim.ini`, `SkyrimPrefs.ini`, `SkyrimCustom.ini` idêntico ao backup (hash) e 2029 saves intactos; só mudou o mtime do Prefs. O `--exePath` gravou `TitlePath/TitleExe` em `HKCU\...\TiltedEvolution\Skyrim Special Edition`; **restaurei para o caminho real do jogo** (não sei se a chave existia antes; o valor atual é o do jogo instalado).
- **Caminho que sobra para saves descartáveis** (não testado): trocar a pasta `Documents\My Games\Skyrim Special Edition` por junction para uma cópia durante o teste (e restaurar), ou rodar sob outro usuário/`USERPROFILE` redirecionado. Ambos alteram o ambiente real do dono: exigem decisão dele.

## Rodada 4 (2026-11-28 ~18:23, dono jogando; observação por logs) — ATENÇÃO: pacote desatualizado
- `pkg-patched` foi instalado às 15:13 (`SkyrimTogether.exe` sha256 `85be2d03…`) e **não contém** os patches STAB-011/012/005b nem o STAB-019; o build atual é `2883ee2c…` (18:21). Por isso esta rodada **não valida o estado final** e as linhas `actor_lifecycle` não aparecem (0 em ambos os clientes). Lição: reinstalar o pacote (`xmake install -o`) depois de cada mudança de código antes de uma rodada A/B.
- O que a rodada já mostra do cliente parcialmente patchado: dois clientes conectaram ao servidor patched (host 18:24:29, segundo 18:26:05), carregaram o save, `launchParty` no host, remoção e spawn de atores em B (24 eventos), **sem crash e sem erro no log além de `Failed to create Discord instance (4)`**. Servidor com `bEnableItemDrops=true`.
- Pendente: reinstalar o pacote com o build atual e repetir.

## Rodada 4 — resultado (2026-11-28 18:23–18:30, dono jogando; evidência: logs + `round.json` + `logscan.md` em `D:\tmp\everbound-qa\round4`)
**Build testado: PARCIAL** (`pkg-patched` de 15:13, `SkyrimTogether.exe` `85be2d03…`; servidor atual). Não é o estado final.
| Item | Resultado | Evidência |
| --- | --- | --- |
| Servidor sobe, 2 clientes entram | PASS | `New player` 18:24:29 e 18:26:05 |
| Party | PASS (indireto) | `launchParty` no host 18:26:14; `Remote quest` chega aos dois |
| Troca de célula / posse | PASS | `teleport_ok` x14 (host), `ownership_transfer` x20 (B), `kill_to_match` x3 (B) |
| Item | PARCIAL | `item_request` 10 (host) e 15 (B); sem validação de contagem entre jogadores |
| Morte | **FALHA PARCIAL** | host: `Sending death state true` do boss `9BCD6` às 18:27:14; **B não registra `Applying` nem `Dropped death state`** para ele: a morte do boss não chegou ao handler de B |
| Desconexão limpa | PASS | `Connection ended` B 18:30:09 e host 18:30:13; sem `.dmp`; processos do jogo encerrados |
| `/quit` do servidor | PASS | `Server shutdown requested` 18:30:31 (via arquivo STOP/helper) |
| Integridade dos saves | **PASS** | `saves_guard verify`: backup=2029 live=2029 missing=0 size_changed=0 new=0 |
| Crash | nenhum | sem dumps; log sem erro além de `Discord (4)`, `Actor to remove not found` x1 e `Failed to retrieve object to activate` x3 (mensagem existe na baseline, `ObjectService.cpp:320`: ativação de objeto não carregado; **não é regressão**) |

**Perfil em jogo (psutil, 1 Hz; build parcial; SEM comparação com cliente baseline ainda):**
| Processo | Janela | CPU (% de 1 núcleo) | RSS máx | Memória privada máx |
| --- | --- | --- | --- | --- |
| servidor | 442 s | 1,40 | 19,6 MiB | 72,5 MiB |
| cliente A (host) | 394 s | 87,8 | 2,01 GiB | 4,23 GiB |
| cliente B | 273 s | 101,8 | 2,12 GiB | 5,34 GiB |
Leitura: o cliente é dominado pelo próprio Skyrim (um núcleo saturado, RSS ~2 GiB); o servidor é irrelevante em custo. Sem baseline de cliente, **nada disto prova melhora ou piora**; serve de referência para a rodada A/B.

**Relatos do dono nesta rodada (novos):** STAB-026 (posição do cadáver diferente entre clientes) e STAB-027 (animação de morte do jogador B não aparece em A, fica girando parado), ambos por leitura de código; ver linhas no quadro. Observação cruzada: a morte do boss enviada pelo host não ter chegado a B é compatível com o relato de "boss só animando em um lado" (rodada 2); causa não confirmada (hipótese: B fora do alcance/célula do boss, ou mensagem descartada); a próxima rodada precisa registrar a célula de cada cliente no momento da morte.

## Rodada 5 — pacote FINAL (2026-11-28 18:44–18:49, dono jogando, os dois clientes no MESMO personagem; `D:\tmp\everbound-qa\round5`)
Build: `SkyrimTogether.exe` `55c22e88…`, `STServer.dll` `11a0344e…` (todos os patches até a instrumentação de morte; `TP_CLIENT_LOG_LEVEL=debug` nos dois clientes: 282 e 155 linhas debug logo no início, linhas `actor_lifecycle` presentes: `spawn_request` host/B). Servidor com `bEnableItemDrops=true`, quest e calendário ligados.
| Item | Resultado | Evidência |
| --- | --- | --- |
| Save idêntico nos dois | **PASS** | os dois conectaram como o mesmo personagem (18:44:29 e 18:44:47) |
| Servidor, join, desconexão, `/quit` | PASS | `Connection ended` x2 18:49:18; `Server shutdown requested` 18:50:04; processos encerrados |
| Integridade dos saves | **PASS** | `saves_guard`: backup=2029 live=2029 missing=0 size_changed=0 new=0 |
| Crash | nenhum registro | sem `.dmp`, sem evento de falha de aplicativo nem WER; MAS os logs dos dois clientes terminam abruptamente (host 18:48:58, B 18:49:04) ~14–20 s antes do servidor ver a desconexão: provável fechamento forçado dos jogos; **perguntar ao dono** |
| Morte do boss | PASS no host | `Sending death state true` 9BCD6 18:46:12.309, posição (-7160, -257, 588); no B não aparece `Applying`/`Dropped` nesta rodada também: **a morte do boss não chegou ao handler do B de novo** (2ª rodada seguida) |
| Drop de item (relato do dono) | **PARCIAL / FALHA REPRODUZIDA** | 1º drop (B→A): visível nos dois; host: `Dropping object 1CB64 ... actor FF000D65` 18:46:58.915. 2º e 3º drops do mesmo item (A→B, 18:47:12.905 e 18:47:22.575): o B **executou** `Dropping object 1CB64 ... actor FF000D4B` (18:47:12.913 e 18:47:22.579) e `Removing inventory item`, mas **o item não apareceu** para o B |
| Morte do jogador B (relato do dono) | **SEM DADOS** | animação normal de morte, depois "afundou" no chão; os logs não têm NENHUM registro (sem health 0, sem estado de morte, sem flags): morte de jogador não gera evento de rede |

**Causa provável do drop (código, `Actor.cpp::DropOrPickUpObject`/`DropObject`):** o código só trata `Count < 0` e tem `// TODO: pick up` — **pegar item do chão não é sincronizado**; ao largar o mesmo item de novo, o fantoche do remoto pode não ter o item no inventário, e `DropObject` do motor falha em silêncio (o resultado nunca era checado). Hipótese, não confirmada.
**Instrumentação adicionada (aplicada, compila, ainda não vista em jogo):** `Actor::DropObject` agora avisa (`warn`) quando o drop não cria referência; `AnimationSystem::Update` loga em debug `actor_lifecycle event=state_flags` (flags antes/depois, ação e posição) quando uma ação replicada muda os flags de estado do ator remoto. Pacote: `D:\tmp\everbound-qa\pkg-final2\bin`.

**Perfil em jogo (psutil, 1 Hz):** servidor 1,07% de 1 núcleo, RSS 19,4 MiB, privada 72,5 MiB; cliente 1: 78,4% CPU, RSS 1,92 GiB, privada 4,22 GiB; cliente 2: 81,5%, RSS 1,93 GiB, privada 4,24 GiB. Ainda sem cliente baseline para comparar.

## STAB-019b — `sLogLevel` do servidor nunca era aplicado (2026-11-28, achado por causa de uma investigação do boss)
- **Sintoma:** o servidor das rodadas 2–5 tinha `sLogLevel=debug` no INI e o log não tinha NENHUMA linha de debug; por isso não dava para ver se o servidor encaminhou a morte do boss (`ActorValueService.cpp:104-125`, `SendToPlayersInRange`, descarte silencioso se o remetente não é o dono da época) ao cliente B.
- **Causa raiz (código):** `Code/server_runner/main.cpp`: `LogInstance logger;` (linha ~215) é criado ANTES de o `DediRunner` carregar o INI e a linha de comando (linha ~222); o ctor do `LogInstance` lê `sLogLevel` ainda com o padrão `info`.
- **Correção (1 linha):** depois do `DediRunner` válido, `spdlog::default_logger()->set_level(spdlog::level::from_str(sLogLevel.value()))`.
- **Teste:** `testlab/tests/test_server_security.py::test_server_honors_sloglevel_from_ini`: **baseline falha** (0 linhas debug) e **corrigido passa**. Suíte: 18 passed, 2 skipped; unit sem regressão.
- **Limite:** `/set sLogLevel ...` em tempo de execução continua sem reaplicar o nível (não alterado).
- **Efeito sobre a investigação do boss:** na próxima rodada o servidor registrará `Updating death state` e erros de relay, o que permite dizer se a morte chegou a ser enviada ao B. Isto fecha o buraco de diagnóstico, **não** corrige a falha do boss.

## Análise do relay de morte no servidor (2026-11-28, por leitura de `GameServer.cpp:663` e `ActorValueService.cpp:104`)
- `OnDeathStateChange` só encaminha a morte (a) se a entidade existe e o remetente é o **dono atual na época informada** (`IsCurrentOwner`) e (b) apenas a jogadores **no alcance de célula** do ator (`SendToPlayersInRange`, `CellIdComponent::IsInRange`). Um cliente fora da célula do boss nunca recebe a morte; ele só aprende o estado ao spawnar o ator (`CharacterSpawnRequest.IsDead` → `Kill()`).
- Os dois descartes de (a) eram **silenciosos**; agora logam em debug (`Ignored death state ...: sender is not the current owner for this epoch | unknown character entity`). Aplicado e compilado (build OK); sem teste automatizado (precisa de personagem spawnado).
- Hipóteses para a morte do boss que não chegou ao B (2 rodadas): (1) B fora da célula do boss no momento; (2) dono/época diferente; (3) mensagem descartada. A próxima rodada decide: o servidor agora loga o relay em debug e os clientes logam posição e células.
- Pacote com tudo (cliente `d9374c62…`, servidor/DLL do build atual): `D:\tmp\everbound-qa\pkg-final4\bin`.
