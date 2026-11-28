# Relatorio STAB-009 / STAB-019 / STAB-023 — Spawn em Interiores, `OnNotifyActorTeleport` e Logs de Ciclo de Vida

**Data:** 2026-11-28  
**Worker:** Hydrogen (somente leitura na arvore de codigo; zero edicoes em `Code/` ou `Libraries/`, sem `xmake`/build, sem commit/push)  
**Arvore analisada:** `everbound-dev` (`v1.8.4` + patches aplicados em `STAB-STATUS.md`), alvo `Skyrim SE 1.7.104.0`

---

## 1. Resumo dos Achados e Patches

| Tarefa | Causa Provavel Confirmada (`arquivo:linha`) | O que NAO foi confirmado | Patch Entregue (`git apply --check` = `0`) |
| --- | --- | --- | --- |
| **STAB-009** (`#610`, `A-25`) | `CharacterService::RunSpawnUpdates` (`Code/client/Services/Generic/CharacterService.cpp:2039`) exige `PlayerCharacter::Get()->GetWorldSpace() != nullptr`, bloqueando **100%** dos retries de spawn em interiores; em exteriores, chama `pActor->MoveTo(...)` todo frame (`:2060`) enquanto `FormIdComponent` nao for criado. | Reproducao in-game com 2 clientes em transicao interior/exterior e comportamento do `WaitingFor3D` apos `CreateCharacterForEntity`. | `docs-everbound/patches/STAB-009-run-spawn-updates-interiors.patch` |
| **STAB-023** (`OnNotifyActorTeleport`) | Servidor (`Code/server/Services/CharacterService.cpp:286-298`) faz broadcast global (`SendToPlayers`) de `NotifyActorTeleport` ao soltar posse (`Relinquish`), atingindo clientes onde o ator nao esta carregado; cliente (`Code/client/Services/Generic/CharacterService.cpp:1261-1267`) loga `spdlog::error` generico sem `FormId`/`CellId`. | Se algum dos 12x/10x casos da Rodada 2 ocorreu com ator que *deveria* estar carregado (ex.: mod ausente vs celula nao residente). | `docs-everbound/patches/STAB-023-notify-actor-teleport-log.patch` |
| **STAB-019** (Logs de ciclo de vida) | Logs atuais estao dispersos em `spdlog::info`/`warn` sem formato estruturado nem `epoch`/`owner` unificados, dificultando rastrear dessincronias como o Draugr Overlord (`9BCD6`) na Rodada 1/2. | Custo real de runtime em `debug` e captura de uma rodada completa com 2 clientes. | `docs-everbound/patches/STAB-019-actor-lifecycle-debug-logs.patch` |

---

## 2. Analise Detalhada

### 2.1 `STAB-009` — Jogadores invisiveis apos carga de celula (`RunSpawnUpdates` / interiores)

- **Evidencia no codigo (`Code/client/Services/Generic/CharacterService.cpp:2029-2064`):**
  1. `invisibleView` (`:2031`) seleciona entidades remotas com `<RemoteComponent, InterpolationComponent, RemoteAnimationComponent, WaitingFor3D>` que ainda nao possuem `FormIdComponent`.
  2. Linha `:2039`: `if (const auto pWorldSpace = PlayerCharacter::Get()->GetWorldSpace())` — em **celulas interiores**, `GetWorldSpace()` retorna `nullptr`. Qualquer jogador ou ator remoto que entre em `WaitingFor3D` durante a transicao para um interior nunca e processado por `RunSpawnUpdates()`.
  3. Linha `:2050-2060`: em exteriores, quando `CreateCharacterForEntity(entity)` cria o `Actor*`, `remoteComponent.CachedRefId` recebe `pActor->formID`, mas `FormIdComponent` nao e adicionado em `CreateCharacterForEntity` (`:1630-1657`). Enquanto a entidade permanecer em `invisibleView`, `pActor->MoveTo(PlayerCharacter::Get()->parentCell, interpolationComponent.Position)` e chamado **todo frame**.
- **Correcao proposta (`STAB-009-run-spawn-updates-interiors.patch`):**
  - Verifica `pPlayerCell = PlayerCharacter::Get()->parentCell` primeiro (`continue` se nulo).
  - Em exteriores (`GetWorldSpace() != nullptr`), mantem o filtro `GridCellCoords::IsCellInGridCell`.
  - Em interiores (`GetWorldSpace() == nullptr`), verifica `WaitingFor3D::SpawnRequest.CellId` via `ModSystem::GetGameId(...) == pPlayerCell->formID`.
  - Chama `pActor->MoveTo(pPlayerCell, ...)` somente se `wasCreated` ou `pActor->parentCell != pPlayerCell`, eliminando o spam de `MoveTo` todo frame.
- **Nao confirmado:** compilacao (`xmake` nao rodado) e validacao em jogo com 2 clientes entrando/saindo de interiores (gate `J`).

### 2.2 `STAB-023` — `OnNotifyActorTeleport: failed to retrieve actor to teleport` (Rodada 2)

- **Evidencia nos logs da Rodada 2 (`docs-everbound/EVB-004-smoke-2-clientes.md:136,146`):**
  - A registrou `7x` as `13:34:53` (logo apos join de B `13:34:47`) e `5x` as `13:41:46`; B registrou `10x` as `13:41:36` (durante troca de celula em `371DD` / `3C` com dezenas de `Transferring ownership`).
- **Evidencia no servidor (`Code/server/Services/CharacterService.cpp:286-298`):**
  - Em `OnOwnershipRelease`, quando `message.Reason == OwnershipReleaseReason::Relinquish` e ha `WorldSpaceId` ou `CellId`, o servidor envia `NotifyActorTeleport` com `GameServer::Get()->SendToPlayers(notify, acMessage.pPlayer)` — **para todos os jogadores**, sem filtrar por celula ou distancia.
- **Evidencia no cliente (`Code/client/Services/Generic/CharacterService.cpp:1257-1272`):**
  - `TESForm::GetById(cActorId)` retorna `nullptr` quando o ator pertence a uma celula nao carregada localmente (ou mod ausente, onde `cActorId == 0`).
  - A linha `:1265` emite `spdlog::error(__FUNCTION__ ": failed to retrieve actor to teleport.")` sem nenhum identificador (`FormId`, `CellId`, `WorldSpaceId`), fazendo um evento esperado de troca de celula parecer erro critico.
- **Correcao proposta (`STAB-023-notify-actor-teleport-log.patch`):**
  - Rebaixa para `spdlog::debug` e registra `FormId` (`{:X}:{:X}`), `cActorId` (`{:X}`), `WorldSpaceId` e `CellId`, diferenciando `cActorId == 0` (nao resolvido/mod ausente) de ator nao carregado localmente.
  - *Nota opcional (fora do patch, para `0.3 Network`):* o servidor pode filtrar `NotifyActorTeleport` apenas para jogadores cuja celula/grid intersecta a celula de destino ou origem.

### 2.3 `STAB-019` — Logs estruturados de ciclo de vida de ator (`debug`, zero custo em `info`)

- **Desenho (`STAB-019-actor-lifecycle-debug-logs.patch`):**
  - Todas as novas linhas usam `if (spdlog::should_log(spdlog::level::debug))` antes de qualquer formatacao ou leitura extra de componentes (`m_world.try_get`), garantindo **custo zero** quando `sLogLevel=info`.
  - Formato chave-valor (`actor_lifecycle event=<...> formId=<hex> serverId=<hex> epoch=<n> owner=<...>`), cobrindo:
    1. **Spawn** (`CharacterService.cpp:600`): `event=spawn`, `playerId`, `isPlayer`, `isDead`.
    2. **Transferencia / Recusa de Posse** (`CharacterService.cpp:818,840,871`): `event=ownership_decline` / `event=ownership_transfer` com `oldEpoch`, `newEpoch`, `owner`, `role=local|remote`.
    3. **Morte / Aplicacao de Morte** (`ActorValueService.cpp:262,414`): `event=death_send` / `event=death_apply` com `epoch` e `isDead`.
    4. **Reconciliacao / Remocao** (`CharacterService.cpp:158,880`): `event=reconcile_kill` / `event=remove`.

---

## 3. Verificacao dos Patches na Arvore Atual

Todos os patches foram validados com `git -C D:\projetos\skyrimeverbound apply --check` (somente leitura):
- `docs-everbound/patches/STAB-009-run-spawn-updates-interiors.patch` -> **exit `0`**
- `docs-everbound/patches/STAB-023-notify-actor-teleport-log.patch` -> **exit `0`**
- `docs-everbound/patches/STAB-019-actor-lifecycle-debug-logs.patch` -> **exit `0`**
