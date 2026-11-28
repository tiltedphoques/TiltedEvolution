# Relatório de Validação e Patches — `STAB-010`, `STAB-011`, `STAB-012` e `STAB-005b`

- **Branch / Árvore:** `everbound-dev` (baseline `v1.8.4` + patches já aplicados na árvore de trabalho conforme `docs-everbound/STAB-STATUS.md`)
- **Data:** 2026-11-28
- **Regras respeitadas:** `Code/`, `Libraries/` e `.github/` não foram editados; `xmake`/build não foi executado; nenhuma operação git de escrita.
- **Patches entregues (todos verificados com `git apply --check` = exit `0` contra a árvore ATUAL):**
  - `docs-everbound/patches/STAB-010-discovery-and-hook-thread-safety.patch`
  - `docs-everbound/patches/STAB-011-server-ownership-and-dup-character.patch`
  - `docs-everbound/patches/STAB-012-client-hygiene-and-esloader.patch`
  - `docs-everbound/patches/STAB-005b-remaining-null-checks.patch`

---

## O que NÃO foi confirmado (limites desta tarefa)
1. **Compilação e testes unitários/in-game:** não executados (proibido rodar `xmake`/build nesta tarefa).
2. **Reprodução em runtime/jogo:** nenhum dos crashes, races ou desyncs foi reproduzido em jogo ou no TestLab nesta etapa; a validação é 100% estática por leitura do código atual.
3. **Efeito de `ActorValueService::OnDisconnected` (`TODO: this crashes sometimes`):** a causa do crash intermitente em `m_world.clear<ActorValuesComponent>()` (`ActorValueService.cpp:69-73`) não foi reproduzida nem isolada em runtime; o patch adiciona apenas `m_smallHealthChanges.clear()`.

---

## 1. `STAB-010` (`A-28` e `A-29`) — Null-checks de descoberta/package e thread-safety em hooks

### `A-28`: Null-pointer dereferences em `DiscoveryService` e `CharacterService` — **CONFIRMADO**
- `Code/client/Services/Generic/DiscoveryService.cpp:113-117` (`VisitExteriorCell`): `pCell` não é checado após `ModManager::Get()->GetCellFromCoordinates(...)` antes de `pCell->formID`.
- `Code/client/Services/Generic/DiscoveryService.cpp:192-196` (`DetectGridCellChange`): `PlayerCharacter::Get()` e `pCell` (após `GetCellFromCoordinates`) não são checados antes de `pCell->formID`.
- `Code/client/Services/Generic/DiscoveryService.cpp:214-216, 245` (`VisitForms`): `visitor(PlayerCharacter::Get())` passa ponteiro sem checar nulo antes de `apReference->formID`.
- `Code/client/Services/Generic/CharacterService.cpp:1094-1107` (`OnNotifyNewPackage`): `pActor` (`Cast<Actor>(pForm)`) e `pPackage` (`Cast<TESPackage>(pPackageForm)`) não são checados antes de `pActor->SetPackage(pPackage)`.

### `A-29`: Acesso direto a `World::Get().view<...>()` em threads de hooks — **CONFIRMADO**
- `Code/client/Utils.cpp:57-83`: `GetLocalOwnershipToken` e `GetRemoteOwnershipToken` iteram `World::Get().view<FormIdComponent, LocalComponent/RemoteComponent>()` sem sincronização.
- Chamados diretamente dentro de hooks do engine antes de `RunnerService::Trigger`:
  - `Code/client/Games/Skyrim/Actor.cpp:63-75` (`QueueActorInventoryChange`, chamado em `1101`, `1124`, `1148`)
  - `Code/client/Games/Skyrim/EquipManager.cpp:51-60` (`QueueEquipmentChange`, chamado em `183`, `216`, `241`, `267`, `290`, `316`)
  - `Code/client/Games/Skyrim/PlayerCharacter.cpp:184-190` (`HookPickUpObject`)
  - `Code/client/Games/Skyrim/TESObjectREFR.cpp:43-59` (`QueueReferenceInventoryChange`, chamado em `1069`, `1095`)
- **Patch mínimo (`STAB-010-discovery-and-hook-thread-safety.patch`):**
  - Adiciona guardas de nulidade em `DiscoveryService.cpp` e `CharacterService.cpp`.
  - Adiciona `bool AllowRemoteTransfer = false;` em `Code/client/Events/InventoryChangeEvent.h`.
  - Remove `Utils::GetLocalOwnershipToken`/`GetRemoteOwnershipToken` dos 4 arquivos de hook, passando apenas `AllowRemoteTransfer = (apTransferReference == PlayerCharacter::Get())` quando aplicável, e resolve `LocalComponent`/`RemoteComponent` (`ServerId`, `OwnershipEpoch`) na main thread dentro de `InventoryService::OnInventoryChangeEvent` e `InventoryService::OnEquipmentChangeEvent` (`Code/client/Services/Generic/InventoryService.cpp:59-130`).

---

## 2. `STAB-011` (`A-31`) — Validação de ownership/proximidade e entidade órfã no servidor

- **`Code/server/Services/CharacterService.cpp:525-536` (`OnNewPackageRequest`), `590-603` (`OnDialogueRequest`), `605-618` (`OnSubtitleRequest`) — CONFIRMADO:**
  - Nenhum dos três verifica `OwnerComponent`/`CharacterComponent` antes de chamar `SendToPlayersInRange`. Qualquer cliente pode forjar AI package/diálogo/legenda para entidades de outros donos.
- **`Code/server/Services/CharacterService.cpp:620-711` (`CreateCharacter`) — CONFIRMADO:**
  - Quando `isPlayer` (`0x14`), não verifica `acMessage.pPlayer->GetCharacter().has_value()`, permitindo que `AssignCharacterRequest` duplicado sobrescreva `m_character`, deixe a entidade anterior órfã no `World` e dispare `PlayerEnterWorldEvent` novamente.
- **`Code/server/Services/ActorValueService.cpp:77-100` (`OnHealthChangeBroadcast`) — CONFIRMADO:**
  - Não retorna quando `it == actorValuesView.end()`, nem valida `std::isfinite(message.DeltaHealth)`.
- **`Code/server/Services/CombatService.cpp:15-56` (`OnProjectileLaunchRequest`) — CONFIRMADO:**
  - Não verifica `OwnerComponent`/`CharacterComponent` de `ShooterID`.
- **`Code/server/Services/MagicService.cpp:24-85` (`OnSpellCastRequest`, `OnInterruptCastRequest`, `OnAddTargetRequest`, `OnRemoveSpellRequest`) — CONFIRMADO:**
  - Nenhum dos 4 verifica `OwnerComponent`/`CharacterComponent`. Em `OnAddTargetRequest`, o cliente pode enviar quando o alvo é local OU quando o conjurador é o jogador local (`MagicTarget.cpp:116-126`), então o servidor deve aceitar se `TargetId` existir e (`Target` for do remetente OU `Caster` for do remetente).
- **Patch mínimo (`STAB-011-server-ownership-and-dup-character.patch`):**
  - Valida `OwnerComponent, CharacterComponent` e `GetOwner() == acMessage.pPlayer` nos relays owner-authoritative, permite `Target` ou `Caster` owned em `OnAddTargetRequest`, bloqueia `CreateCharacter` duplicado para `0x14`, e checa `std::isfinite` + `actorValuesView.end()` em `OnHealthChangeBroadcast`.

---

## 3. `STAB-012` (`A-32` e `A-33`) — Higiene de cliente e `ESLoader`

### `A-32` — **CONFIRMADO**
1. `Code/client/Services/TransportService.h:61-63`: `m_localPlayerId` sem inicializador (`{0}`).
2. `Code/client/Services/Generic/TransportService.cpp:151-165` (`OnConnected`): `pPlayer`, `pPlayer->parentCell`, `TimeData::Get()` e seus `TESGlobal*` sem null-check.
3. `Code/client/Services/Generic/TransportService.cpp:252-256` (`HandleAuthenticationResponse`): faltam chaves em `if (acMessage.MO2Active)`, fazendo `"MO2"` ser sempre concatenado.
4. `Code/client/Services/MagicService.h:104-169` & `MagicService.cpp:34-58`: não assina `DisconnectedEvent` e nunca limpa `m_queuedEffects`/`m_queuedRemoteEffects`.
5. `Code/client/Services/Generic/ActorValueService.cpp:69-73`: `m_smallHealthChanges` não é limpo em `OnDisconnected`.
6. `Code/client/Services/CharacterService.h:66, 133` & `CharacterService.cpp:338-371`: `m_weaponDrawUpdates` não é limpo em `OnDisconnected` (assinatura `const` impede `.clear()`).
7. `Code/client/Services/Generic/WeatherService.cpp:134, 188, 208`: `Sky::Get()` desreferenciado sem null-check.
8. `Code/client/Services/Generic/ObjectService.cpp:423-431` (`OnScriptAnimationEvent`): envia `ScriptAnimationRequest` sem checar `m_transport.IsConnected()`. *(Nota: `OnNotifyScriptAnimation` e `OnNotifyLockChange` já possuem guardas; a conversão de `FormID` -> `GameId` fica fora deste patch mínimo pois altera o formato de `ScriptAnimationRequest`/`NotifyScriptAnimation`.)*
9. `Code/client/Games/Skyrim/NetImmerse/NiCamera.cpp:12`: passa `&out.y, &out.y` em vez de `&out.y, &out.z`.
10. `Code/client/Systems/AnimationSystem.cpp:23-35`: `apActor` sem null-check antes de `apActor->animationGraphHolder.IsReady()`.
11. `Code/client/Systems/FaceGenSystem.cpp:84-97`: `pMaterial`, `pTexture`, `tintsEntries.empty()` e `tints.data` sem guardas.

### `A-33` — **CONFIRMADO**
- `Code/components/es_loader/ESLoader.cpp:71-85` (`LoadLoadOrder`): `while (!loadOrderFile.eof())` + `line[0]` antes de `line.empty()` + atribuição de `plugin.m_filename` antes de remover `\r` + `line.back()` sem checar vazio pós-remoção de `\r`.
- **Patch mínimo (`STAB-012-client-hygiene-and-esloader.patch`):** corrige todos os itens acima com mudanças localizadas.

---

## 4. `STAB-005b` (`A-12` e `A-27` restantes) — Null-checks pendentes após PR `#929`

### `A-12` (`Code/client/Games/Skyrim/TESObjectREFR.cpp`)
- `GetExtraDataFromItem` (`596-660`) e `AddOrRemoveItem` (`895-899`, `!pObject`): **JÁ CORRIGIDOS** na árvore atual (PR `#929`).
- `GetItemFromExtraData` (`513-555`): **CONFIRMADO PENDENTE** — falta guarda para `!apExtraDataList`, `pExtraEnchantment->pEnchantment` nulo em release (L529-531 só tem `TP_ASSERT`) e `pEffectItem->pEffectSetting` nulo (L546).

### `A-27` — **CONFIRMADO PENDENTE**
- `Code/client/Games/Skyrim/TESObjectREFR.cpp:916-920` (`AddOrRemoveItem`): `Cast<Actor>(this)` passado para `EquipManager::Get()->Equip` sem checar `nullptr` (`// TODO: check Actor cast first?`).
- `Code/client/Games/Skyrim/EquipManager.cpp:158-320`: todos os 6 hooks (`EquipHook`, `UnEquipHook`, `EquipSpellHook`, `UnEquipSpellHook`, `EquipShoutHook`, `UnEquipShoutHook`) desreferenciam `pExtension`, `apItem`/`apSpell`/`apShout`, `apData` e `apData->pEquipSlot` (nos hooks de spell) sem null-check.
- `Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:49-57` (`HookInterruptCast`): não checa `apThis->pCasterActor` nem `pExtended` antes de `pExtended->IsLocal()`.
- `Code/client/Games/Skyrim/Magic/MagicTarget.cpp:61-73` (`ShouldSync`) e `91-138` (`HookAddTarget`): `pEffectItem`, `pEffectSetting`, `pSpell`, `pTargetActorEx` e `pCasterExtension` sem null-check.
- **Patch mínimo (`STAB-005b-remaining-null-checks.patch`):** adiciona todas as guardas preservando a execução das funções originais (`Real*`) quando aplicável.
