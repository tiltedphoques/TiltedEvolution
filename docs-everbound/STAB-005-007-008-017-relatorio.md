# Relatorio STAB-005 / STAB-007 / STAB-008 / STAB-017 — Avaliacao de PRs e Backports Upstream

**Data:** 2026-11-28  
**Worker:** Hydrogen (somente leitura na arvore principal; sem build/xmake, sem edicao em `Code/` ou `Libraries/`, sem commit/push)  
**Baseline avaliada:** `everbound-dev` (`v1.8.4` @ `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`), alvo runtime `Skyrim SE 1.7.104.0`  
**Ambiente de teste de aplicacao:** Copia limpa de `v1.8.4` via `git archive` em `D:\tmp\everbound-qa\apply-check` (e `dev` `13ff0b5a` em `D:\tmp\everbound-qa\apply-check-dev`)

---

## 1. Resumo Executivo

| Tarefa | Alvo Upstream | Autor(es) | `git apply --check` vs `v1.8.4` | Muda Protocolo / ABI? | Conflito c/ Claude Code #2? | Recomendacao | Patch em `docs-everbound/patches/` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| **STAB-005** | PR `#929` (OPEN) | `absol89` (`openclaws`) | **PASS (`0`)** | Nao | **Nao** | **Integrar** (cobre `A-09`..`A-11` e parte de `A-12`; `A-12` `GetItemFromExtraData` e `A-27` ficam pendentes) | `PR-929-null-checks-magic-equip.patch` |
| **STAB-007** | PR `#891` (OPEN) | `sfedev` (Sergio Rayo) | **PASS (`0`)** | **Sim** (`+1 ServerOpcode` `kNotifyRemoveObjects`) | **Sim** (`Code/encoding/Opcodes.h`, `ServerMessageFactory.h`) | **Integrar apos coordenacao** de opcodes com `STAB-002` | `PR-891-object-lifecycle-bindings.patch` |
| **STAB-008** | PR `#913` (OPEN) | `miredirex` (Daniil) | **FAIL (`1`)** (4 arquivos; 11 vs `dev`) | **Sim** (`+7` opcodes, muda `InventoryChanges` e `ServerSettings`) | **Sim** (`Code/encoding/*`, `GameServer.cpp`) | **Postergar/Rebase `#913`** para `0.6`; aplicar **patch cirurgico adaptado** para `A-26` | `STAB-008-surgical-drop-guard.patch` |
| **STAB-017** | PR `#932` (MERGED) | `miredirex` (Daniil) | **PASS (`0`)** | **Sim** (`+2` opcodes `Request/NotifyInventorySnapshot`) | **Sim** (`Code/encoding/*`) | **Integrar em bloco** apos coordenacao de opcodes e testes de ownership | `PR-932-ownership-epoch-gaps.patch` |
| **STAB-017** | `cc4a108a` (PR `#934`) | `openclaws` (`absol89`) | **PASS (`0`)** | Nao | **Nao** | **Integrar** (prioridade 1; fix direto de crash) | `commit-cc4a108a-PR934-waypoint-crash.patch` |
| **STAB-017** | `25a0049a` (PR `#937`) | `Daniil` (`miredirex`) | **PASS (`0`)** | **Revisar ABI** (`BSSpinLock`/`BSReadWriteLock`/`ExtraDataList`) | **Nao** | **Integrar apos revisao de layout/offsets** (Address Library 1.7.104) | `commit-25a0049a-PR937-extradatalist-lock.patch` |
| **STAB-017** | `83d8080f` | `Daniil Zakharov` (`miredirex`) | **PASS (`0`)** | Nao | **Nao** | **Integrar** (2 arquivos; evita quest abortada em grupo) | `commit-83d8080f-failed-quest-start.patch` |
| **STAB-017** | `e5e8cafe` (PR `#939`) | `Constructor` | **PASS (`0`)** | Nao (novo hook ID `42338`) | **Nao** | **Integrar** (verificar ID `42338` em `1.7.104` in-game) | `commit-e5e8cafe-PR939-unpaused-menu-input.patch` |
| **STAB-017** | `4ffec0a7` (PR `#935`) | `openclaws` (`absol89`) | **PASS (`0`)** | Nao | **Nao** | **Integrar** (5 linhas, baixo risco) | `commit-4ffec0a7-PR935-summon-death-items.patch` |

> **O que NAO foi confirmado (limite desta avaliacao):** Nenhum patch foi compilado (`xmake` nao executado por regra) nem testado em jogo contra Skyrim SE `1.7.104`. `git apply --check` comprova apenas ausencia de conflito textual sobre a arvore `v1.8.4`.

---

## 2. Analise Detalhada por Tarefa

### 2.1 `STAB-005` — PR `#929` (*Fix/null check set magic equipment*)
- **Fonte:** `https://github.com/tiltedphoques/TiltedEvolution/pull/929` (OPEN, `base: dev`, `head: fix/null-check-SetMagicEquipment`)
- **Atribuicao:** `absol89` (`openclaws`)
- **Compatibilidade `v1.8.4`:** `git apply --check` -> **exit `0`** (4 arquivos, 180 linhas de diff). Nao toca `Code/encoding/*` nem arquivos do servidor.
- **Evidencia no codigo atual (`v1.8.4`):**
  - `Code/client/Games/Skyrim/Actor.cpp:704-723` (`Actor::SetMagicEquipment`): passa `TESForm::GetById(...)` direto para `EquipSpell`/`EquipShout` sem checar `nullptr` ou tipo (`MagicItem`/`TESShout`). O PR adiciona `equipHandSpell` e checagem de tipo com `spdlog::warn`.
  - `Code/client/Games/Skyrim/Forms/EnchantmentItem.cpp:17-35` (`EnchantmentItem::Create`): preenche `effects[i]` mesmo quando `effectItem.pEffectSetting` e `nullptr`. O PR filtra efeitos nulos e retorna `nullptr` se `resolvedEffects.empty()`.
  - `Code/client/Games/Skyrim/Projectiles/Projectile.cpp:100-107` (`HookLaunch`): usa apenas `TP_ASSERT(result, ...)` e `TP_ASSERT(pProjectile, ...)` antes de ler `pProjectile->fPower`. O PR substitui por `if (!result)` e `if (!pProjectile) return result;`.
  - `Code/client/Games/Skyrim/TESObjectREFR.cpp:625-627` (`GetExtraDataFromItem`): usa `TP_ASSERT(pEnchantment, ...)` antes de `SetEnchantmentData(pEnchantment, ...)`. O PR protege com `if (pEnchantment)`.
- **Lacunas conhecidas vs escopo completo de `STAB-005`:**
  - `A-12` (`Code/client/Games/Skyrim/TESObjectREFR.cpp:529-547` em `GetItemFromExtraData`): **NAO coberto pelo PR `#929`** (`pExtraEnchantment->pEnchantment` e `pEffectItem->pEffectSetting` continuam protegidos apenas por `TP_ASSERT`).
  - `A-27` (`TESObjectREFR.cpp:912-915`, `EquipManager.cpp`, `ActorMagicCaster.cpp`, `MagicTarget.cpp`): **NAO coberto pelo PR `#929`**.
- **Risco ABI/Regressao:** Baixissimo (apenas guardas de nulidade e logs `warn`).
- **Recomendacao:** **Integrar** `PR-929-null-checks-magic-equip.patch` agora (sem conflitos) e manter `A-12` (`GetItemFromExtraData`) + `A-27` abertos para o restante de `STAB-005`.

### 2.2 `STAB-007` — PR `#891` (*Fix stale replication bindings for doors and containers*)
- **Fonte:** `https://github.com/tiltedphoques/TiltedEvolution/pull/891` (OPEN, `base: dev`, `head: feat/object-lifecycle-sync`)
- **Atribuicao:** `sfedev` (Sergio Rayo)
- **Compatibilidade `v1.8.4`:** `git apply --check` -> **exit `0`** (16 arquivos, 772 linhas de diff).
- **Evidencia no codigo atual (`v1.8.4`):**
  - `Code/client/Services/Generic/ObjectService.cpp:29-33`: `OnDisconnected` tem apenas `// TODO(cosideci): clear object components`.
  - `Code/client/Services/Generic/ObjectService.cpp:40-60`: `CreateObjectEntity` busca somente por `ObjectComponent::Id == acServerId` e nao atualiza nem deduplica `FormIdComponent` quando o `ServerId` e reutilizado/reatribuido.
  - O PR extrai `ObjectSystem` (cliente), `ObjectLifecycle` (servidor), adiciona `NotifyRemoveObjects` (`kNotifyRemoveObjects`), e inclui testes unitarios em `Code/tests/object_encoding.cpp`, `Code/tests/object_lifecycle.cpp` e `Code/tests/server/object_lifecycle.cpp` (`TPServerTests`, opcional via `server_tests`).
- **Risco ABI/Protocolo/Conflito:**
  - **Quebra compatibilidade de fio:** adiciona `kNotifyRemoveObjects` em `Code/encoding/Opcodes.h` e `ServerMessageFactory.h` (cliente e servidor devem usar builds pareados; OK conforme `AGENTS.md`).
  - **Conflito de edicao paralelo:** toca `Code/encoding/Opcodes.h` e `ServerMessageFactory.h` (coordenar com `Claude Code #2`, que edita `Code/encoding/*` em `STAB-002`).
  - Nota do autor do PR: `TPServerTests` usa `Code/server/Pch.h`; validar compilacao com toolset `14.44` quando aplicar.
- **Recomendacao:** **Integrar** `PR-891-object-lifecycle-bindings.patch` apos `Claude Code #2` concluir `Code/encoding/*` em `STAB-002`.

### 2.3 `STAB-008` — PR `#913` (*Overhaul item drops sync*) vs Patch Cirurgico (`A-26`)
- **Fonte:** `https://github.com/tiltedphoques/TiltedEvolution/pull/913` (OPEN, `base: dev`, `head: overhaul-item-drops`)
- **Atribuicao:** `miredirex` (Daniil)
- **Compatibilidade `v1.8.4`:** `git apply --check` -> **exit `1`** (falha em 4 arquivos contra `v1.8.4`: `Code/encoding/Messages/ClientMessageFactory.h:69`, `ServerMessageFactory.h:58`, `Opcodes.h:53`, `Code/server/GameServer.h:68`; e falha em 11 arquivos contra `dev`).
- **Analise tecnica do PR `#913`:**
  - Escopo massivo: **51 arquivos (`+1658 / -88`)**, adiciona `DroppedItemService` no cliente e servidor, `DroppedItemComponent`, 7 novos opcodes (`kDropItemRequest`, `kDroppedItemMoveRequest`, `kPickUpDroppedItemRequest`, `kDropItemResponse`, `kNotifyDroppedItemsSpawn`, `kNotifyDroppedItemMove`, `kNotifyDroppedItemsRemove`), altera `RequestInventoryChanges`/`NotifyInventoryChanges` (remove campo `Drop`), muda `bEnableItemDrops` para `true` por padrao e remove `Actor::DropObject`/`DropOrPickUpObject`.
  - Conflita diretamente com as edicoes atuais de `Claude Code #2` (`Code/server/GameServer.cpp`, `Code/encoding/*`) e extrapola em muito a fase `0.1 Stability` (alinhado ao escopo de `0.6 Combat / inventory` e `STAB-022`).
- **Evidencia no codigo atual (`v1.8.4`) para `A-26`:**
  - `Code/client/Games/Skyrim/Actor.cpp:1110-1126`: `HookDropObject` **nao** verifica `if (!ScopedInventoryOverride::IsOverriden())` antes de chamar `QueueActorInventoryChange`, gerando eco de drop quando `OnNotifyInventoryChanges` aplica um drop remoto (`Actor::DropOrPickUpObject` -> `RealDropObject`, embora `DropObject` chame `RealDropObject`, o hook ainda e disparado se outro caminho invocar `DropObject` com override ativo).
  - `Code/client/Services/Generic/InventoryService.cpp:184-187`: `OnNotifyInventoryChanges` chama `pActor->DropOrPickUpObject(acMessage.Item, nullptr, nullptr)` sem verificar se `pActor->parentCell && pActor->GetNiNode()` estao carregados.
- **Recomendacao:**
  - **PR `#913`:** **Postergar / Rebase para `0.6`** (ou apos estabilizacao de `0.1` + coordenacao de protocolo).
  - **Patch adaptado imediato (`STAB-008-surgical-drop-guard.patch`):** **Integrar** na `0.1` — adiciona apenas a guarda `if (!ScopedInventoryOverride::IsOverriden())` em `HookDropObject` (`Actor.cpp:1112`) e fallback `AddOrRemoveItem` quando `!pActor->parentCell || !pActor->GetNiNode()` em `OnNotifyInventoryChanges` (`InventoryService.cpp:184-187`), sem mudar protocolo e sem tocar arquivos do `Claude Code #2`. (`git apply --check` -> **exit `0`**).

### 2.4 `STAB-017` — PR `#932` e Commits `v1.8.4..dev`

#### A. PR `#932` (*Close inventory and ownership sync gaps left by ownership epochs PR*)
- **Fonte:** `https://github.com/tiltedphoques/TiltedEvolution/pull/932` (MERGED no `dev` em `8b2b1b0cd9fc53ab7518a2c980486d07e5edea97`, 6 commits)
- **Atribuicao:** `miredirex` (Daniil)
- **Compatibilidade `v1.8.4`:** `git apply --check` -> **exit `0`** (26 arquivos, `+564 / -204`).
- **Risco ABI/Protocolo:**
  - **Muda protocolo:** adiciona `kRequestInventorySnapshot` / `kNotifyInventorySnapshot` (`Opcodes.h`, `ClientMessageFactory.h`, `ServerMessageFactory.h`) e altera assinaturas de `InventoryChangeEvent` / `EquipmentChangeEvent`.
  - **Conflito de edicao paralelo:** toca `Code/encoding/*` (coordenar com `Claude Code #2`).
  - Inclui ponto positivo importante: `21d85fa6` resolve ownership de hooks de inventario/equip na main thread (alinhado com `STAB-010` / `A-28`), e `b1f70409` evita donos duplicados apos remocao de ator.
- **Recomendacao:** **Integrar em bloco** (`PR-932-ownership-epoch-gaps.patch`) apos `Claude Code #2` finalizar `Code/encoding/*`, exigindo compilacao + testes de ownership com 2 clientes.

#### B. Candidatos isolados de `v1.8.4..dev` (sem conflito com `Claude Code #2`)
Todos passaram `git apply --check` (`exit 0`) contra `v1.8.4`:

1. **`commit-cc4a108a-PR934-waypoint-crash.patch`** (`cc4a108a`, `openclaws` / `absol89`):
   - *Escopo:* `PlayerCharacter.cpp:249-256`, `MapService.cpp:35-76`. Evita envio de waypoint nulo e valida `TESWorldSpace`/`TESObjectCELL` antes de `SetWaypoint`.
   - *Risco:* Muito baixo. *Recomendacao:* **Integrar** (prioridade 1).
2. **`commit-25a0049a-PR937-extradatalist-lock.patch`** (`25a0049a`, `Daniil` / `miredirex`):
   - *Escopo:* 14 arquivos. Substitui `BSRecursiveLock`/`BSReadWriteLock` caseiros de `Primitives.*` por `BSCore/BSAtomic.h` e usa as funcoes nativas da engine (`68233`, `68234`, `68239`, `68240`) para `BSReadWriteLock` em `ExtraDataList`, alem de trocar `TESObjectREFR::refLock` por `uint64_t unk90`.
   - *Risco ABI:* Medio (altera layout de headers de engine; `BSAtomic.h` traz `static_assert(sizeof(...) == 0x8/0x28)`). Necessita validar os IDs `68233/68234/68239/68240` na Address Library `1.7.104` em execucao.
   - *Recomendacao:* **Integrar apos revisao de ABI e smoke in-game**.
3. **`commit-83d8080f-failed-quest-start.patch`** (`83d8080f`, `Daniil Zakharov` / `miredirex`):
   - *Escopo:* `QuestService.cpp:113-118`, `QuestService.h:37-38`. Ignora `TESQuestStartStopEvent` quando `apEvent->started && apEvent->failed`.
   - *Risco:* Baixo. *Recomendacao:* **Integrar**.
4. **`commit-e5e8cafe-PR939-unpaused-menu-input.patch`** (`e5e8cafe`, `Constructor`):
   - *Escopo:* `PlayerControls.cpp`, `UI.cpp`, `UI.h`. Adiciona hook em `PlayerControls::ProcessInputEvent` (ID `42338`) para nao vazar cliques/scroll em menus nao-pausados.
   - *Risco ABI:* Baixo-medio (novo hook `42338`; validar em `1.7.104` in-game). *Recomendacao:* **Integrar apos verificacao em jogo**.
5. **`commit-4ffec0a7-PR935-summon-death-items.patch`** (`4ffec0a7`, `openclaws` / `absol89`):
   - *Escopo:* `Actor.cpp:1274-1280` (`HookAddDeathItems` ignora `IsCommandedActor()`).
   - *Risco:* Baixo. *Recomendacao:* **Integrar**.

*(Descartado conforme `BACKLOG` e `EVB-FND-03`: `35ea49bf` / PR `#950` Angular 22 + Node 26, por quebrar a toolchain `pnpm 9` da baseline.)*

---

## 3. Lista de Patches Entregues (`docs-everbound/patches/`)

Todos verificados com `git -C D:\tmp\everbound-qa\apply-check apply --check` -> **`exit code: 0`**:
- `docs-everbound/patches/PR-929-null-checks-magic-equip.patch`
- `docs-everbound/patches/PR-891-object-lifecycle-bindings.patch`
- `docs-everbound/patches/STAB-008-surgical-drop-guard.patch`
- `docs-everbound/patches/PR-932-ownership-epoch-gaps.patch`
- `docs-everbound/patches/commit-cc4a108a-PR934-waypoint-crash.patch`
- `docs-everbound/patches/commit-25a0049a-PR937-extradatalist-lock.patch`
- `docs-everbound/patches/commit-83d8080f-failed-quest-start.patch`
- `docs-everbound/patches/commit-e5e8cafe-PR939-unpaused-menu-input.patch`
- `docs-everbound/patches/commit-4ffec0a7-PR935-summon-death-items.patch`
