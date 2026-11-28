# Estado do backlog 0.1 Stability (STAB-001..025)

Atualizado em 2026-11-28. **Nada commitado.** Legenda de evidência: **T** = teste automatizado que falha na baseline v1.8.4 e passa corrigido; **C** = compila + testes unitários sem regressão, sem teste de comportamento; **L** = só leitura de código; **J** = precisa de validação em jogo (não feita).

Build: `xmake -y` completo OK (toolset 14.44) em 2026-11-28 com todos os patches aplicados. Unit: TPTests, Console_Tests, Resources_Tests PASS; ESLoader_Tests e TiltedReverse_Tests = falhas conhecidas. TestLab: 17 passed, 2 skipped.

| ID | Estado | Evidência | Observações |
| --- | --- | --- | --- |
| STAB-001 | BLOQUEADO (externo) | **L** (Sol 6.2: assert localizado no GameNetworkingSockets v1.4.1, `crypto_openssl.cpp:435-454`; ELF do release oficial 1.8.4 lido com readelf: `NEEDED libcrypto.so.3` dinâmico, enquanto o código fixa OpenSSL 1.1.1-w estático) | sem WSL/Docker/Linux aqui. Hipótese (NÃO confirmada, só testável no Linux): `libSTServer.so` define `EVP_DigestSignInit`/`EVP_DigestSignFinal` (OpenSSL 1.1.1-w estático) e deixa `EVP_DigestSignUpdate` indefinido, resolvido pelo `libcrypto.so.3` dinâmico do runner; misturar Init/Final do 1.1.1 com Update do 3.x pode corromper o contexto de assinatura. Se confirmado, a correção é de empacotamento/link (um só OpenSSL), não de lógica. Relatório: `STAB-001-gate-v02-relatorio.md` |
| STAB-002 | FEITO (com ressalvas) | A-13, A-14, A-16: **T** (falham na baseline, passam corrigido). A-15: **C** (o teste passa também na baseline: UB sem falha observável). A-17: **L**+**C**. A-23: **C** (só falha de leitura do opcode; payload truncado sem propagação de erro) | `GameServer.cpp`, `CommandService.cpp`, `OverlayService.cpp`, `ClientMessageFactory.cpp`, `Code/encoding/ReadCount.h` + 14 pontos |
| STAB-003 | PATCH PRONTO, NÃO APLICADO | **L** (A-01 confirmado por 2 leitores) | hook de destrutor do engine; ID 37175 não validado em 1.7.104; aplicar só com teste em jogo |
| STAB-004 | APLICADO | **C** | A-02..A-08 (eventos por FormId + null checks); **J** pendente |
| STAB-005 | APLICADO | PR #929 + `STAB-005b` (A-12, A-27): **C** | **J** pendente (engine) |
| STAB-006 | APLICADO | **C** (+ sem regressão nos testes de handshake) | A-18..A-22, A-30; correção minha de compilação em `PartyService.cpp` (`.value()`); sem teste de comportamento de party/lista |
| STAB-007 | PATCH PRONTO, NÃO APLICADO | **L** | PR #891; adiciona `kNotifyRemoveObjects` (protocolo): coordenar com opcodes e versionar |
| STAB-008 | PARCIAL | guard cirúrgico A-26 aplicado: **C** | PR #913 (51 arquivos, +7 opcodes) adiado para 0.6 |
| STAB-009 | PENDENTE | causa por leitura (`RunSpawnUpdates` exige worldspace, bloqueia interiores; `MoveTo` por frame); o patch do Neon trazia remoção espúria de arquivo e a Luna não conseguiu regenerar | muda lógica de spawn de atores: só aplicar com **J** (jogo) |
| STAB-010 | PATCH RECEBIDO, NÃO APLICADO | **L** (A-28, A-29 confirmados) | hooks/threads do cliente: aguarda revisão independente e **J** |
| STAB-011 | APLICADO | **C** (A-31 confirmado por leitura) | validação de dono/proximidade em relays do servidor; sem teste de comportamento (precisa de personagem spawnado no cliente headless) |
| STAB-012 | APLICADO (parcial) | **C** | 13 arquivos do patch do Carbon; o trecho de `FaceGenSystem.cpp` foi DESCARTADO (`break` fora de laço e pularia o `DecRef` após `IncRef`) |
| STAB-013 | APLICADO (parcial) | **C** | `STAB-013-hygiene` e `STAB-013-server-list-tls`; `summon` adiado (mover para .cpp ativaria um hook hoje sem include) |
| STAB-014 | APLICADO | **C**; Sol relata captura fatal controlada do servidor com CDB = PASS (não reexecutado) | crash do cliente em jogo, WER e Linux: NÃO exercitados |
| STAB-015 | FEITO (local) | **C**: runner local OK; patch de `windows.yml` aplicado (YAML válido) | execução na CI do GitHub NÃO verificada; falta trigger da branch |
| STAB-016 | FEITO | docs corrigidos (`DEVELOPMENT.md`, `TESTING.md`, `NETWORK.md`, `COMPATIBILITY.md`, README, CLAUDE.md) | ROADMAP/ENGINEERING sem referência a 1.6.1170 |
| STAB-017 | PARCIAL | `cc4a108a`, `4ffec0a7`, `83d8080f`, `e5e8cafe` aplicados: **C** | `25a0049a` (ABI de locks) e PR #932 (protocolo) pendentes; ID de hook 42338 do #939 precisa de **J** |
| STAB-018 | FEITO | `docs/NETWORK.md`: tabela de opções do servidor; padrões conferem com `Console::Setting` | aviso na UI não feito |
| STAB-019 | APLICADO | **C** (compila; unit sem regressão) | `TiltedOnlineApp.cpp`: nível de log do cliente por `TP_CLIENT_LOG_LEVEL` (padrão `info`, sem custo novo); `CharacterService.cpp`: linha estruturada `actor_lifecycle event=... form=... server=... epoch=... owner=...` em debug para `spawn_request`, `ownership_gained`, `owner_changed`, `kill_to_match`, `respawn_to_match`, `removed`. **J** pendente: confirmar em jogo que as linhas aparecem com `TP_CLIENT_LOG_LEVEL=debug` e não aparecem em `info`. Morte local (`ActorValueService`) ainda sem linha estruturada |
| STAB-020 | FEITO | **T**: `testlab/tests/stab-020-ui-small-resolution.cjs` (Luna, executado por mim): sem a correção (`STAB020_REVERT_FIX=1`) falha em 800x450 (clique estoura o tempo); com a correção passa em 800x450 e 640x480 | exige `ng serve --configuration=browser` na 4211 + Chromium do Playwright; ainda não integrado ao pytest/CI |
| STAB-021 | FEITO | **T-manual**: `xmake install` agora cria `bin/UI/index.html` | caminho "UI ausente" (aviso) não exercitado |
| STAB-022 | FEITO | `docs/NETWORK.md` (`bEnableItemDrops=false` etc.) | efeito em jogo das opções: **J** |
| STAB-023 | APLICADO (só log) | **C** | o log agora identifica o ator; a causa (SendToPlayers global em Relinquish) não foi alterada |
| STAB-024 | PENDENTE | rodada 3 nunca jogada | movimento, morte, drop/entrega, profiling, mesmo save |
| STAB-025 | PENDENTE | — | porta CEF 8384 aberta em release |
| STAB-026 | NOVO (relato do dono, 2026-11-28) | **L** (hipótese por leitura de código; não reproduzida com dados) | **Cadáver em posição diferente entre clientes:** no cliente B o corpo aparece em um lugar e o loot (interação) só funciona em outro. Hipótese: a posição vai por canal não confiável (`kUnreliable`, `CharacterService::RunLocalUpdates`) e a morte por canal confiável (`RequestDeathStateChange`); no remoto, `Kill()` (`ActorValueService.cpp` `OnDeathStateChange`, `CharacterService.cpp` reconciliação) dispara ragdoll físico local que termina em outro ponto, e nada reenvia a posição final de repouso do cadáver. Instrumentação aplicada (**C**): as linhas `Sending/Applying death state` agora registram a posição do ator nos dois lados. Próximo passo: rodada medindo a diferença de posição; correção candidata (não aplicada): o dono envia uma vez, de forma confiável, a posição de repouso do cadáver e o remoto faz `MoveTo` depois que o ragdoll assenta; **J** obrigatório |
| STAB-027 | NOVO (relato do dono, 2026-11-28) | **L** (hipótese por leitura; não reproduzida com dados) | **Animação de morte do jogador B não aparece em A; o personagem remoto fica "girando parado":** o remoto de um jogador nunca é morto por `Kill()` (`ActorValueService.cpp` `OnDeathStateChange` retorna se `IsPlayer()`), e a morte de jogador local usa o caminho de bleedout (`PlayerService::RunRespawnUpdates`, `IsBleedingOut()`), sem nenhum código que espelhe bleedout/ragdoll no fantoche remoto; o remoto só recebe flags de `actorState`, variáveis de animação e eventos de ação (`AnimationSystem.cpp`), e a rotação interpolada continua sendo aplicada com a posição parada. Hipóteses a verificar: o evento de animação de morte/bleedout não é enviado, é filtrado ou perde a ordem frente ao movimento (canal não confiável). Próximo passo: rodada com log em debug dos eventos de ação e flags de `actorState` do jogador que morre, nos dois clientes; **J** obrigatório; relação possível com STAB-026 (ragdoll/posição de corpos) |
| STAB-028 | NOVO (relato do dono + logs, 2026-11-28) | **L** + logs da rodada 5 | **Drop repetido do mesmo item não aparece no outro cliente:** o servidor entrega e o cliente remoto executa `DropObject`, mas o objeto não surge; hipótese: pegar item do chão não é sincronizado (`Actor.cpp` `// TODO: pick up`), o fantoche não tem o item e o motor falha em silêncio. Instrumentação aplicada (`warn` se o drop não cria referência). Correção candidata (não aplicada): garantir o item no inventário do fantoche antes do drop e/ou sincronizar o pickup; **J** |

## Validação em jogo necessária (J) antes de qualquer gate

Os patches de cliente (STAB-004, 005, 008-guard, 017) compilam mas mudam comportamento do engine. Plano: gerar dois pacotes (baseline e patched), rodar a mesma rodada nos dois (mesmo save, mesma sequência) e comparar logs/CPU/memória. Isso exige o dono jogando ou o TestLab in-game, ainda bloqueado.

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

## 2026-11-28 — Fechamento da 0.1 por decisão do dono
- Decisão do dono: Linux ignorado por ora (STAB-001 fica fora do escopo da 0.1, sem verificação); STAB-003 e STAB-024 declarados funcionando pelo dono; demais itens encerrados e 0.1 autorizada a ser commitada (somente commit local; sem push/tag/release).
- Ressalva registrada: a validação de STAB-003/024 é a observação do dono em jogo; não há log/teste automatizado nosso que a comprove. STAB-026/027/028, 007, 009, 010, 025 seguem como pendências conhecidas para a 0.2.
