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

## 2026-11-28 — Início da 0.2 Engine (aprovado pelo dono)
- EVB-ENG-01 (parcial): inventário estático gerado por `testlab/scripts/hook_inventory.py` → `EVB-ENG-01-inventario-hooks.md` (243 ponteiros AL, 77 hooks, todos ligados a um ID; 6 IDs repetidos para revisar). Evidência = só código; ABI/convenção/threads NÃO VERIFICADOS (precisa análise do binário). Nada commitado ainda.
- Próximo: análise binária (REA/IDA) do piloto candidato (STAB-010 dispatch ou STAB-003 dtor, ID 37175) e ADR de seleção.
- EVB-ENG-01 (2ª etapa, evidência binária parcial): `testlab/scripts/resolve_ids.py` lê `versionlib-1-7-104-0.bin` (formato 5 = tabela u32 por ID, validado por (tamanho-0x60)/4 == contagem) e os bytes do `SkyrimSE.exe` (sha256 846efccf…). Resultado: todos os 243 IDs resolvem para `.text`; nenhum prólogo hookado começa com jmp/int3 (nenhum patch prévio). Ex.: ID 37175 (dtor Character, STAB-003) = RVA 0x670E20, prólogo `40 57 41 56 41 57 48 83 ec 30 48 c7 44 24 20 fe`, mesmo padrão de frame do ctor 40245 (RVA 0x739180). Isto NÃO prova a convenção de chamada nem a thread; falta IDA/Ghidra. Não commitado.
- EVB-ENG-01 (3ª etapa, Ghidra): ID 37175 é o destrutor de **Actor** (grava Actor::vftable; chamado por Character-deleting-dtor 14073abc0 e PlayerCharacter-dtor 140740690), não de Character. O hook do STAB-003 atingiria todo Actor, com vtable já rebaixada; ver `EVB-ENG-01-ghidra-STAB-003.md`. Thread/ordem de liberação do ActorExtension ainda NÃO verificados.
- EVB-ENG-02 (preparação, STAB-010): adicionado diagnóstico de thread (`Utils::NoteUpdateThread`/`WarnIfOffUpdateThread`, chamado em `RunnerService::OnUpdate`, `QueueEquipmentChange` e `QueueReferenceInventoryChange`). Só observa: se um hook de equip/inventário acessar o registry ECS fora da thread do update, grava `thread_check site=... thread=... update_thread=...` (máx. 20). Compila (`xmake build SkyrimTogetherClient` ok, 123 s). Evidência C; precisa de rodada em jogo (J) para dizer se STAB-010 é real. Ainda NÃO está em pacote QA.
- Pacote QA `D:\tmp\everbound-qa\pkg-v02a\bin` (fora do repo) = build atual com o diagnóstico `thread_check`; launcher `abrir-cliente-v02a.ps1` (log debug). Aguarda rodada em jogo (sobe + equipar/desequipar + mover itens entre inventários) para decidir o piloto da 0.2.


### Evidência da retomada

- Ghidra 12.1.4 com o projeto existente copiado para o workspace e processado em modo somente leitura. O decompilado de `0x14073abc0` chama o ID 37175, depois libera 0x2B8 bytes se o flag de deleção estiver ativo e retorna o próprio argumento. `0x140740690` inicia a desmontagem com as vtables de PlayerCharacter, executa o teardown derivado e chama 37175 no fim. O retorno do callee não é observado nesses dois caminhos. As referências ao deleting-destructor incluem thunks auxiliares e entradas de dados; não estabelecem a thread. Relatório local ignorado em `testlab/reports/evb-eng-01-37175-callers.txt`. ABI completa e vida do ActorExtension seguem abertas.
- `xmake build SkyrimImmersiveLauncher` passou em releasedbg/latest. O pacote de observação foi preparado em `testlab/reports/pkg-v02a-probe/bin` a partir do v02a, trocando apenas o cliente e seu PDB entre os arquivos de runtime. SHA-256 do novo cliente `a10910d3faf0d762067577fb28ba84577a58a5f7804f063631be96cc7247df75`; executável e símbolos conferidos contra o build. `testlab/lab/logscan.py` agora distingue os três resultados por site e mantém os avisos antigos em uma categoria própria. Teste isolado do parser passou com 1 teste. A rodada em jogo aguarda um perfil isolado confirmado; uma área de trabalho virtual Windows só separa janelas.


## EVB-ENG-01/05 · Correção da auditoria e comparação V5

- Inventário corrigido para rastrear cada local `TP_HOOK` por arquivo e linha, excluir linhas comentadas e evitar que variáveis homônimas vinculem um detour à declaração de outro arquivo. Agora são 239 declarações, 198 em `.text`, 40 em `.data`, uma em `.rdata`. São 73 locais de instalação no fonte, 72 ligados ao endereço diretamente e um rehook condicional de `Memory.cpp` para Engine Fixes a revisar. Os 72 locais ligados apontam a `.text`. A contagem não confirma a instalação em runtime.
- **Achado para STAB-003 e EVB-ENG-01.** ID 40412 resolve para RVA `0x740690` (VA `0x140740690`), o caminho derivado de PlayerCharacter observado no Ghidra, que chama o destrutor-base 37175 ao final. `SkyrimVM64.cpp` registra um detour de passagem nesse alvo pelo nome `HookVMDestructor`, e o launcher usa `/WHOLEARCHIVE` para a biblioteca do cliente. A instalação em runtime, uso do retorno e compatibilidade do typedef continuam pendentes. O detour proposto de 37175 permanece sem alteração.
- **EVB-ENG-05 parcial.** O harness isolado comparou o `VersionDb` real e o leitor V5 fixado do candidato CommonLibSSE. Nove pares, 565.759 posições, 435.162 IDs mapeados, zero divergências. Medianas offline de carga de 111,48 ms e 9,41 ms, com estruturas diferentes. Evidência, versões e limites no relatório de viabilidade. A seleção do piloto permanece aberta.

Detalhes do comparativo em [EVB-ENG-05](EVB-ENG-05-address-library.md).


## EVB-ENG-03/04 · Preflight da Address Library V5 e gate

- O launcher checa a versão suportada antes de carregar a Address Library. O leitor V5 confere versão embutida, módulo SkyrimSE.exe, largura de ponteiro, encoding, contagem, tamanho completo e sucesso das leituras. Uma falha de Load limpa os mapas e metadados. O decoder V2 permanece com a lógica anterior.
- O CTest do leitor usa fixtures sintéticas. A implementação do HEAD 4b1814c9 falhou no caso de prefixo curto. A versão local rejeitou 11 entradas inválidas, confirmou que a instância ficou vazia e recarregou uma tabela válida. A comparação offline da V5 local pós-mudança com o candidato manteve 565.759 posições, 435.162 IDs mapeados e zero divergências. Medianas 122,67 ms e 10,36 ms nesta execução, com estruturas diferentes.
- O fluxo no jogo e o estado do attach continuam pendentes. Revisão e backlog preliminares em [gate Engine](GATE-ENGINE-0.2-REVISAO.md) e [backlog Network](BACKLOG-v0.3-NETWORK-RASCUNHO.md). A v0.3 depende do gate e de autorização. A rodada STAB-010 ainda exige isolamento confirmado dos saves.
- A compilação xmake build SkyrimImmersiveLauncher em releasedbg/latest terminou com sucesso (107,938 s). SHA-256 do executável local pós-preflight: b198f07048eb885d679599fbcd65f96125e0cbc629128af728b9c172c5ad9a58. A rodada de Skyrim continua pendente. O MO2 oferece saves e INIs por perfil, mas o redirecionamento precisa ser confirmado para esta versão do jogo e para o launcher Everbound antes da rodada.


## EVB-ENG-01/02 · ABI nativa e perfil de QA portátil

- Ghidra 12.1.4 confirmou quatro argumentos nativos para equip/unequip (38929/38934) e cinco para add-inventory (19708). Em remove-inventory (19689), o chamador em 0x1406A53E1 lê [RAX] após a chamada. O retorno de equip/unequip/VMUpdate ainda exige decisão de ABI. Os guards de reentrada existentes são thread_local, e os helpers de posse acessam o ECS antes da fila do Runner.
- O ID 37175 também é alcançado por dois funclets de unwind, em 0x141698727 e 0x141698733, além do wrapper Character e da transferência final do destrutor de PlayerCharacter. Isso acrescenta um caso de vida útil obrigatório para ActorExtension. Evidência estática e limites em [contratos nativos](EVB-ENG-01-contratos-nativos.md).
- TestLab agora valida o backup por SHA-256 incluindo INIs e detecta arquivos ausentes, novos e alterações de mesmo tamanho. O backup atual verificou 2.032 arquivos com zero diferenças, repetido antes e após as rodadas. Pytest direcionado: dois testes passaram (saves e logscan).
- MO2 2.5.2 portátil (SHA-256 do arquivo E6376EFD87FD5DDD95AEE959405E8F067AFA526EA6C2C0C5AA03C5108BF4A815), USVFS 0.5.6.1. Sem MO2 o processo neutro não viu o INI marcado nem o sentinela. Sob EverboundQATest viu o INI, SkyrimCustom.ini apontando para __MO_Saves e o sentinela apenas pelo caminho virtual. Um runtime/Assets/Address Library e pacote Everbound foram copiados para testlab/reports/engine-qa-v02a sem junction em Data.
- O launcher Everbound iniciou pelo perfil MO2. A sessão observou a janela de jogo (classe e título Skyrim Together), distinta do console do mod. O backup pessoal conferiu após encerramento. Segunda rodada tentou a configuração de startup com bat para QASmoke/equipar/inventário, mas não produziu os marcadores de execução ou thread_check. Houve aviso de feature level D3D11 abaixo de 11.0. Não há evidência de que o cenário tenha sido exercitado. STAB-010 e escolha do piloto continuam pendentes.
- O smoke final, já filtrando classe e título da janela Skyrim Together pelo PID do cliente, observou a janela real e encerrou pelo WM_CLOSE sem fallback forçado registrado. A verificação SHA-256 passou novamente. Os logs não contêm marcadores do cenário de gameplay nem thread_check.


## EVB-ENG-02 · Seleção do piloto com evidência em jogo

- Perfil MO2 EverboundQATest, Skyrim 1.7.104.0, cliente pré-piloto SHA-256 b198f07048eb885d679599fbcd65f96125e0cbc629128af728b9c172c5ad9a58. Captura do menu principal com Load desabilitado. A rodada interativa autorizada usou entrada só na janela cujo PID e caminho correspondiam à cópia de QA. Carga de QASmoke, adição, equipamento, desequipamento e remoção do item 1397E. Captura visual confirmou adição e equipamento. O log confirmou UnEquipHook e remoção do jogador 14.
- Log local às 22:45:02 e 22:45:03: ActorInventory e EquipManager em 14316, último Runner em 14316. Às 22:45:07: ambos os sites executaram no thread 31684, último Runner em 27068. Isso confirma chamadas de consulta fora do último contexto de update observado. A troca do ID observado do Runner impede presumir uma thread fixa. A rodada offline não prova mutação simultânea do ECS, perdas de eventos ou comportamento de transferência multiplayer.
- CDB não invasivo observou JMP nas entradas 38929, 38934, 19708, 19689 e 40412. O 37175 manteve seu prólogo de instruções sem detour. Artefatos locais ignorados em testlab/reports/engine-qa-v02a. A rodada encerrou por WM_CLOSE sem fallback forçado registrado. Backup SHA-256 de 2.032 arquivos conferiu sem diferenças.
- Teste negativo V5 no processo real: a cópia truncada para 100 bytes iniciou o processo e saiu sem janela de jogo. A observação da mensagem específica do preflight falhou, portanto a validação completa de QA2-ENG-01 continua aberta. A fixture foi restaurada e validada pelo SHA-256 original. A instalação real e os saves pessoais ficaram intactos.
- Seleção técnica: equipamento de atores primeiro, inventário de atores como próximo consumidor, em [ADR-0010](../docs/adr/0010-enginebridge-equipment-pilot.md). Os detours nativos não mudaram. Adicionei observação de World::Update para distinguir troca de thread, reentrada e sobreposição em debug. Compilação do launcher passou (8,75 s). Três testes TestLab direcionados passaram. O novo diagnóstico ainda não foi exercitado em jogo. O gate final e o A/B seguem pendentes.


## EVB-ENG-03 · Piloto de equipamento implementado (opt-in)

- EngineBridge mantém uma cópia sincronizada dos vínculos de posse locais. O cliente publica e revoga pelos sinais de FormIdComponent e LocalComponent. O produtor copia os valores do evento, captura identidade/época/revisão e usa a fila existente do Runner sem consultar o registro ECS. O consumo rejeita vínculo ausente, ambíguo ou alterado e entrega a época original ao InventoryService, que mantém a checagem existente. Detours e protocolo não mudaram. O caminho de inventário de atores ainda usa o legado.
- A seleção de TP_ENGINEBRIDGE_EQUIPMENT=1 ocorre antes de instalar hooks. O legado permanece padrão. No modo piloto, o World::Update aceita uma execução por vez sem aguardar se a outra estiver ativa, registrando reentrada ou sobreposição pelos diagnósticos de update. A fila de equipamento limita a 1.024 tarefas pendentes e registra a primeira saturação; comportamento sob saturação ainda precisa de evidência em jogo.
- CTest passou na publicação/captura em worker, renovação de época, revogação, recriação, duplicidade de FormID, mudança de FormID, republicação idêntica e alteração do stamp. Quatro testes Python direcionados de log/backup passaram. Build xmake SkyrimImmersiveLauncher em releasedbg/latest passou.
- O mesmo executável intermediário 8770cc258acc8a6d5cbd0e324ae94714788566dd9477f73def71186c3cef675c passou no smoke legado e candidato. A ativação apareceu apenas no modo piloto. A versão atual 3b2f0907bc204d7e9913b3ad8b3e1a4f1b98bc2cbb2033519b705ccb08b72f91 também abriu e encerrou pelo smoke de QA com o piloto ligado. O pacote de referência pré-piloto b198f070… foi preservado localmente. Backup pessoal de 2.032 arquivos conferiu por SHA-256 após todas as rodadas.
- World::Update migrou de 6012 para 11716 no legado e de 2676 para 23484 no piloto. A observação de startup não registrou sobreposição/reentrada. Nenhuma rodada atual observou despacho de equipamento conectado no candidato. Paridade de eventos, troca de posse/despawn reais, saturação, reconexão, comparativo A/B multiplayer e custo de gameplay continuam pendentes. O gate 0.2 segue aberto.

### QA multiplayer do candidato com CEF por processo

- TestLab executou dois clientes do pacote de QA com o piloto ativo e o mesmo perfil descartável EverboundQATest. Launcher SHA-256 `b14a8866768e7d979fd2a4fccee8a2ea699899dbb3d16c038b08eee1d4cddc4a`. O smoke mediu duas janelas simultâneas e comparou os 2.032 arquivos pessoais por SHA-256 antes e depois, com zero diferenças.
- As portas CEF 28940 e 28941 responderam no loopback, vinculadas respectivamente aos PIDs 28472 e 20436. O conector confirmou o overlay de cada processo. No servidor local 29080, as duas solicitações CEF resultaram em duas autenticações e atribuições do FormID 0:14. Ambos os clientes registraram chamadas de equipamento na aplicação inicial de estado remoto. Artefatos da rodada em `testlab/reports/enginebridge-a-b/port-probe/`.
- Os dois clientes registraram troca do thread de update e uma amostra de consulta de inventário de ator fora do último update observado. A rodada não registrou `enginebridge_equipment result=dispatched`. A cena inicial produziu aplicação de snapshot remoto. O despacho de uma mudança local de equipamento, a paridade com o legado e a medição comparativa de custo seguem pendentes. O servidor precisou do encerramento de contingência do TestLab após o timeout do comando de saída.

### Reconexão e encerramento do TestLab

- A tentativa automatizada de reconexão na porta 29081 terminou com zero processos e zero janelas de jogo observados. O log do MO2 parou após o alerta sobre RivaTuner, sem evidência suficiente para atribuir a causa. Os 2.032 arquivos pessoais conferiram por SHA-256 antes e depois. A reconexão continua sem teste conclusivo.
- O shutdown do servidor agora usa o console nativo e coleta o log em `server/logs/STServerOut.log`. Com stdout redirecionado, o /quit expirava. Com o console nativo, o mesmo helper encerrou um servidor de QA ocioso com código 0. O smoke Pytest passou e uma execução de `round.py` gravou `server_quit_exit_code=0` e `Server shutdown requested` em `testlab/reports/enginebridge-a-b/native-console-round/`. Ctrl+C retornou 0xC000013A na contraprova, compatível com o registro desabilitado do handler no runner. O desligamento com jogadores conectados ainda precisa de verificação.

### EVB-ENG-01 · Proveniência de ActorExtension

- O binário 1.7.104.0 confirma os pedidos de 0x2B8 e 0xBF0 ao GameHeap e parte das rotas de construção e liberação. O destrutor de PlayerCharacter zera o singleton (401069) antes de transferir controle a 37175.
- O esqueleto desativado de 37175 usa o singleton para distinguir a extensão do jogador. Nesse caminho ele pode confundir a extensão do PlayerCharacter com o layout genérico. Manter o detour desativado até provar proveniência da extensão, ordem, unicidade e contexto em jogo. A auditoria está em [EVB-ENG-01 · Contratos nativos](EVB-ENG-01-contratos-nativos.md).
- A revisão externa pelo Maestri segue pendente. O CLI local foi localizado, mas `list` e `debug` informaram que a sessão atual não tem `MAESTRI_PIPE`.

### EVB-ENG-03 · Despacho de equipamento entre dois clientes

- Rodada manual do candidato em `manual-handoff`, perfil EverboundQATest e servidor local 29080. O servidor autenticou dois clientes e atribuiu o ator de jogador a ambos antes da sequência. O dono confirmou o desequipamento e enviou uma captura das duas janelas na mesma célula.
- Às 23:27:24.951, `tp_client_instance_2.log` registrou `UnEquipHook` do ator local 0x14 na thread 6832. Às 23:27:24.967 o EngineBridge despachou na thread 12352, que enviou o item 0x12E49 às 23:27:24.968. Às 23:27:24.972, `tp_client.log` chamou o unequip do mesmo item no ator remoto 0xFF000827.
- Entre 23:27:24.951 e 23:27:26.848 houve seis envios correlacionados com chamadas no receptor. Incluíram os IDs 0x12E49, 0x12E4B, 0x12E46 e 0x12E4D. O 0x12E46 foi claramente desequipado, equipado e desequipado novamente no receptor. Esse recorte confirma trânsito de gameplay e uma passagem entre threads. O item 0x1397E apareceu no snapshot anterior e não foi usado como evidência deste recorte.
- Pendentes a repetição com baseline e legado, transferência de inventário, mudança de posse, reconexão, encerramento com dois jogadores e benchmark comparável. Artefato local `testlab/reports/enginebridge-a-b/manual-handoff/equipment-2327.txt`.

Na direção inversa, `tp_client.log` registrou despacho do piloto e enviou 0x12E49 às 23:28:05.905. `tp_client_instance_2.log` aplicou o unequip às 23:28:05.920. No reequipamento, o mesmo item saiu às 23:28:31.465 e chegou à chamada de equip no receptor às 23:28:31.475. O dono confirmou visualmente que as peças voltaram. O recorte está em `testlab/reports/enginebridge-a-b/manual-handoff/equipment-2328.txt`.

### EVB-ENG-04 · Falha parcial e remoção no gerenciador de detours

- Em um executável Windows mínimo e isolado, o código fornecido por `TiltedReverse.lib` instalou dois destinos válidos em torno de um destino não executável. O MinHook 1.3.3 retornou `MH_ERROR_NOT_EXECUTABLE` ao testar esse destino. As duas funções válidas retornavam 4 e 5 antes da fila e 14 e 25 depois do commit. Portanto a fila publicou os detours válidos apesar da falha intermediária.
- As chamadas continuaram retornando 14 e 25 após `FunctionHookManager::UninstallHooks()`. A função limpa o controle dos detours sem desfazer os patches. A destruição do singleton é um caminho separado que chama `MH_Uninitialize`. O método de mesmo nome do cliente está vazio. O experimento prova o comportamento do gerenciador em processo isolado. A ordem de teardown e a quiescência do Skyrim continuam pendentes.
- Preservar o piloto em QA até haver um contrato explícito de falha de attach. `TP_HOOK_COMMIT` não oferece atomicidade nem diagnóstico por hook. Artefatos locais em `testlab/reports/evb-eng-04-hook-lifecycle-probe/`.

### EVB-ENG-03 · Pacote de referência para a matriz A/B

- Separei o pacote v1.8.4, tag no commit `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`, em `testlab/reports/engine-qa-v02a/bin-v184`. Launcher, servidor, STServer.dll, EarlyLoad e TPProcess conferiram com os hashes da Foundation. O SHA-256 do launcher é `989230be85acae5b37d99863bea9bf90c3a8cd87a5e9ddb8a6196f84a535b592`. O manifesto de 300 arquivos foi verificado por segunda leitura.
- O smoke aceita `-BinDirectory bin-v184` e continua usando o mesmo runtime 1.7.104.0 e o perfil EverboundQATest. O binário original tem uma porta CEF fixa. A matriz usa o overlay no jogo para o baseline. Para legado e candidato, os dois modos usam o mesmo launcher B14A8866… e a flag muda apenas a seleção do piloto.
- A rodada do candidato permaneceu aberta, com os dois clientes autenticados. A referência está preparada em disco. A reprodução em jogo do baseline, a reconexão e a comparação ainda estão pendentes.

### STAB-010 · Transferências de inventário em dois clientes

- Rodada manual do candidato em `manual-handoff`. Às 23:31:40–47, o cliente 2 registrou a retirada de sete itens distintos do contêiner 0x4026B77 e enviou sete deltas +1 para seu ator 0x14. Em seguida, registrou a retirada dos mesmos sete itens do inventário do jogador e enviou sete deltas -1.
- A leitura independente dos arquivos correlacionou os 14 envios aos 14 registros de aplicação no cliente 1, pelos IDs, sinais e ordem. As sete remoções aparecem associadas ao ator remoto 0xFF00084B. Os tempos entre os logs de envio e aplicação foram de 6–30 ms para adições e 14–15 ms para remoções nesta amostra local. São tempos observados de log, sem comparação de desempenho entre builds.
- A remoção de 0x40177AC também registrou `TESObjectREFR.actor_inventory result=on_update` na thread 30388. Isso complementa os registros anteriores de `off_update`. O inventário de atores ainda usa o fluxo legado. O cenário verifica os deltas do inventário do jogador no cliente remoto. A contagem final do contêiner na outra janela, a ordem sob concorrência e o comparativo v1.8.4/legado/candidato seguem pendentes.
- O receptor fez chamadas de equip imediatamente antes de aplicar as sete remoções. O recorte identifica essa ordem. A causa e o efeito visual desse par ainda precisam ser comparados com o legado. Artefato local `testlab/reports/enginebridge-a-b/manual-handoff/inventory-2331.txt`.

A auditoria nativa confirmou dois caminhos pelos quais 19689 pode chegar a 38929. Um passa por `0x14022DA70` e só equipa quando há saldo remanescente em uma ramificação de remoção. O outro exclui o PlayerCharacter. A tag v1.8.4 e o candidato usam o mesmo guard de autorização do equip remoto e não suprimem o equip local por esse guard. O recorte em jogo não identifica a pilha da sequência. Detalhes em [contratos nativos](EVB-ENG-01-contratos-nativos.md#stab-010--equipamento-disparado-durante-remoção-de-inventário).

### QA2-ENG-02/03 · Janela de logs da rodada

- O TestLab agora registra início e fim em `round.json` e filtra os logs por timestamps locais completos, incluindo milissegundos. Isso mantém as entradas quando uma rodada atravessa a meia-noite. As opções antigas de hora continuam disponíveis.
- A análise passou a incluir o log do servidor. Ela conta autenticações, desconexões de jogadores autenticados e pedidos de shutdown. Os contadores de inventário e de equipamento foram separados, mantendo o contador agregado para compatibilidade.
- Um teste sintético atravessou a meia-noite e conferiu os limites inclusivos, uma nova autenticação e a exclusão do marcador NULL de desconexão. Cinco testes direcionados passaram. A análise avulsa da rodada manual confirmou duas autenticações iniciais. A reconexão continua pendente. O processo de supervisão já aberto usa a versão anterior do script, então o relatório atualizado da sessão ativa foi gerado separadamente em `manual-handoff/logscan-live.md`.

### QA2-ENG-01 · Assinaturas conferidas antes dos hooks do piloto

- O preflight do piloto opt-in no runtime 1.7.104.0 resolve seis IDs de equipamento (38928–38930, 38933–38935) e o VMUpdate 53926 pela Address Library. Em seguida, lê os bytes no processo e os compara aos prefixos auditados. A primeira divergência ou endereço indisponível informa o ID e encerra com código 4 antes de `InstallHooks2` e `TP_HOOK_COMMIT` do cliente. O launcher ainda instala separadamente seus hooks de inicialização.
- Os sete prefixos, de 16 a 36 bytes, foram comparados ao executável Skyrim SE SHA-256 `846efccf0c1374d71f892907f46549560f2fcb0a75cb87a3eed438baa0f1402f`. Cada prefixo ocorre uma vez na seção `.text` desse arquivo. A checagem nova só entra no piloto desse runtime. O caminho legado e os demais runtimes mantêm o fluxo anterior.
- O CTest verificou todos os prefixos válidos, uma alteração por assinatura, troca de dois alvos semelhantes e ID ausente. Dois testes de EngineBridge passaram. O launcher `releasedbg` compilou e foi copiado para `testlab/reports/engine-qa-v02a/bin-preflight`, com SHA-256 `7bab3590a85b7bccad2a3d34e622242f36a1d7b2951c5ffeeeae6d0d126991cb`. O pacote da sessão manual continua com o hash anterior.
- A verificação positiva e negativa no launcher do jogo, incluindo o estado de attach, segue pendente. Os testes executados cobrem o comparador e as assinaturas no arquivo.

## 2026-11-29 · v0.2 Engine, sessão de retomada

- Sessão manual 29080 encerrada com autorização do dono: `/quit` com 2 jogadores, servidor saiu com código 0; clientes notaram a queda cerca de 10,6 s depois, sem aviso de encerramento; sem dumps; saves intactos (backup 2032 arquivos).
- Preflight positivo e negativo validados em jogo (ver gate). Alteradas `main.cpp` (log de preflight, arquivo de falha, verificação pós-attach), `EquipmentPreflight.h`, `Memory.cpp` (log `actor_extension constructed`), `EquipManager.cpp` (`equip_stack`).
- `smoke_mo2.ps1` só funciona em PowerShell 7 (`pwsh`); no `powershell.exe` 5.1 falha com "método em valor nulo".
- V0 baseline em andamento. Observação do dono: cadáver gira no mesmo lugar, também no baseline. Próximo: V1/V2, attach negativo, desempenho.
- Documentos novos: EVB-ENG-03-protocolo-matriz-ab, EVB-ENG-04-auditoria-ciclo-de-vida, ADR-0011.
- V0 e V1 executadas (~10 e ~5 min); resultados em `testlab/reports/engine-qa-v02a/matriz/`. Equip antes das remoções atribuído à remoção nativa na V1 (sem piloto). `actor_extension constructed` mostrou 2765 por cliente: unicidade do tamanho como prova de tipo NÃO provada. Preflight e "attach verified" passam em jogo na V2 (2 clientes). V2 montada, aguardando roteiro. Processos auxiliares `TPProcess` ficam órfãos após fechar clientes e travam `cef_debug.log`: encerrar antes da próxima rodada.
- v0.3 offline (início autorizado pelo dono em 2026-11-29): catálogo do protocolo (`protocol_catalog.py`), fuzz das fábricas de mensagens (`Code/tests/protocol_robustness.cpp`). Dois crashes remotos corrigidos (`AnimationVariables::ApplyDiff`, `Factions::Deserialize`) e `ReadBoundedString` aplicado aos 26 `ReadString`. Ver EVB-NET-01-achados. Não verificado em jogo.
- ADR-0012 fase (a): `ProtocolVersion`/`Capabilities` no handshake (campos ao final, decodificação tolerante a legado), log no servidor. TPTests 13 casos (12 passam, 1 falha esperada N2), TestLab 32 passed, 2 skipped. Mutação de pacotes válidos: 7,7 M decodificações, 0 falhas. `net_forge.py`: v1.8.4 morre com `forge-anim`; build atual não.

## 2026-11-29 · v0.3 offline, aviso de encerramento do servidor (ADR-0012 fase a2)

- Novo opcode `kNotifyServerShutdown` (no fim do enum), capacidade bit0 `kCapServerShutdownNotice`. Capacidades efetivas = interseção cliente/servidor, guardadas em `Player`. No `/quit`, o servidor envia o aviso só a pares com o bit e mantém o loop 500 ms antes de `Close()`. O cliente registra e mostra "The server is shutting down." no chat.
- Verificação offline: TPTests 14 casos (13 passam, 1 falha esperada N2), incluindo round-trip e gate de capacidade; TestLab 40 passed, 2 skipped, incluindo `test_server_announces_shutdown_to_capable_client` (cliente headless recebe `grace_ms=500`, servidor loga "sent to 1 client"); Console_Tests e Resources_Tests passam. Soak de servidor em loopback (30 s, 164 ciclos, 0 falhas, RSS +2,9 MiB). **Não verificado em jogo** (P03-6, P03-7).
- N2: leitura além do fim não avança o Reader; truncamento não é detectável por adaptador. Ver EVB-NET-01-achados.
- Armadilha de build: `xmake -P testlab/headless` grava o exe em `build/windows/...` da raiz; copiar para `testlab/headless/build/...` antes do pytest, e voltar a configurar a raiz com `xmake f -P .`.
- Revisão da Luna (Maestri, estática) sobre o aviso: P1 admissão durante a graça corrigida (autenticação durante o encerramento é recusada); `m_requestStop` agora `std::atomic<bool>` (os dois chamadores de `Kill()` rodam na thread do loop, mas `Shutdown()` externo não está provado). Aberto: `UpdateEvent` ainda roda durante os 500 ms (P2, aceito por ora); capacidade não substitui a regra `Version == BUILD_COMMIT` (documentado no ADR-0012).
