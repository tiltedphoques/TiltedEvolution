# Revisão do gate · Foundation 0.0.1 (rascunho, 2026-11-28)

**Veredito técnico: gate NÃO atendido pelos critérios do ROADMAP. Status: ENCERRADA por decisão do dono em 2026-11-28, com ressalvas (itens pendentes = STAB-024, primeira tarefa da 0.1).** Critério do `ROADMAP.md` linha 7: *"Clean build on supported toolchain; two-client smoke test; baseline artifacts"*. Nada aqui é aprovação; o 0.1 só começa com os critérios abaixo verificados **e** aprovação explícita do Luiz.

## 1. Critérios do gate

| Critério | Status | Evidência | Pendência |
| --- | --- | --- | --- |
| Build limpo em toolchain suportada | **PASS** (com ressalva) | `EVB-002-build-baseline.md`: v1.8.4 e `latest` 1.7.104 compilam com MSVC **14.44**; o 14.52 falha (C2127, `MemoryLayout.cpp:35`). Testes `TPTests`, `Console_Tests`, `Resources_Tests` re-executados | build Linux do servidor NÃO feito; ESLoader_Tests e TiltedReverse_Tests compilados, resultado não consolidado aqui |
| Smoke de 2 clientes | **PARCIAL** | `EVB-004-smoke-2-clientes.md` (logs do dono): join x2, spawn remoto mútuo, troca de célula PASS | party, movimento, combate, inventário, desconexão limpa; perfil em jogo |
| Artefatos de baseline | **PASS** (parcial em métricas) | `docs/BASELINE.md` (hashes SHA-256, pins), `EVB-006` (PDB/minidump), medição do servidor vazio | métricas em jogo (tick, banda, FPS) dependem do smoke |
| Auditoria de issues/PRs | PASS | `EVB-003`, `EVB-FND-03` (428 issues / 521 PRs; #196 reclassificado) | revisão final por humano |
| Revisão de CI | PASS | `EVB-005`: nenhum workflow roda testes unitários na v1.8.4 | proposta não ativada (STAB-015) |

## 2. Estado do smoke de 2 clientes

Passos exigidos e o que existe de evidência (fonte: logs do dono; nada rodou de forma autônoma):

1. Join A e B: PASS.
2. Party: NÃO CONCLUÍDO. 3. Movimento: SEM EVIDÊNCIA. 4. Troca de célula: PASS. 5. Combate: NÃO EXERCITADO. 6. Inventário: INCONCLUSIVO (B enviou `item request` +1 x3 e depois -3, sem validação de resultado). 7. Desconexão limpa: SEM EVIDÊNCIA.

### Protocolo para fechar (usar o MESMO save nos dois clientes)

Pré-requisitos: backup dos saves (feito: `D:\tmp\everbound-qa\backup-20261128-072819`), servidor v1.8.4 na 10578, ambos os clientes em `distrib-latest\bin` (UI nova instalada). **Os dois clientes carregam o mesmo arquivo de save** (ambos rodam na mesma máquina e leem a mesma pasta `Saves`); evitar salvar/autosave enquanto testa. No servidor: `/set sLogLevel debug`, `/set Gameplay:bEnableMiscQuestSync true`, `/set Gameplay:bSyncPlayerCalendar true`.

| # | Ação | Aceite verificável |
| --- | --- | --- |
| 1 | A cria party; B recebe convite e aceita | log de A e B com party criada e B membro; `/players` lista os dois |
| 2 | A anda ~10 m; B observa | B mostra A em posição próxima (screenshot) e log sem erro de posição |
| 3 | Mudança de célula (porta/interior) por A, depois B segue | ambos na mesma célula; sem `failed to retrieve actor` novo |
| 4 | A mata um NPC fraco; B observa | morte igual nos dois; sem `Killing actor` inesperado |
| 5 | A entrega um item a B (ou solta e B pega) | inventário de B +1 e A -1, sem duplicar (contar nos dois) |
| 6 | B desconecta pelo UI; depois A; depois `/quit` no servidor | log de desconexão limpo, sem crash/dump, processo do servidor sai com código 0 |
| 7 | Perfil: 60 s de jogo parado e 60 s andando | CPU/RSS de cliente e servidor com amostras (TestLab `monitor.py`), unidades da seção 4 |

## 3. Hipóteses abertas (marcadas, não confirmadas)

- **Boss Draugr Overlord só animou em B.** Novo achado por leitura de logs e prints: os dois saves **não eram equivalentes**. O print da quest mostra A com "The Golden Claw" em 1 objetivo ("Find the owner of the Golden Claw", objetivo que, pelo que conheço do jogo, aparece para quem já tem a garra; não verificado) e B com 4 objetivos (inclui "Cut Arvel down" e "Retrieve the Golden Claw"). Isso sugere que A já avançou em Bleak Falls Barrow no save e B não, mas só os prints sustentam isso. No log de B, 3 draugr foram mortos por `Killing actor ... to match server state` (`Code/client/Services/Generic/CharacterService.cpp:154-160`: roda quando o servidor reporta o ator **morto**), coerente com A já ter limpado parte da cripta. A hipótese é que o Overlord segue estados de AI/script diferentes por esse motivo. **Não confirmado.** Como o teste com o mesmo save elimina esta variável, repetir antes de classificar como bug de sincronização.
- **Quest Golden Claw.** `bEnableMiscQuestSync=false` e `bSyncPlayerCalendar=false` são os padrões (`QuestService.cpp:13,42`, `GameServer.cpp:42`) e a quest é Miscellaneous; o servidor a descarta. Divergência esperada por configuração; só vira bug se persistir com ambos ligados e save idêntico.
- **Anomalias de log** (5x `failed to retrieve actor to teleport` em A; 4x `already has a spawn request in progress` em B; picks de NPC nivelado diferentes 48DE4/1FB8F e 387C7/387C8): reavaliar após o teste com save idêntico.

## 4. Unidades e critérios de medição (reconciliados)

| Grandeza | Definição usada | Onde |
| --- | --- | --- |
| Startup do servidor | tempo desde `Popen` até a porta UDP do processo estar ligada **e** a linha `Server v1.8.4 started on port N` aparecer | TestLab `lab/server.py` |
| CPU | `cpu_core_pct` = (Δ user+system) / Δ tempo × 100, em **% de um núcleo** (100% = 1 núcleo); o EVB-004 também dá % da capacidade lógica do host (÷12) | `lab/monitor.py`, EVB-004 |
| Memória | bytes; `rss` = working set, `private` = memória privada; MiB = 2^20 bytes | idem |
| Amostragem | 1 Hz; janelas curtas têm resolução grosseira de CPU | idem |

**Divergência de startup resolvida em parte.** EVB-004 mediu **53,6 s** (primeira execução, binários recém-copiados); o TestLab mediu **0,51 s** (1ª execução na sessão) e depois **0,19, 0,17, 0,17 s** (n=3, execuções quentes). Nas 3 medições quentes a porta e a linha de prontidão aparecem no mesmo instante, então os dois critérios coincidem e a diferença **não** vem do critério. A hipótese é execução fria (cache de disco/verificação do Windows no primeiro lançamento de binário novo) para o 53,6 s; **não verificada**. Não comparar 53,6 s com os valores quentes sem repetir a execução fria.

## 5. Backlog de Estabilidade 0.1 (priorizado; rascunho, NADA aprovado)

Base: `BACKLOG-v0.1-ESTABILIDADE-RASCUNHO.md` (STAB-001..017). Ordem proposta de execução: **P0** STAB-002 (A-13 já reproduzido em execução, crash do servidor), STAB-003, STAB-004, STAB-005, STAB-001; **P1** STAB-014, STAB-015, STAB-017, STAB-006..010; **P2** STAB-011, 012, 016; **P3** STAB-013.

Acréscimos propostos em 2026-11-28 (todos **provisórios**):

| ID | Pri. | Título | Origem | Aceite |
| --- | --- | --- | --- | --- |
| STAB-018 | P2 | Documentar (e avisar na UI) os padrões `bEnableMiscQuestSync=false` e `bSyncPlayerCalendar=false` | Quest Golden Claw, relógio divergente | `docs/NETWORK.md`/`COMPATIBILITY.md` descrevem; teste com ligado/desligado |
| STAB-019 | P1 | Logs estruturados do ciclo de vida de ator (spawn, posse, morte, reconciliação) com `formId`, `serverId`, época e dono, em nível debug | Boss, anomalias do smoke | reprodução do boss explicada por log; sem custo no nível info |
| STAB-020 | P2 | Teste de regressão da UI em resolução pequena (Playwright em `Code/skyrim_ui/playwright`) | correção de CSS 2026-11-28 | `Create party` visível/clicável em 1280x720 e 1366x768 |
| STAB-021 | P1 | Empacotamento: `xmake install` deve incluir `UI/` | defeito do `UI/` ausente | pacote novo abre a UI sem cópia manual |

## 6. Correção de UI em resolução pequena

Mudança não commitada: `popup.component.scss` (`overflow-y:auto; overflow-x:hidden` no `app-window` do popup). **Verificado em navegador headless** (Chromium 151 via Playwright, build `browser` com o mock, `testlab/ui/responsive-check.cjs`; antes/depois no mesmo build): o botão "Launch party" fica fora da tela e **não clicável sem a correção** em 800x450 e 640x480 (top 513 e 659 > altura 450 e 480), e **clicável com a correção** nos mesmos tamanhos. Em 1920x1080, 1280x720, 800x600 e 854x480 já era clicável sem a correção (em 854x480 o botão fica no limite da tela). Não verificado dentro do jogo (CEF) nem em outros popups.

**Correção de um erro meu:** uma regra `:root { font-size: clamp(...) }` que eu havia adicionado em `styles.scss` era código morto, porque `root.component.ts:106` aplica `font-size` inline no `documentElement` (opção de tamanho de fonte das configurações), que vence o `:root`. Removi a regra; a UI instalada em `distrib-latest\bin\UI` foi regenerada sem ela. O jogador já pode reduzir a fonte nas configurações.
Aceite no jogo (pendente, dono): janela pequena, abrir o gerenciador de jogadores, aba de party, clicar em "Launch party" (o rótulo real é "Launch party", não "Create party").
## 7. Itens que impedem fechar o gate agora

1. Smoke de 2 clientes completo (seção 2).
2. Aceite visual da correção de UI.
3. Aprovação explícita do Luiz do backlog 0.1 e do fim da Foundation.

## Validação da correção de UI dentro do jogo (2026-11-28, run2, observação; dono operando)
- Cliente A em janela 816x489. Screenshot do menu de party (Player Manager > party) mostra o texto das diretrizes com **barra de rolagem** e o botão **LAUNCH PARTY visível e posicionado dentro da janela**. É a UI com `overflow-y:auto` instalada em `distrib-latest\bin\UI`. Evidência: `D:\tmp\everbound-qa\run2\a-now.png` (contém dados pessoais de outro app; não commitar).
- Limite: observação por screenshot, sem teste do clique pelo dono e sem a mesma janela antes da correção para comparação. O dono estava operando o jogo na hora.
- **Achado:** o CEF sobe sempre com `remote_debugging_port = 8384` (`Libraries/TiltedUI/Code/ui/src/OverlayApp.cpp:31`; o `#ifdef DEBUG` está comentado, então vale também para o build de release). Porta de depuração local ativa em todo build. Para o TestLab permite controlar a UI via DevTools/Playwright (`connectOverCDP`) sem mouse; no segundo cliente a porta colide (só o primeiro processo a abre). Para segurança, vale avaliar condicionar a porta a debug (candidato STAB, provisório).
- Servidor desta rodada: `sLogLevel=debug`, `bEnableMiscQuestSync=true`, `bSyncPlayerCalendar=true`, `bAutoPartyJoin=true` (padrão true); o log confirma "Calendar sync is enabled". `uTimeScale=20` é o padrão do servidor.

## Atualização rodada 2
Join, party (indireto), troca de célula, desconexão: PASS. Combate/inventário: PARCIAL. Drop de item: reproduzido, explicado por EnableItemDrops=false (padrão). Movimento explícito, propagação da morte, entrega de item, profiling e save idêntico: pendentes. Gate NÃO atendido. Detalhes na seção 'Rodada 2' do EVB-004. Backlog provisório: STAB-022 documentar EnableItemDrops e os demais padrões experimentais junto com STAB-018; STAB-023 reduzir o nível de log de ailed to retrieve actor to teleport ou tratar o caso.

## Decisões do dono em 2026-11-28 (aprovadas explicitamente por Luiz)
1. **Correção de UI em resolução pequena: validada no jogo** (`popup.component.scss`, `overflow-y:auto`). Status: PASS por confirmação do dono.
2. **Backlog 0.1 Estabilidade aprovado como lista priorizada** (STAB-001..023, ordem em `GATE-FOUNDATION-0.0.1-REVISAO.md` seção 5) e **Foundation 0.0.1 encerrada por decisão do dono**. Ressalva registrada: o critério "smoke de 2 clientes" NÃO foi totalmente verificado (movimento explícito, propagação da morte, entrega de item, drop com `bEnableItemDrops=true`, profiling em jogo e save idêntico seguem pendentes). Esses itens passam a ser as primeiras tarefas da 0.1 (STAB-024), sem declará-los como atendidos.
3. **Commit local autorizado** na branch `everbound-dev` (sem push, sem tag, sem release). `CLAUDE.md`, `distrib-latest/`, `logs/` e dados pessoais ficam fora do commit.
