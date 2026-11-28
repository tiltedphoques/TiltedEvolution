# EVB-004 — Smoke Test de 2 Clientes (`v1.8.4` / `latest` `1.7.104`)

**Data:** 2026-11-28  
**Worker:** Neon 2  
**Build testado:** `everbound-dev` @ `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (`v1.8.4`), compilado com `--skyrim_version=latest --vs_toolset=14.44` (`SkyrimTogether.exe` SHA256 `989230be85acae5b37d99863bea9bf90c3a8cd87a5e9ddb8a6196f84a535b592`).  
**Regra aplicada:** Nenhuma improvisacao em passo incerto/arriscado; nenhum save, INI ou arquivo do jogo foi alterado.

---

## 1. Status por Etapa

| Etapa | Status | Evidencia / Motivo |
| --- | --- | --- |
| **Build `latest` (`1.7.104`) + UI + `STServer.ini`** | **PASS** | Compilado e empacotado em `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\` e `distrib-latest\bin\` (ver `EVB-002-build-baseline.md` secao 8). |
| **Verificacao de plugins SKSE (`Data\SKSE\Plugins`)** | **PASS** | Somente 24 arquivos `.bin` da Address Library (`14` `versionlib-1-6/1-7-*.bin` + `10` `version-1-5-*.bin`). **0 DLLs de terceiros** — quarentena nao necessaria. |
| **Servidor dedicado local (`127.0.0.1:10578`)** | **PASS** | `SkyrimTogetherServer.exe` iniciou limpo na porta `10578`, permaneceu ativo por 3s e encerrou limpo. Log salvo em `D:\tmp\everbound-qa\smoke-2026-11-28\server-stdout.log`. |
| **Join (2 clientes em `127.0.0.1:10578`)** | **BLOCKED** | Ver bloqueios objetivos na secao 2 (`Computer Use is off` + `Steam NOT RUNNING`). |
| **Party (criar / aceitar grupo)** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo (`Join`). |
| **Movimento sincronizado** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo. |
| **Troca de celula (interior/exterior)** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo. |
| **Combate basico** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo. |
| **Inventario** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo. |
| **Desconexao limpa** | **BLOCKED** | Depende de controle interativo das 2 janelas do jogo. |

---

## 2. Evidencia Objetiva dos Bloqueios (por que paramos sem improvisar)

1. **Sem automacao de interface grafica (`Maestri Computer Use` desligado):**
   ```powershell
   maestri computer apps
   # exit code: 1
   # maestri: error: Computer Use is off. Ask the user to turn it on in Maestri Settings › Agents › Control.
   ```
   Sem Computer Use habilitado (e com o usuario ausente), nao ha mecanismo seguro para interagir com 2 janelas DirectX 3D do Skyrim SE (carregar saves, abrir overlay `Right Ctrl`, conectar em `127.0.0.1`, criar party, mover personagens, trocar celula, testar combate/inventario e desconectar).
2. **Steam fechado + protecao de `2,014` saves pessoais:**
   - `Get-Process -Name "steam"` -> **`Steam NOT RUNNING`**.
   - `<MyDocuments>\My Games\Skyrim Special Edition\Saves` contem **`2,014` arquivos** incluindo **`steam_autocloud.vdf`**.
   - `SkyrimPrefs.ini` esta com `bFull Screen=1`, `bBorderless=1`, `iSize W=1920`, `iSize H=1080`.
   - Iniciar o Steam ou o jogo sem interacao humana/Computer Use arrisca janela de login/2FA, sincronizacao Steam Cloud ou deixar processos fullscreen travados sem conseguir executar as 7 etapas do smoke test.
   - Por seguranca, **nenhum backup/edicao de `SkyrimPrefs.ini` ou modificacao em `Saves\` foi executada ainda** — o ambiente do jogo permanece 100% intocado.

---

## 3. Evidencia do Smoke do Servidor Local (`PASS`)

Log literal em `D:\tmp\everbound-qa\smoke-2026-11-28\server-stdout.log`:
```text
[2026-11-28 00:12:58.766] [info] [tid 22072]  Server v1.8.4 started on port 10578
[2026-11-28 00:12:58.767] [warning] [tid 22072]  bAnnounceServer is set to false. The server will not show up as a public server. If you are just playing with friends, this is probably what you want.
[2026-11-28 00:12:58.768] [info] [tid 22072]  Loaded 0 resources
> Server started, type /help for a list of commands.
```

---

## 4. Prontidao e Passos Exatos para Desbloquear (Acao Humana)

A maquina esta pronta do ponto de vista de hardware e binarios (`31.87 GB` RAM total / `14.54 GB` livre; `Data\SKSE\Plugins` limpo; pacote `latest 1.7.104` pronto em `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\`). Para executar o smoke de 2 clientes:

1. **Backup obrigatorio antes de abrir o jogo:** copiar `<MyDocuments>\My Games\Skyrim Special Edition\{Saves, SkyrimPrefs.ini, Skyrim.ini}` e `<LOCALAPPDATA>\Skyrim Special Edition\{Plugins.txt, loadorder.txt}` para `D:\tmp\everbound-backup-<data>\`.
2. **Abrir o Steam** (logado) e ajustar temporariamente `bFull Screen=0` em `SkyrimPrefs.ini` (reverter ao final).
3. **Subir o servidor local:** executar `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\SkyrimTogetherServer.exe`.
4. **Abrir 2 instancias de `SkyrimTogether.exe`** (`D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\SkyrimTogether.exe`), carregar saves pos-Helgen (ex.: `Riverwood`/`Whiterun`), conectar ambos em `127.0.0.1` via `Right Ctrl`, e validar: `join` -> `party` -> `movimento` -> `troca de celula` -> `combate` -> `inventario` -> `desconexao limpa`.
5. Salvar logs (`build\windows\x64\releasedbg\logs\`) e screenshots em `D:\tmp\everbound-qa\smoke-<data>\` e atualizar a tabela da secao 1.

---

## 5. Execução parcial reportada pelo dono (2026-11-28, 1 cliente, sem servidor) — PASS parcial

Fonte: relato do Luiz e o log do cliente que ele colou (redigido aqui: sem Steam ID, sem caminhos pessoais). Não há dump de crash nem log de erro fatal.

| Etapa | Resultado | Evidência |
| --- | --- | --- |
| Launcher abre o Skyrim 1.7.104 com o mod | **PASS** | log do cliente: hooks do SKSE instalados, Address Library carregado, "init complete" |
| Interface do mod (CEF/UI) | **PASS após correção** | 1ª tentativa: tela de "arquivo não pode ser acessado" porque `distrib-latest\bin\` não tinha a pasta `UI\`. Copiada a UI compilada (hash do `index.html` igual ao de `build\`); na 2ª tentativa o dono relata "tudo apareceu normal e funcionando bem" |
| Carregar um quicksave até a criação de personagem | **PASS** (relato do dono) | log: "Finished loading, triggering visit cell"; dezenas de `Spawn Actor` (NPCs de Helgen) sem erro |
| Conexão a um servidor, party, movimento sincronizado, troca de célula, combate, inventário, desconexão limpa | **NOT RUN** | nenhuma linha de conexão no log; só 1 instância |
| **Smoke de 2 clientes** | **NOT RUN / ainda BLOCKED** | falta rodar servidor + 2 instâncias |

Observações do log (não são falhas fatais, mas ficam registradas):
- `Failed to create Discord instance (4)`: esperado quando o Discord não está aberto.
- `Timed out waiting for game mapping!`: aparece nas duas execuções, sem efeito visível; causa não investigada.
- `BehaviorVar::Patch: ... no original behavior found for behavior hash 5454618fd4f8ce45 (formID 108fd3)` (aviso): ator "Wisp" com comportamento não sincronizado; não investigado.
- A pasta `distrib-latest\bin` não inclui `UI\` por padrão: o `xmake install` não a copia. É defeito de empacotamento a corrigir (ver `docs/KNOWN_ISSUES.md`).

## Execução de 2 clientes pelo dono (2026-11-28, logs colados) — PASS PARCIAL

Fonte: logs de servidor e de 2 clientes colados pelo dono (não guardados no repo; contêm nomes e Steam ID). Build `latest` 1.7.104, servidor v1.8.4 na 10578, ambos os clientes em `localhost`, saves modded do dono, 0 recursos carregados. Clientes chamados A e B.

| Etapa | Resultado | Evidência no log |
| --- | --- | --- |
| Servidor sobe | PASS | `Server v1.8.4 started on port 10578`, 12:59:04 |
| Join A e B | PASS | `New player ... connected with 10 mods` x2 (13:00:59 e 13:02:37); ambos receberam `Received local actor` |
| Jogador remoto aparece no outro | PASS | A: `CharacterSpawnRequest ... Applied 3D ... New entity remotely managed`; B idem, 13:03:40 |
| Troca de célula | PASS | B executou `revealPlayers` e `teleportToPlayer` (13:03:39) e foi para a célula de A; 17 transferências de posse de atores locais em lote |
| Party | NÃO CONCLUÍDO | só `launchParty` em A (13:02:57); sem evidência de B entrar |
| Movimento | SEM EVIDÊNCIA | os logs não registram posição de jogador |
| Combate | NÃO EXERCITADO | nenhum evento de combate |
| Inventário | INCONCLUSIVO | B enviou `item request` +1 x3 e depois -3 (item 6F993, alvo 1348C) logo após conectar; nenhuma validação de resultado |
| Desconexão limpa | SEM EVIDÊNCIA | os logs terminam sem desconexão nem `/quit` |
| Crash | Nenhum nos logs colados | dumps não verificados |

Anomalias observadas (candidatas, NÃO confirmadas como bugs; provisório):
- A: 5 erros `CharacterService::OnNotifyActorTeleport: failed to retrieve actor to teleport` (13:03:40.831-843) durante o teleport de B.
- B: 4 mensagens `Character with form id ... already has a spawn request in progress` (13:03:40.823): pedidos de spawn duplicados (barrados).
- B: `Killing actor ... to match server state` em 3 draugr e reconciliação de NPC nivelado com picks diferentes entre clientes (dono do ator: 48DE4 vs 1FB8F local; 387C7 vs 387C8).
- Ambos: `Failed to create Discord instance (4)` e `Timed out waiting for game mapping!` (já vistos antes).
- Cliente: `gpu_blocklist.cc: Unable to get gpu adapter` (CEF).
- Saves usados: segundo o dono, só havia mods de UI antes (sem impacto de gameplay), então são válidos para o teste. Os saves já são avançados (não um novo jogo).

Veredito: o gate da Foundation 0.0.1 NÃO fecha só com isto. Join e visibilidade mútua e troca de célula estão evidenciados; faltam party, movimento, combate, inventário e desconexão limpa.

## Bugs reportados pelo dono nos 2 clientes (2026-11-28, 2 screenshots; A = host à esquerda, B = cliente à direita)

**1. Animação do boss (Draugr Overlord) — NÃO CONFIRMADO, causa desconhecida.**
- Relato: o boss executou a animação só em B; em A (host) ele não executou/ficou invisível. Screenshot: B mostra a barra "Draugr Overlord" e o boss; A não mostra o boss.
- Contexto do log: o Overlord (form 9BCD6) nasceu em A ao carregar o save (13:00:30) e A o registrou no servidor (entity A). Quando B foi para a célula de A (13:03:40), B pediu o mesmo form (`Request id: 9BCD6`) e recebeu `Received remote actor ... Leveled actor 9BCD6 already matches owner's pick DDD57`. Ou seja, A deveria ser o dono; B o trata como remoto. Nos 3 outros draugr B registrou `Killing actor ... to match server state`; no Overlord não.
- Não há log de animação/ação nos trechos colados. Hipóteses (NÃO verificadas): estado de AI/script do boss diferente entre os dois mundos (saves em momentos distintos); evento de animação do dono não chegando ou aplicado só no remoto; ator duplicado (cópia local do save de B + remota).
- Para reproduzir: mesmo save base nos dois, servidor com `sLogLevel` trace/debug, e guardar logs de A e B no momento em que o boss ativa.

**2. Quest não sincronizou — provavelmente configuração padrão, não bug.**
- Relato/evidência: "The Golden Claw" está em estados diferentes (A: 1 objetivo "Find the owner of the Golden Claw"; B: 4 objetivos). A quest é "Miscellaneous". Os relógios in-game também diferem (A: 5th Last Seed 4E 202; B: 18th Last Seed 4E 201).
- Código: `Code/server/Services/QuestService.cpp:13,42` descarta quests none/misc a menos que `Gameplay:bEnableMiscQuestSync` seja true (padrão **false**, "Experimental"). O cliente registra `queuing type none/misc quest` mas o servidor as ignora. `bSyncPlayerCalendar` também é **false** por padrão (`GameServer.cpp:42`), o que explica o relógio diferente.
- Falta confirmar: repetir com `/set Gameplay:bEnableMiscQuestSync true` e `/set Gameplay:bSyncPlayerCalendar true` e ver se a quest converge. Se divergir mesmo com a opção ligada, aí é bug. Se for o comportamento esperado, falta documentar (docs/COMPATIBILITY ou NETWORK) e avisar o jogador na UI. Backlog candidato (provisório): documentar/expor esses dois padrões.

## Rodada 2 (2026-11-28 13:32–13:45, dono operando; evidência: logs dos clientes e do servidor lidos do disco)

Servidor via TestLab na 10578: `sLogLevel=debug`, `bEnableMiscQuestSync=true`, `bSyncPlayerCalendar=true`, `bAutoPartyJoin=true`; **`bEnableItemDrops=false` (padrão)**. Cliente A = `tp_client.log`, B = `tp_client_instance_2.log` (`distrib-latest\bin\logs`). Janela do jogo em 816x489.

| Etapa | Resultado | Evidência |
| --- | --- | --- |
| Servidor sobe / join A e B | PASS | `New player ... connected` 13:33:39 (A) e 13:34:47 (B) |
| Party | PASS (indireto) | A `launchParty` 13:33:46; `Remote quest started/updated` chegam nos dois (sync de quest só vai a membros da party). Sem linha explícita de "entrou na party" |
| Movimento | SEM EVIDÊNCIA direta | logs não registram posição de jogador |
| Troca de célula | PASS | B em célula 371DD às 13:40:18; depois worldspace 3C (Riverwood/Whiterun); dezenas de `Transferring ownership` e `Successfully teleported` |
| Combate | PARCIAL | A: `Sending death state true for local actor 9BCD6` (13:37:10), com equip/loot do boss. Propagação para B NÃO evidenciada (B não loga `Killing actor 9BCD6`) |
| Inventário | PARCIAL | `Sending item request` em ambos; recompensa de quest `item F count 400` enviada por A e B no mesmo instante (13:42:37); sem teste de entrega entre jogadores |
| Drop de item (relato do dono) | REPRODUZIDO e explicado por config | A dropou itens e B não os viu no chão. `Code/server/Services/InventoryService.cpp:92`: `notify.Drop = bEnableItemDrops && !isRemoteNpcInteraction ? message.Drop : false;` com `bEnableItemDrops` padrão **false** ("Experimental"). Falta retestar com `Gameplay:bEnableItemDrops=true` |
| Desconexão limpa | PASS (servidor) | `Connection ended ... disconnected` B 13:44:01, A 13:44:10; nenhum `.dmp` novo; processos do cliente sem captura de código de saída |
| `/quit` do servidor | PASS (1 vez, manual) | `Server shutdown requested`, código 0, via `AttachConsole`+`WriteConsoleInputW`. **Não reprodutível pelo helper do TestLab** (timeout em 3 tentativas) |
| Profiling em jogo | NOT RUN | sem monitor durante a rodada |

Saves: **A = personagem do host, B = outro personagem** (o de Riverwood): de novo NÃO eram o mesmo save. Evidência extra: B `Failed to retrieve Actor 105A25, it will not be spawned, possibly missing mod` (ator dinâmico criado em A que não existe em B; a mensagem "missing mod" engana) e, mesmo nesta rodada, B `Killing actor 9B0F9/9BCB9/38E5F to match server state`. Não dá para atribuir o boss/quests a bug de sync sem save idêntico.

Anomalias (candidatas, NÃO confirmadas como bug): `OnNotifyActorTeleport: failed to retrieve actor to teleport` repetido (A: 7x às 13:34:53 e 5x às 13:41:46; B: 10x às 13:41:36), nível error mas pode ser benigno (ator não carregado localmente); `Actor to remove not found in form ids map FF000D53` (A 13:36:37); `ObjectService::OnActivateNotify: could not find actor server id 8` (B 13:40:18); `Character with remote id 8 is already spawned` x2 (B 13:41:08/11); dezenas de `already has a spawn request in progress` (guardas funcionando).

**Efeito nos saves pessoais:** a rotação de autosaves do jogo apagou 4 `.ess` antigos (Autosave1/2 do personagem do host, de 2023 e Autosave3/2 do outro personagem de 2025) e criou 15 arquivos novos. Os 4 foram **restaurados do backup** (cópia, sem sobrescrever nada); todos os 2014 arquivos originais estão presentes com o mesmo tamanho; os 15 novos permanecem. Lição: o jogo gira autosaves mesmo "só testando"; para novos testes usar cópia da pasta `Saves` ou perfil isolado.

TestLab: `lab/server.py` ganhou `extra` (configurações de ini), `lab/console_quit.py` e `quit_graceful()`; o teste do servidor registra o código do `/quit` como evidência sem exigi-lo. `pytest`: 13 passed, 2 skipped (in-game, BLOCKED por desenho). O CEF expõe DevTools em 8384 (permite controlar a UI sem mouse).

Gate: continua **NÃO atendido** (sem movimento explícito, propagação da morte, entrega de item entre jogadores, profiling, save idêntico).
