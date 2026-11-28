# STAB-016, 018, 022 e 025: docs de alvo/toolchain, opções do servidor e porta de depuração do CEF

Data: 2026-11-28. Git só leitura. Editei apenas `docs/` (4 arquivos). Nada em `Code/`, `Libraries/` ou `.github/`; nada compilado nem executado em jogo.

## STAB-016: alvo 1.7.104 e toolset 14.44

Conferido por busca (`1.6.1170`, `1.7.104`, `14.44`, `toolset`, `Node`, `pnpm`, `Visual Studio`) em README, ROADMAP, CONTRIBUTING e `docs/*.md`:
- `README.md:25`, `docs/COMPATIBILITY.md:3`, `docs/BASELINE.md`, `docs/KNOWN_ISSUES.md` já dizem 1.7.104 (corrigidos antes).
- `ROADMAP.md` e `docs/ENGINEERING.md`: nenhuma menção a versão de runtime ou toolchain; nada a mudar.
- **Desatualizados e corrigidos:** `docs/DEVELOPMENT.md` pedia "Visual Studio 2022", "runtime upstream" e não citava toolset, Node/pnpm exatos nem `--vs_toolset`. Agora: toolset 14.44 obrigatório (motivo `C2127` em `MemoryLayout.cpp(35)`), Node 20.20.2 + pnpm 9.15.9 (lockfile v6), `xmake config ... --skyrim_version=latest --vs_toolset=14.44`, aviso para limpar o cache de pacotes ao trocar de toolset, UI antes do `xmake install`, e o runner de testes. `docs/TESTING.md` ganhou a seção com o estado real dos 5 testes unitários.
- Não confirmei: que o `xmake install` copia `dist/UI` (usei o que `STAB-STATUS.md` registra como verificação manual, e disse isso no texto); que o toolset 14.44 exista no runner do GitHub.
- Os mesmos arquivos existem no vault do Obsidian (CLAUDE.md pede sincronia). **Não sincronizei**; o MCP do Obsidian estava fora do ar nesta sessão.

## STAB-018 e STAB-022: opções do servidor

Texto novo em `docs/NETWORK.md` (seção "Implemented server options...") e `docs/COMPATIBILITY.md` (seção "Experimental server options..."). Padrões lidos em `Code/server/**` (tabela completa com arquivo:linha no NETWORK.md). Os três pedidos:

| Opção | Padrão | Código |
| --- | --- | --- |
| `Gameplay:bEnableMiscQuestSync` | `false` | `Code/server/Services/QuestService.cpp:13`; usada em `:38-44`: tipos de quest 0 (None) e 6 (Misc) são descartados no servidor sem a opção |
| `Gameplay:bSyncPlayerCalendar` | `false` | `Code/server/GameServer.cpp:42`, repassada em `:142`; aviso no início em `:119-122,219-220` |
| `Gameplay:bEnableItemDrops` | `false` | `Code/server/Services/InventoryService.cpp:17`; `:92` zera o flag `Drop` sem a opção e sempre em interação com NPC remoto |

Também documentadas (todas lidas): `bEnableXpSync` true, `fGoldLossFactor` 0.0, `bEnableDeathSystem` true, `bEnablePvp` false, `bSyncPlayerHomes` false, `bEnableGreetings` false, `bAutoPartyJoin` true, `uDifficulty` 4, `uTimeScale` 20, `uPort` 10578, `uMaxPlayerCount` 8, `bPremiumMode` true, `ModPolicy:*`.

**Não confirmei:** o efeito em jogo de cada opção (só leitura de código; a rodada 2 não exercitou drops nem quests misc). A linha `ModPolicy` vem de código ainda não commitado (árvore de trabalho); o texto avisa. Os nomes de seção do ini seguem o prefixo do nome da opção no código (`Gameplay:`, `GameServer:`), não li um `STServer.ini` gerado. Não varri `Code/client` atrás de opções que o servidor repassa além das listadas.

## STAB-025: porta de depuração do CEF (8384)

Leitura: `Libraries/TiltedUI/Code/ui/src/OverlayApp.cpp:29-36` define `remote_debugging_port = 8384` incondicionalmente; o `#ifdef DEBUG` está comentado com um TODO. `DEBUG` só é definido em `mode=debug` (`xmake.lua:106-108`), e o `docs/DEVELOPMENT.md` diz que `debug` é só para servidor; logo, ligar a porta só em `DEBUG` a desliga em `releasedbg`, que é o build do cliente. O TestLab e as rodadas dependem da porta (`EVB-004-smoke-2-clientes.md:150`), então só condicionar a `DEBUG` quebraria o TestLab.

Patch: `docs-everbound/patches/STAB-025-cef-debug-port.patch`.
- `log_severity` continua VERBOSE (não era o pedido).
- Porta 8384 só se `DEBUG`; **ou** se a variável de ambiente `TP_CEF_DEBUG_PORT` (1024-65535) existir no processo do jogo. O TestLab precisa passar essa variável ao iniciar o jogo (não alterei o TestLab).
- A variável de ambiente é nome novo que inventei; não existe no upstream.

Verificação do patch: o arquivo está no **submódulo** `Libraries/TiltedUI`. `git apply --check` direto na raiz falha (exit 1, caminho inexistente). Comandos que dão exit 0:
`git apply --check --directory=Libraries/TiltedUI docs-everbound/patches/STAB-025-cef-debug-port.patch` (da raiz) e `git -C Libraries/TiltedUI apply --check ../../docs-everbound/patches/STAB-025-cef-debug-port.patch`.
Aplicar muda o submódulo (um commit nele, depois bump do ponteiro); isso é decisão sua.
**Não confirmei:** compilação (não rodei xmake), que o CEF aceita a porta pelo env var no processo certo (o filho `TPProcess` também chama o CEF? não li), nem a colisão da porta no 2º cliente (já documentada em `GATE-FOUNDATION-0.0.1-REVISAO.md:81`).

## Arquivos

- `docs/DEVELOPMENT.md`, `docs/TESTING.md`, `docs/NETWORK.md`, `docs/COMPATIBILITY.md` (editados, sem commit)
- `docs-everbound/patches/STAB-025-cef-debug-port.patch`
- este relatório
