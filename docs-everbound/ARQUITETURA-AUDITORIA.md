# Arquitetura e Auditoria Técnica — Baseline `v1.8.4` (`EVB-011`)

- **Branch / Commit auditado:** `everbound-dev` (`54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`, tag `v1.8.4`)
- **Data:** 2026-11-27
- **Escopo:** Auditoria estática read-only de `Code/client` (`Games`, `Services`, `Systems`), `Code/server`, `Code/server_runner`, `Code/encoding`, `Code/base` e `Code/components`. `CrashHandler` (`Code/client/CrashHandler.*`) permanece sob escopo do `EVB-006`.
- **Nota de rigor:** Achados marcados como **`HIPOTESE`** decorrem de inspeção estática e exigem reprodução ou verificação em runtime/debugger.

---

## 1. Mapa de Arquitetura (Baseline `v1.8.4`)

```text
[SkyrimSE.exe] <--(SkyrimTogether.exe / EarlyLoad.dll)-- [Code/client]
                                                             |-- Games/Skyrim + Misc (Hooks via TiltedHooks/Reverse + AddressLib)
                                                             |-- World (entt::registry + entt::dispatcher)
                                                             |     |-- RunnerService (TaskQueue: hooks -> main thread)
                                                             |     |-- TransportService (TiltedConnect Client / GNS)
                                                             |     '-- Services/* + Systems/* (Discovery, Character, Object, Inventory, AV, Quest, Party, Magic, Combat)
                                                             '-- UI Overlay (TPProcess + CEF / Angular)
                                                                   |
                                                       [Code/encoding] (ClientOpcode 0..51, ServerOpcode 0..54, Structs, StringCache)
                                                                   | (GNS UDP/TLS + Snappy)
[SkyrimServerRunner] --> [STServer.dll / libSTServer.so] ([Code/server])
                             |-- GameServer (TiltedConnect Server, 30/60 Hz OnUpdate, OnConsume -> m_messageHandlers)
                             |-- World (entt::registry + 17 Services + PlayerManager + ESLoader::RecordCollection + ScriptService/Lua)
                             '-- Code/base (AllocatorSymbolOverride, fast_queue, ThreadUtils) + Code/components (es_loader, console, resources)
```

### Módulos Auditados
- **`Code/client`**:
  - Bootstrap em `Code/client/main.cpp:64-88` (`RunTiltedInit` carrega Address Library, valida `kSupportedGameVersions`, chama `TiltedOnlineApp::InstallHooks2()` + `TP_HOOK_COMMIT`, depois carrega SKSE).
  - `TiltedOnlineApp` (`TiltedOnlineApp.cpp:60-166`) instancia `World::Create()`, `RenderSystemD3D11`, e chama `World::Get().Update()` a cada frame.
  - `World` (`World.cpp:30-76`) emplacea todos os serviços em `ctx()` e executa `PreUpdateEvent` -> `m_runner.OnUpdate` -> `UpdateEvent`.
- **`Code/server` & `Code/server_runner`**:
  - `SkyrimTogetherServer` (`Code/server/xmake.lua:38`) é compilado como shared lib (`STServer.dll` / `libSTServer.so`) hospedada por `SkyrimServerRunner` (`Code/server_runner/DediRunner.cpp`).
  - `GameServer` (`GameServer.h/.cpp`) herda `TiltedPhoques::Server` (`Libraries/TiltedConnect`), registra `m_messageHandlers[kClientOpcodeMax]` e dispara `PacketEvent<T>` no `entt::dispatcher` de `World`.
  - `World` (`Code/server/World.h/.cpp`) herda `entt::registry`, mantém `PlayerManager`, `ESLoader::RecordCollection`, `ScriptService` (Lua/sol2) e 17 serviços em `ctx()`.
- **`Code/encoding`**:
  - Define 52 `ClientOpcode` (`0..51`, `kClientOpcodeMax = 52`) e 55 `ServerOpcode` (`0..54`, `kServerOpcodeMax = 55`).
  - `ClientMessageFactory::Extract` (`ClientMessageFactory.cpp:32-42`) lê opcode de 8 bits e chama `DeserializeRaw(aReader)` (retorno `void`).
- **`Code/base`**:
  - `AllocatorSymbolOverride.cpp`: sobrescreve `operator new/delete` globais para `TiltedPhoques::Allocator::GetDefault()`.
  - `containers/fast_queue.hpp`: ring buffer MPMC lock-free (`kSize = 1 << Exponent`).
  - `threading/ThreadUtils.cpp`: `SetThreadName` (`SetThreadDescription` no Windows, `pthread_setname_np` truncado a 16 bytes no Linux).
- **`Code/components`**:
  - `es_loader` (parser de `loadorder.txt` e ESM/ESP/ESL; `LoadFiles()` está comentado em `ESLoader.cpp:47-54`), `console` (`ConsoleRegistry` + `CommandQueue` com `fast_queue<Item, 2>`), `resources` (manifests Lua), `imgui` (client-only).

---

## 2. Inventário de Call Sites de Hooks de Engine (`EVB-011`)

Todos os hooks em `Code/client/Games/**` são registrados em `static TiltedPhoques::Initializer` e resolvidos via `POINTER_SKYRIMSE` (Address Library).

| Arquivo | Linhas | Alvo(s) (AddressLib ID) | Mecanismo | Premissas de Thread / Lifetime |
| --- | --- | --- | --- | --- |
| `Misc/BSScript.cpp` | 95–113 | `RegisterPapyrusFunction` (104788), `BindEverythingToScript` (55739), `SignaturesMatch` (104359) | `TP_HOOK` | `RegisterPapyrusFunction` usa `RunnerService::Trigger`; `BindEverythingToScript` muta VM no init. |
| `Misc/MenuTopicManager.cpp` | 49–57 | `PlayDialogueOption` (35269) | `TP_HOOK` | Enfileira `PlayerDialogueEvent` via `RunnerService::Trigger`. |
| `Misc/SubtitleManager.cpp` | 59–67 | `ShowSubtitle` (52626) | `TP_HOOK` | Lê `Actor*`, `MenuTopicManager`, `BGSScene`; enfileira `SubtitleEvent` via `RunnerService::Trigger`. |
| `Skyrim/BSGraphics/BSGraphicsRenderer.cpp` | 79–103 | `InitWindows` (77226), `windowLoc` (68781), `StopTimer` (77246+9), `Renderer_Init` (77226) | `Put`, `SwapCall`, `TP_HOOK_IMMEDIATE` | `Hook_StopTimer` chama `g_sRs->OnRender()` **direto na render thread**. |
| `Skyrim/BSInput/BSInputDeviceManager.cpp` | 16–24 | `PollInputDevices` (68617) | `TP_HOOK_IMMEDIATE` | Lê `BSGraphics::GetMainWindow()->IsForeground()` na input thread. |
| `Skyrim/BSSystem/BSTaskletManager.cpp` | 29–36 | `Construct_TaskletManager` (69554+0x63) | `SwapCall` | Nomeia `TaskletThread0..5` no boot. |
| `Skyrim/BSSystem/BSThread.cpp` | 75–85 | `BSThread_Initialize` (68261), `SetThreadName` (69066) | `TP_HOOK_IMMEDIATE`, `Jump` | Hooka criação/nomeação de threads do engine. |
| `Skyrim/Effects/InvisibilityEffect.cpp` | 24–32 | `InvisibilityEffect::Finish` (34370) | `TP_HOOK` | Muta `pActor->SetActorValue(...)` direto na thread do hook. |
| `Skyrim/Effects/SummonCreatureEffect.h` | 27–35 | `InitializeSummonCreatureEffect` (34989) | `TP_HOOK` **em `.h`** | Lê `Actor::GetExtension()->IsRemote()`. Risco de registro duplicado se incluído em >1 TU. |
| `Skyrim/Interface/Menus/SkillsMenu.cpp` | 5–22 | `StatsMenu::ProcessMessage` (52510), `controlPatch` (52518) | `Nop` | Patch estático para menu de skills sem pausa. |
| `Skyrim/Interface/UI.cpp` | 121–149 | `UI_AddToActiveQueue` (82082+0x682), `MainInit` (36548+0xFE), `FavoritesCanProcess` (51538+0x15) | `SwapCall`, `Put` | Muta flags de menu na UI thread. |
| `Skyrim/Magic/ActorMagicCaster.cpp` | 59–70 | `SpellCast` (34144), `InterruptCast` (34140) | `TP_HOOK` | Enfileira `SpellCastEvent` / `InterruptCastEvent` via `RunnerService::Trigger`. |
| `Skyrim/Magic/MagicTarget.cpp` | 239–260 | `AddTarget` (34526), `CheckAddEffectTargetData` (34525), `FindTargets` (34410), `AdjustForPerks` (34053), `HasPerk` (21622) | `TP_HOOK` | `HookAddTarget` lê `World::Get().GetServerSettings()` e muta `GraphDescriptorHash` direto; enfileira eventos via `RunnerService`. |
| `Skyrim/Projectiles/Projectile.cpp` | 114–154 | `Projectile::Launch` (44108), patch asm em `34452` | `TP_HOOK`, `CodeGenerator` | Enfileira `ProjectileLaunchedEvent` via `RunnerService::Trigger`. |
| `Skyrim/Sky/Sky.cpp` | 88–102 | `SetWeather` (26241), `ForceWeather` (26243), `UpdateWeather` (26231) | `TP_HOOK` | Pass-through (`#if 0`). |
| `Skyrim/Actor.cpp` | 1288–1356 | 20 `TP_HOOK`s ativos (37356, 19790, 38717, 40245, 40246, 37313, 19742, 37335, 35086, 37448, 37525, 37521, 40454, 42704, 39643, 37905, 37975, 37542, 37198, 37577). `s_characterDtor` (37175) resolvido na L1296 **sem `TP_HOOK`**. | `TP_HOOK` | Maioria usa `RunnerService::Trigger`, **EXCETO** `QueueActorInventoryChange` (L63–65) que consulta `World::Get().view<...>()` **direto na thread do hook** e `HookDamageActor` (L977). |
| `Skyrim/EquipManager.cpp` | 322–345 | `Equip` (38929), `UnEquip` (38934), `EquipSpell` (38928), `UnEquipSpell` (38933), `EquipShout` (38930), `UnEquipShout` (38935) | `TP_HOOK` | `QueueEquipmentChange` (L53) consulta `Utils::GetLocalOwnershipToken` (`entt::registry`) **direto na thread do hook**. |
| `Skyrim/PlayerCharacter.cpp` | 264–287 | `PickUpObject` (40533), `SetBeastForm` (55497), `AddSkillExperience` (40488), `CalculateExperience` (27244), `SetWaypoint` (40535), `RemoveWaypoint` (40536) | `TP_HOOK` | `HookPickUpObject` acessa `World::Get().view<...>()` e `ModSystem` direto na thread do hook. |
| `Skyrim/TESObjectREFR.cpp` | 1149–1184 | `LockChange` (19512), `RotateX/Y/Z` (19787–19789), `Activate` (19796), `Add/RemoveInventoryItem` (19708, 19689), `PlayAnimation[AndWait]` (56205, 56206) | `TP_HOOK` | `QueueReferenceInventoryChange` (L47–49) acessa `entt::registry` **direto na thread do hook**. |
| `Animation.cpp` | 159–167 | `ActorMediator::PerformAction` (38949) | `TP_HOOK` | Lê `World::Get().GetTick()` e muta `pExtension->LatestAnimation` direto na thread do hook. |
| `Memory.cpp` | 100, 133–188 | `FormAllocate` (68115), IAT `_msize/free/calloc/malloc/_aligned_*`, `_initterm_e` | `TP_HOOK`, `TP_HOOK_IMMEDIATE`, `TP_HOOK_IAT` | Roda em **todas as threads de alocação**; faz placement-new de `ActorExtension` em `HookFormAllocate`. |
| `References.cpp` | 133–147 | `CheckForNewPackage` (39114), `InitFromPackage` (38959), `SetCurrentPickREFR` (51093) | `TP_HOOK` | `HookSetCurrentPickREFR` chama `DebugService::SetDebugId` direto. |
| `SaveLoad.cpp` | 120–134 | `ReadFormId` (36000), `WriteFormId` (36048), `WriteId` (36047) | `TP_HOOK` | Chama `World::Get().GetModSystem()` direto sob `ScopedSaveLoadOverride`. |
| `TimeManager.cpp` | 22–28 | `SimulateTime` (36291) | `TP_HOOK` | Chama `CalendarService::AllowGameTick()` direto. |

---

## 3. Ciclo de Vida, Ownership, Ponteiros Crus, Filas e Validação

### 3.1 Entidades e Ownership (Client & Server)
- **Client:** Não existe `EntityService`; a detecção ocorre em `DiscoveryService` (`PreUpdateEvent`, iterando `highActorHandleArray` com `GetNiNode() != nullptr`) e o ciclo de vida/ownership em `CharacterService` (`FormIdComponent`, `WaitingForAssignmentComponent`, `LocalComponent`, `RemoteComponent`, `WaitingFor3D`, `OwnershipEpoch`). `ObjectService` gerencia `ObjectComponent` (portas/containers).
- **Server:** `PlayerManager` possui `Map<ConnectionId_t, UniquePtr<Player>>`. Entidades no `World` usam `OwnerComponent` (`Player* pOwner`, `uint32_t OwnershipEpoch`, `Vector<const Player*> InvalidOwners`). `PartyService` mantém `Map<uint32_t, Party>` e `Player::m_party` (membro de `Player`, **não** componente ECS).

### 3.2 Ponteiros Crus e Handles
- **Eventos com ponteiros crus enfileirados entre frames:** `ActivateEvent` (`TESObjectREFR*`, `Actor*`, `TESBoundObject*`) e `SpellCastEvent` (`ActorMagicCaster*`) armazenam ponteiros crus no `RunnerService` e os desreferenciam no frame seguinte.
- **Handles:** `TESObjectREFR::GetByHandle` (`TESObjectREFR.cpp:145-159`) decrementa o refcount imediatamente e devolve `TESObjectREFR*` não-proprietário; `BSPointerHandle::operator bool()` (`Primitives.h:405`) testa `iBits != 0`, sem comparar com `GetNullHandle()` (`400312`).
- **Ponteiros crus no servidor:** `OwnerComponent::InvalidOwners` e `PartyComponent::Invitations` guardam `Player*` sem limpeza global em `OnDisconnection`.

### 3.3 Filas, Mutexes e Threads
- **Client:** Apenas 2 mutexes em `Code/client` (`BehaviorVar.cpp:40,319` e `CrashHandler.cpp:30-31`). `DiscordService.cpp:203-218` roda `std::thread` detached a cada 16ms. Várias filas de serviço (`MagicService::m_queuedEffects/m_queuedRemoteEffects`, `ActorValueService::m_smallHealthChanges`, `CharacterService::m_weaponDrawUpdates`) não são limpas em `DisconnectedEvent`.
- **Server:** `ServerListService::Announce` (`ServerListService.cpp:55-72`) usa `std::thread([&](){...}).detach()` acessando `m_world`, `m_flags` e `GameServer::Kill()` (`m_requestStop` não-atômico). `CommandQueue` (`fast_queue<Item, 2>`, 4 slots) faz spin-wait indefinido se encher antes do `ConsoleRegistry::Update()`. `ScriptService::m_lua` tem mutex recursivo não travado em `CallEvent`/`CallCancelableEvent` (hoje seguro apenas por execução single-thread).

### 3.4 Validação de Entrada de Pacotes no Servidor
- `ClientMessageFactory::Extract` (`ClientMessageFactory.cpp:32-42`) usa `uint64_t data` não inicializado e chama `DeserializeRaw` (retorno `void`), aceitando pacotes truncados.
- Várias mensagens (`ClientReferencesMoveRequest`, `RequestActionEvents`, `ActionReplayChain`, `Factions`, `Mods`, `QuestLog`) usam `ReadVarInt()` da rede sem teto máximo para `resize()` / loops.
- `AuthenticationRequest` duplicado na mesma conexão causa crash (`PlayerManager::Create` retorna `nullptr`); `CommandService::OnSetTimeCommand` confia em `Packet.PlayerId` do cliente para checar admin; `PartyService::OnPartyKick` não verifica se o alvo pertence à mesma party; vários relays (`OnNewPackageRequest`, `OnDialogueRequest`, `OnHealthChangeBroadcast`, `MagicService`, `CombatService`) não validam `OwnerComponent`.

---

## 4. Cruzamento com Backlog e `EVB-003-triagem.md`

| Lead | Status na baseline `v1.8.4` (evidência no código) | Relação com `EVB-003-triagem.md` |
| --- | --- | --- |
| **#952** (Crash Linux server `EVP_DigestSignUpdate`) | `xmake.lua:68` e `TiltedConnect/xmake.lua:10` pinam `openssl 1.1.1-w`; `TiltedConnect` linka GNS `v1.4.1` estaticamente (`STEAMNETWORKINGSOCKETS_STATIC_LINK`); `STServer.so` usa `-fvisibility=hidden` e `cpp-httplib` com `CPPHTTPLIB_OPENSSL_SUPPORT` (`ServerListService.cpp:10-11`) em thread detached. **`HIPOTESE`:** conflito de `libcrypto` do sistema (OpenSSL 3.x) vs `1.1.1-w` ou inicialização concorrente entre GNS e `ServerListService`. | Reportado em 1.8.4 (Kubuntu 26.04); `xmake.lua` não muda no delta `v1.8.4..dev`. |
| **#929** (Null checks magic/enchantment/equip) | **Confirmado pendente na `v1.8.4`:** todas as falhas apontadas existem sem guarda em `Actor.cpp:704-723`, `EnchantmentItem.cpp:28-35`, `Projectile.cpp:100-107`, `TESObjectREFR.cpp:529-546, 625-627, 911-915`. | PR aberto contra `dev` (4 arquivos); não revisado/aplicado (`EVB-008`). |
| **#891** (Stale bindings em `ObjectService`) | **Confirmado na `v1.8.4`:** `ObjectService::OnDisconnected` (`ObjectService.cpp:111-114`) é stub vazio e `CreateObjectEntity` (`233-249`) reutiliza entidade por `ServerId` sem atualizar `FormIdComponent`. | PR aberto (`EVB-009`); autor também reportou falha de MSVC 14.51 em `MemoryLayout.cpp:35` (`constinit`/`reinterpret_cast`). |
| **#913** (Item drops / `InventoryService`) | **Confirmado na `v1.8.4`:** `HookDropObject` (`Actor.cpp:1110-1126`) não checa `ScopedInventoryOverride::IsOverriden()` antes de enfileirar; `DropOrPickUpObject` ignora `Count > 0`; `OnNotifyInventoryChanges` (`InventoryService.cpp:184-187`) não checa `GetNiNode()`/`parentCell`. | PR draft com conflitos (`dirty`, 51 arquivos, `EVB-010`). |
| **#817** (CommonLibSSE) | Existem 323 `static_assert`s em `Code/client/Games`, mas `ExtraDataList.h:10-44`, `ActorExtension`, `ExActor`, `ExPlayerCharacter` não têm asserts de layout; `EquipManager.cpp:47` duplica assert de `MagicEquipData` em `ShoutEquipData`. | Issue de design (`EVB-012`); exige ADR antes de migração. |
| **#610** (Jogadores invisíveis após carga de célula) | **`HIPOTESE` confirmada no código:** `CharacterService::RunSpawnUpdates` (`CharacterService.cpp:2018-2053`) ignora células interiores (`GetWorldSpace() == nullptr`), spamma `MoveTo` todo frame em exteriores, e `OnActorRemoved` destrói `RemoteComponent` ao descarregar célula. | Reportado em 1.5.0 (`EVB-015`). Nota: delta `v1.8.4..dev` contém `#932` (ownership epoch gaps), `#934` e `#937` que **não** estão na `v1.8.4`. |

---

## 5. Achados Detalhados (Ordenados por Severidade)

### Severidade P0 (Crítico — Crash, UB, Loop Infinito, Escalação de Privilégio)

| ID | Arquivo:Linha | Classe / Função | Evidência (trecho) | Causa Raiz / Solução Proposta |
| --- | --- | --- | --- | --- |
| **A-01** | `Code/client/Games/Skyrim/Actor.cpp:460-474, 1296` | `HookCharacterDestructor` / `s_actorHooks` | `POINTER_SKYRIMSE(TCharacterDestructor, s_characterDtor, 37175);` (nunca conectado com `TP_HOOK`) | `HookFormAllocate` (`Memory.cpp:54`) faz placement-new de `ActorExtension` (que contém `TiltedPhoques::String`s), mas o destrutor nunca é hookado -> leak/UB em todo `Actor` destruído. **Fix:** conectar `TP_HOOK(&RealCharacterDestructor, HookCharacterDestructor)`. |
| **A-02** | `Code/client/Events/ActivateEvent.h:24-26`, `Code/client/Services/Generic/ObjectService.cpp:255, 289` | `ActivateEvent` / `ObjectService::OnActivate` | `TESObjectREFR* pObject; Actor* pActivator;` ... `acEvent.pObject->Activate(acEvent.pActivator, ...)` | Ponteiros crus enfileirados via `RunnerService` para o próximo frame; se o ref/ator descarregar antes do drain, ocorre UAF. **Fix:** armazenar `uint32_t` FormIDs e resolver via `TESForm::GetById` com null-check. |
| **A-03** | `Code/client/Events/SpellCastEvent.h:17`, `Code/client/Services/Generic/MagicService.cpp:65` | `SpellCastEvent` / `MagicService::OnSpellCastEvent` | `ActorMagicCaster* pCaster;` ... `if (!acEvent.pCaster->pCasterActor ...)` | Ponteiro cru `ActorMagicCaster*` enfileirado entre frames via `RunnerService` -> UAF se o caster for destruído. **Fix:** capturar `CasterActorFormId` + flags por valor no hook. |
| **A-04** | `Code/client/Services/Generic/CharacterService.cpp:921-925` | `CharacterService::OnBeastFormChange` | `const auto it = std::find_if(...); std::optional<uint32_t> serverIdRes = Utils::GetServerId(*it);` | Desreferencia `*it` sem checar `it == view.end()`. **Fix:** retornar se `it == view.end()`. |
| **A-05** | `Code/client/Services/Generic/InventoryService.cpp:309-312` | `InventoryService::RunWeaponStateUpdates` | `Actor* const pActor = Cast<Actor>(TESForm::GetById(...)); ... pActor->actorState.IsWeaponDrawn()` | Sem null-check em `pActor`. **Fix:** `if (!pActor) continue;`. |
| **A-06** | `Code/client/Services/Generic/CharacterService.cpp:232-255` | `CharacterService::OnActorAdded` | `Actor* pActor = Cast<Actor>(TESForm::GetById(acEvent.FormId)); ... pActor->GetExtension()->SetPlayer(true);` | Sem null-check em `pActor` (e variável sombreada no branch `it != end`). **Fix:** `if (!pActor) return;` no topo. |
| **A-07** | `Code/client/Services/Generic/MagicService.cpp:149-154, 284-286` | `MagicService::OnNotifySpellCast`, `OnNotifyInterruptCast` | `Actor* pActor = Cast<Actor>(pForm); pActor->GenerateMagicCasters(); pActor->casters[CS::LEFT_HAND]->SetDualCasting(...)` | `pActor` e `casters[CS::LEFT_HAND]` sem null-check. **Fix:** checar `pActor` e `casters[CS::LEFT_HAND]`. |
| **A-08** | `Code/client/Services/Generic/ObjectService.cpp:355-357` | `ObjectService::OnLockChange` | `const auto* const pObject = Cast<TESObjectREFR>(TESForm::GetById(acEvent.FormId)); TESObjectCELL* pCell = pObject->GetParentCellEx();` | `pObject` sem null-check após evento assíncrono. **Fix:** `if (!pObject) return;`. |
| **A-09** | `Code/client/Games/Skyrim/Projectiles/Projectile.cpp:100-107` | `HookLaunch` | `TP_ASSERT(pProjectile, "No projectile found."); Event.Power = pProjectile->fPower;` | Apenas assert (no-op em release); crash se `GetByHandle` falhar (#929). **Fix:** `if (!result || !pProjectile) return result;`. |
| **A-10** | `Code/client/Games/Skyrim/Actor.cpp:704-723` | `Actor::SetMagicEquipment` | `pEquipManager->EquipSpell(this, TESForm::GetById(mainHandWeaponId), 0);` | Passa `nullptr` para `EquipSpell`/`EquipShout` se o FormID não existir localmente (#929). **Fix:** checar `TESForm::GetById` antes. |
| **A-11** | `Code/client/Games/Skyrim/Magic/EnchantmentItem.cpp:28-35` | `EnchantmentItem::Create` | `if (!effectItem.pEffectSetting) spdlog::error(...); effects[i] = effectItem;` | Continua inserindo `EffectSetting*` nulo e desreferencia `objManager` sem check (#929). **Fix:** abortar ou filtrar efeitos nulos e checar `objManager`. |
| **A-12** | `Code/client/Games/Skyrim/TESObjectREFR.cpp:529-547, 625-627` | `GetItemFromExtraData`, `GetExtraDataFromItem` | `TP_ASSERT(pExtraEnchantment->pEnchantment, ...); ... pExtraEnchantment->pEnchantment->formID` | Null dereference em release quando `pEnchantment` ou `pEffectSetting` é nulo (#929). **Fix:** guardas `if (...)` antes de acessar `formID` e `SetEnchantmentData`. |
| **A-13** | `Code/server/GameServer.cpp:904-905`, `Game/PlayerManager.cpp:27-40` | `GameServer::HandleAuthenticationRequest` | `Player* pPlayer = m_pWorld->GetPlayerManager().Create(aConnectionId); pPlayer->SetEndpoint(remoteAddress);` | `AuthenticationRequest` duplicado na mesma conexão faz `Create` retornar `nullptr` -> crash imediato no servidor. **Fix:** rejeitar se `GetByConnectionId(aConnectionId)` já existir. |
| **A-14** | `Code/encoding/Messages/ClientReferencesMoveRequest.cpp:21-27` (+ `RequestActionEvents`, `ActionReplayChain`, `Factions`, `Mods`, `QuestLog`) | `DeserializeRaw` | `const auto count = Serialization::ReadVarInt(aReader); for (auto i = 0u; i < count; ++i)` | `count` (`uint64_t`) de pacote não confiável comparado com `i` (`uint32_t`): `count >= 2^32` causa loop infinito (100% CPU); `count` alto causa OOM. **Fix:** usar `uint64_t`, checar EOF do `Reader` e impor limites máximos por mensagem. |
| **A-15** | `Code/server/Services/OverlayService.cpp:62-64` | `OverlayService::HandleChatMessage` | `HandleChatMessage(*acMessage.pPlayer->GetCharacter(), ...)` | Desreferencia `std::optional<entt::entity>` sem checar `has_value()` se jogador enviar chat antes do spawn. **Fix:** `if (!character) return;`. |
| **A-16** | `Code/server/Services/CommandService.cpp:30-36` | `CommandService::OnSetTimeCommand` | `if (PlayerManager::Get()->GetByConnectionId(session)->GetId() == cPlayerId)` | Qualquer cliente pode forjar `Packet.PlayerId` de um admin + `GetByConnectionId(session)` sem null-check. **Fix:** checar `GetAdminSessions().contains(acMessage.pPlayer->GetConnectionId())`. |
| **A-17** | `Code/server/GameServer.cpp:602-612` | `GameServer::OnDisconnection` | `entt::entity playerCharacter = pPlayer->GetCharacter().value_or(static_cast<entt::entity>(0));` | Usa `0` (primeira entidade válida do EnTT) em vez de `entt::null`; jogador sem personagem que possua entidade `0` a destrói no disconnect. **Fix:** usar `entt::null`. |

### Severidade P1 (Alto — Races, UAF, Stale Bindings, Desync Crítico)

| ID | Arquivo:Linha | Classe / Função | Evidência / Causa Raiz | Solução Proposta |
| --- | --- | --- | --- | --- |
| **A-18** | `Code/server/Services/ServerListService.cpp:55-72, 102-103` | `ServerListService::Announce` | `std::thread([&]() { ... m_world... GameServer::Get()->Kill(); }).detach()` | UAF se o server encerrar antes do timeout de 30s + data race em `m_world`, `m_flags` e `m_requestStop` (não-atômico). **Fix:** snapshot por valor, `std::atomic<bool>`, thread joinable no destrutor. |
| **A-19** | `Code/server/Services/PartyService.cpp:82-98, 274` | `PartyService::OnUpdate`, `OnPartyInvite` | `m_world.view<PartyComponent>()` (sempre vazio, pois `PartyComponent` é membro de `Player`) + `Invitations[pInviter]` | Convites nunca expiram e retêm `Player*` pendente após desconexão. **Fix:** iterar `PlayerManager`, chavear por `uint32_t` `PlayerId`, limpar no `OnPlayerLeave`. |
| **A-20** | `Code/server/Components/OwnerComponent.h:27`, `CharacterService.cpp:314, 324` | `OwnerComponent::InvalidOwners` | `Vector<const Player*> InvalidOwners{}` só é limpo em entidades *owned* pelo jogador que desconecta. | Ponteiros `Player*` pendentes em outras entidades. **Fix:** armazenar `uint32_t` `PlayerId`. |
| **A-21** | `Code/server/Services/PartyService.cpp:186-195, 359` | `PartyService::OnPartyKick`, `RemovePlayerFromParty` | Não checa se `pKick` está na mesma party; `members.erase(std::find(...))` sem checar `end()`. | Qualquer líder pode kickar membros de outra party; risco de UB em `erase(end())`. **Fix:** validar `JoinedPartyId` e iterador != `end()`. |
| **A-22** | `Code/server/Game/OwnerView.h:79-82` | `OwnerView<T...>::begin` | `begin()` retorna `iterator` sem avançar até o primeiro elemento cujo dono é `m_pPlayer`. | Loop `for` sobre `OwnerView` processa entidade não-pertencente se for a primeira da view. **Fix:** avançar `m_itor` no construtor do iterador. |
| **A-23** | `Code/encoding/Messages/ClientMessageFactory.cpp:32-42` | `ClientMessageFactory::Extract` | `uint64_t data;` não inicializado + `DeserializeRaw` retorna `void`. | **`HIPOTESE`:** pacote < 8 bits lê lixo de pilha; pacotes truncados ainda são despachados. **Fix:** `uint64_t data = 0;` + retorno `bool` na desserialização. |
| **A-24** | `Code/client/Services/Generic/ObjectService.cpp:111-114, 233-249` | `ObjectService::OnDisconnected`, `CreateObjectEntity` | `OnDisconnected` vazio (`TODO`); `CreateObjectEntity` reutiliza entidade por `ServerId` sem atualizar `FormIdComponent`. | Bindings obsoletos de portas/containers entre sessões/células (#891). **Fix:** limpar `ObjectComponent` no disconnect e atualizar `FormIdComponent`. |
| **A-25** | `Code/client/Services/Generic/CharacterService.cpp:2018-2053` | `CharacterService::RunSpawnUpdates` | `if (const auto pWorldSpace = PlayerCharacter::Get()->GetWorldSpace())` bloqueia spawn retry em interiores e spamma `MoveTo` em exteriores. | **`HIPOTESE`:** causa direta para jogadores invisíveis após carga de célula (#610). **Fix:** tratar interiores e evitar `MoveTo` todo frame. |
| **A-26** | `Code/client/Games/Skyrim/Actor.cpp:1110-1145`, `InventoryService.cpp:184-187` | `HookDropObject`, `DropOrPickUpObject`, `OnNotifyInventoryChanges` | Falta `if (!ScopedInventoryOverride::IsOverriden())`; `DropOrPickUpObject` ignora `Count > 0`; sem check de `parentCell`/`GetNiNode()`. | Eco de drops e drops em ator sem 3D/célula (#913). **Fix:** guardar com `ScopedInventoryOverride` e validar `parentCell`. |
| **A-27** | `Code/client/Games/Skyrim/TESObjectREFR.cpp:911-915`, `EquipManager.cpp:158-320`, `ActorMagicCaster.cpp:49-57`, `MagicTarget.cpp:65-73, 111-112` | Hooks de Equip/Magic | Ponteiros `Cast<Actor>(this)`, `apItem`/`apSpell`/`apData->pEquipSlot`, `pCasterActor`, `arData.pSpell`/`pEffectItem`/`pEffectSetting` sem null-check. | Crash quando item/magia/slot/ator é nulo em eventos de equip/cast (#929). **Fix:** adicionar null-checks explícitos. |
| **A-28** | `Code/client/Services/Generic/DiscoveryService.cpp:113-117, 192-196, 245`, `CharacterService.cpp:1083-1096` | `DiscoveryService`, `CharacterService::OnNotifyNewPackage` | `pCell`, `PlayerCharacter::Get()`, `pActor` e `pPackage` sem null-check. | Crash durante transição de célula ou pacote inválido. **Fix:** guardas de nulidade. |
| **A-29** | `Code/client/Games/Skyrim/Actor.cpp:63-65`, `EquipManager.cpp:53`, `PlayerCharacter.cpp:184`, `TESObjectREFR.cpp:47-49` | `Queue*Change` em hooks | Chamam `Utils::GetLocalOwnershipToken` (`World::Get().view<...>()`) direto na thread do hook antes de `RunnerService::Trigger`. | **`HIPOTESE`:** data race no `entt::registry` se algum hook rodar em worker thread do engine. **Fix:** capturar dados brutos no hook e resolver ECS no `RunnerService`. |

### Severidade P2 / P3 (Médio / Baixo)
- **A-30 (P2)** `Code/server_runner/DediRunner.cpp:96-104` (`ReadStdin`): `uv_close(reinterpret_cast<uv_handle_t*>(&apStream), nullptr)` passa endereço do ponteiro na pilha em vez de `apStream` -> UB/crash em EOF.
- **A-31 (P2)** `Code/server/Services/*` (`CharacterService.cpp:525-618`, `ActorValueService.cpp:77-100`, `CombatService.cpp:15-56`, `MagicService.cpp:24-85`): relays de NPC/combate/magia sem checagem de `OwnerComponent` ou proximidade do remetente; `CharacterService::CreateCharacter:690-700` vaza entidade anterior em `AssignCharacterRequest` (`0x14`) duplicado.
- **A-32 (P2)** `Code/client/Services/*`: `TransportService.h:63` (`m_localPlayerId` não inicializado + bug de chaves em `MO2Active` L252-255); filas não limpas em `DisconnectedEvent` (`MagicService`, `ActorValueService`, `CharacterService`); `ActorValueService::OnDisconnected:69-73` (`TODO: this crashes sometimes`); `WeatherService.cpp:134,188,208` (`Sky::Get()` sem check); `ObjectService.cpp:415-437` (usa `formID` cru em animação de script); `NiCamera.cpp:12` (`&out.y, &out.y`); `AnimationSystem.cpp:31` & `FaceGenSystem.cpp:89-90` (sem null-check).
- **A-33 (P2)** `Code/components/es_loader/ESLoader.cpp:74-84`: acessa `line[0]` antes de `line.empty()`, copia `\r` antes de removê-lo e chama `line.back()` podendo estar vazio.
- **A-34 (P3)** `SummonCreatureEffect.h:27-35` (`Initializer` em header); `EquipManager.cpp:47` (`static_assert` duplicado); `ServerListService.cpp:95` (TLS cert verification disabled); `GameServer.cpp:631-642` (`ScratchAllocator` morto); `Code/server/World.cpp:27,46` (`ModsComponent` emplace duplicado).
