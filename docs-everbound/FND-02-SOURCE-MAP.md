# EVB-FND-02 — Mapa de Código-Fonte (`v1.8.4` / `everbound-dev`)

- **Tag / Commit:** `v1.8.4` (`54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`), branch `everbound-dev`
- **Data:** 2026-11-27
- **Escopo:** Inspeção estática read-only. Compilação e execução de testes/binários: **NAO VERIFICADO** (build não executado nesta tarefa para não colidir com o build do Neon 2).
- **Referências:** `docs/milestones/00-foundation.md` (`EVB-FND-02`), `docs/TRACEABILITY.md`, `docs/specs/engine-bridge.md`, `docs/specs/protocol.md`, [ARQUITETURA-AUDITORIA.md](ARQUITETURA-AUDITORIA.md).

---

## 1. Alvos `xmake`

Configuração raiz em `xmake.lua:1-112` (`c99`/`cxx20`, Windows `x64` + `MT`, modos `debug`/`releasedbg`/`release`, opção `skyrim_version` = `latest` | `1.6.1170`), incluindo `Libraries/xmake.lua` (`:1-7`) e `Code/xmake.lua` (`:1-14`).

| Alvo | Tipo (`kind`) | Definição (`arquivo:linha`) | Arquivos Principais | Dependências (`add_deps` / `add_packages`) |
| --- | --- | --- | --- | --- |
| `TiltedConnect` | `static` | `Libraries/TiltedConnect/xmake.lua:24-32` | `Code/connect/src/*.cpp`, `Code/connect/include/*.hpp` | `tiltedcore`, `hopscotch-map`, `snappy`, `gamenetworkingsockets`, `libuv` |
| `TiltedHooks` *(Win)* | `static` | `Libraries/TiltedHooks/xmake.lua:22-31` | `Code/hooks/src/*.cpp`, `DInputHook.cpp` (`unity_ignored`) | `TiltedReverse`; `tiltedcore`, `mimalloc`, `hopscotch-map`, `mem`; syslinks `dxguid`, `dinput8`, `d3d11` |
| `TiltedReverse` *(Win)* | `static` | `Libraries/TiltedReverse/xmake.lua:30-42` | `Code/reverse/src/*.cpp`, `Code/reverse/include/*.hpp/.inl` | `tiltedcore`, `mimalloc`, `hopscotch-map`, `minhook`, `mem`, `xbyak` |
| `TiltedReverse_Tests` *(Win)* | `binary` | `Libraries/TiltedReverse/xmake.lua:44-49` | `Code/tests/src/main.cpp`, `reverse.cpp` | `TiltedReverse`; `tiltedcore`, `catch2`, `hopscotch-map`, `minhook`, `xbyak` |
| `TiltedUi` *(Win)* | `static` | `Libraries/TiltedUI/xmake.lua:27-40` | `Code/ui/src/*.cpp`, `Code/ui/include/*.hpp` | `tiltedcore`, `cef`, `directxtk`, `mimalloc`, `hopscotch-map`; syslinks `dxguid`, `d3d11` |
| `UiProcess` *(Win)* | `static` | `Libraries/TiltedUI/xmake.lua:42-53` | `Code/ui_process/src/*.cpp`, `Code/ui_process/include/*.hpp` | `tiltedcore`, `cef`, `mimalloc`, `hopscotch-map` |
| `TiltedUi_Tests` *(Win)* | *Comentado* | `Libraries/TiltedUI/xmake.lua:55-60` | `Code/tests/src/main.cpp` | Comentado no `xmake.lua` |
| `SkyrimTogetherClient` *(Win)* | `static` | `Code/client/xmake.lua:2-70` | `Code/client/main.cpp`, `TiltedOnlineApp.cpp`, `World.cpp`, `Games/Skyrim/**.cpp` (PCH `TiltedOnlinePCH.h`) | `SkyrimEncoding`, `UiProcess`, `CommonLib`, `BaseLib`, `ImGuiImpl`, `TiltedConnect`, `TiltedReverse`, `TiltedHooks`, `TiltedUi`; `tiltedcore`, `spdlog`, `hopscotch-map`, `cryptopp`, `gamenetworkingsockets`, `discord`, `imgui`, `cef`, `minhook`, `entt`, `glm`, `mem`, `xbyak` |
| `ImmersiveElf` *(Win)* | `shared` (`EarlyLoad.dll`) | `Code/immersive_elf/xmake.lua:2-11` | `Code/immersive_elf/main.cpp` | — |
| `SkyrimImmersiveLauncher` *(Win)* | `binary` (`SkyrimTogether.exe`) | `Code/immersive_launcher/xmake.lua:1-64` | `Code/immersive_launcher/Main.cpp`, `Launcher.cpp`, `launcher.rc` | `SkyrimTogetherClient` (`/WHOLEARCHIVE`), `ImmersiveElf`, `TiltedReverse`, `TiltedHooks`, `TiltedUi`, `ImGuiImpl`, `CommonLib`; `ntdll_x64`, `tiltedcore`, `spdlog`, `minhook`, `hopscotch-map`, `cryptopp`, `glm`, `cef`, `mem` |
| `TPProcess` *(Win)* | `binary` | `Code/tp_process/xmake.lua:2-17` | `Code/tp_process/main.cpp`, `ProcessHandler.cpp`, `process.rc` | `UiProcess`; `tiltedcore`, `cef`, `hopscotch-map` |
| `CommonLib` | `static` | `Code/common/xmake.lua:2-9` | `Cell.cpp`, `DateTime.cpp`, `Map.cpp`, `BuildInfo.h.in` | `tiltedcore`, `hopscotch-map` |
| `BaseLib` | `static` | `Code/base/xmake.lua:2-13` | `Code/base/**.cpp` (inclui `tests/IniSettingTests.cpp` vazio e `TestRunner.cpp`), `BuildInfo.h.in` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog` |
| `Console` | `static` | `Code/components/console/xmake.lua:1`, `Code/components/xmake.lua:2-20` | `Code/components/console/**.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog` |
| `Console_Tests` | `binary` | `Code/components/console/xmake.lua:2`, `Code/components/xmake.lua:23-44` | `Code/components/console/**.cpp`, `Code/TestMain.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog` |
| `ImGuiImpl` *(Win)* | `static` | `Code/components/imgui/xmake.lua:2-5` | `Code/components/imgui/**.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog`, `imgui` |
| `ESLoader` | `static` | `Code/components/es_loader/xmake.lua:1-5` | `Code/components/es_loader/**.cpp`, `stdafx.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog`, `zlib`, `glm` |
| `ESLoader_Tests` | `binary` | `Code/components/es_loader/xmake.lua:7-11` | `Code/components/es_loader/**.cpp`, `Code/TestMain.cpp`, `stdafx.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog`, `zlib`, `glm` |
| `Resources` | `static` | `Code/components/resources/xmake.lua:5-6` | `Code/components/resources/**.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog`, `zlib`, `glm` |
| `Resources_Tests` | `binary` | `Code/components/resources/xmake.lua:7-8` | `Code/components/resources/**.cpp`, `Code/TestMain.cpp` | `tiltedcore`, `hopscotch-map`, `gtest`, `spdlog`, `zlib`, `glm` |
| `SkyrimTogetherServer` | `shared` (`STServer.dll` / `libSTServer.so`) | `Code/server/xmake.lua:38-42` | `Code/server/main.cpp`, `GameServer.cpp`, `World.cpp`, `Pch.cpp`, `Services/**` | `SkyrimEncoding`, `CommonLib`, `Console`, `Resources`, `ESLoader`, `BaseLib`, `TiltedConnect`; `gamenetworkingsockets`, `spdlog`, `hopscotch-map`, `lua`, `sol2`, `glm`, `entt`, `cpp-httplib`, `tiltedcore` |
| `SkyrimServerRunner` | `binary` (`SkyrimTogetherServer`) | `Code/server_runner/xmake.lua:27-34` | `Code/server_runner/main.cpp`, `DediRunner.cpp` | `SkyrimTogetherServer`, `CommonLib`, `Console`, `BaseLib`; `tiltedcore`, `spdlog`, `hopscotch-map`, `libuv` |
| `SkyrimEncoding` | `static` | `Code/encoding/xmake.lua:1-21` | `Code/encoding/**.cpp`, `Structs/Skyrim/**.cpp` (PCH `EncodingPch.h`) | `hopscotch-map`, `glm`, `tiltedcore` |
| `TPTests` | `binary` | `Code/tests/xmake.lua:2-17` | `Code/tests/main.cpp`, `encoding.cpp`, `playback_clock.cpp`, `../client/Systems/PlaybackClock.cpp` | `SkyrimEncoding`; `tiltedcore`, `hopscotch-map`, `catch2`, `mimalloc`, `glm` |

---

## 2. Registro de Mensagens (`Opcodes.h`)

### 2.1 `ClientOpcode` (`Code/encoding/Opcodes.h:3-58`, `Code/encoding/Messages/ClientMessageFactory.h:66-76`)
Despacho genérico em `GameServer::BindMessageHandlers` (`Code/server/GameServer.cpp:251-276`): dispara `m_pWorld->GetDispatcher().trigger(PacketEvent<T>(pRealMessage.get(), pPlayer))`. Exceção: `AuthenticationRequest` (`GameServer.cpp:279-283`).

| `ClientOpcode` (`Opcodes.h`) | Struct | Registro Servidor | Assinante `PacketEvent<T>` (`Code/server/Services/*`) |
| --- | --- | --- | --- |
| `kAuthenticationRequest` (`:5`) | `AuthenticationRequest` | `GameServer.cpp:279-283` | `GameServer::HandleAuthenticationRequest` (`GameServer.cpp:769`) |
| `kAssignCharacterRequest` (`:6`) | `AssignCharacterRequest` | `GameServer.cpp:257-271` | `CharacterService::OnAssignCharacterRequest` (`CharacterService.cpp:54,152`) |
| `kClientReferencesMoveRequest` (`:7`) | `ClientReferencesMoveRequest` | `GameServer.cpp:257-271` | `CharacterService::OnReferencesMoveRequest` (`CharacterService.cpp:60,371`) |
| `kEnterExteriorCellRequest` (`:8`) | `EnterExteriorCellRequest` | `GameServer.cpp:257-271` | `PlayerService::HandleExteriorCellEnter` (`PlayerService.cpp:31,88`) |
| `kEnterInteriorCellRequest` (`:9`) | `EnterInteriorCellRequest` | `GameServer.cpp:257-271` | `PlayerService::HandleInteriorCellEnter` (`PlayerService.cpp:29,110`) |
| `kRequestFactionsChanges` (`:10`) | `RequestFactionsChanges` | `GameServer.cpp:257-271` | `CharacterService::OnFactionsChanges` (`CharacterService.cpp:62`) |
| `kRequestQuestUpdate` (`:11`) | `RequestQuestUpdate` | `GameServer.cpp:257-271` | `QuestService::OnQuestChanges` (`QuestService.cpp:20,23`) |
| `kPartyInviteRequest` (`:12`) | `PartyInviteRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyInvite` (`PartyService.cpp:27,238`) |
| `kPartyAcceptInviteRequest` (`:13`) | `PartyAcceptInviteRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyAcceptInvite` (`PartyService.cpp:28,285`) |
| `kPartyLeaveRequest` (`:14`) | `PartyLeaveRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyLeave` (`PartyService.cpp:29,336`) |
| `kPartyCreateRequest` (`:15`) | `PartyCreateRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyCreate` (`PartyService.cpp:30,101`) |
| `kPartyChangeLeaderRequest` (`:16`) | `PartyChangeLeaderRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyChangeLeader` (`PartyService.cpp:31,137`) |
| `kPartyKickRequest` (`:17`) | `PartyKickRequest` | `GameServer.cpp:257-271` | `PartyService::OnPartyKick` (`PartyService.cpp:32,171`) |
| `kRequestActorValueChanges` (`:18`) | `RequestActorValueChanges` | `GameServer.cpp:257-271` | `ActorValueService::OnActorValueChanges` (`ActorValueService.cpp:17`) |
| `kRequestActorMaxValueChanges` (`:19`) | `RequestActorMaxValueChanges` | `GameServer.cpp:257-271` | `ActorValueService::OnActorMaxValueChanges` (`ActorValueService.cpp:18`) |
| `kRequestHealthChangeBroadcast` (`:20`) | `RequestHealthChangeBroadcast` | `GameServer.cpp:257-271` | `ActorValueService::OnHealthChangeBroadcast` (`ActorValueService.cpp:19`) |
| `kActivateRequest` (`:21`) | `ActivateRequest` | `GameServer.cpp:257-271` | `ObjectService::OnActivate` (`ObjectService.cpp:23`) |
| `kLockChangeRequest` (`:22`) | `LockChangeRequest` | `GameServer.cpp:257-271` | `ObjectService::OnLockChange` (`ObjectService.cpp:24`) |
| `kAssignObjectsRequest` (`:23`) | `AssignObjectsRequest` | `GameServer.cpp:257-271` | `ObjectService::OnAssignObjectsRequest` (`ObjectService.cpp:22`) |
| `kRequestDeathStateChange` (`:24`) | `RequestDeathStateChange` | `GameServer.cpp:257-271` | `ActorValueService::OnDeathStateChange` (`ActorValueService.cpp:20`) |
| `kShiftGridCellRequest` (`:25`) | `ShiftGridCellRequest` | `GameServer.cpp:257-271` | `PlayerService::HandleGridCellShift` (`PlayerService.cpp:30,49`) |
| `kRequestOwnershipTransfer` (`:26`) | `RequestOwnershipTransfer` | `GameServer.cpp:257-271` | `CharacterService::OnOwnershipTransferRequest` (`CharacterService.cpp:55`) |
| `kRequestOwnershipClaim` (`:27`) | `RequestOwnershipClaim` | `GameServer.cpp:257-271` | `CharacterService::OnOwnershipClaimRequest` (`CharacterService.cpp:57`) |
| `kRequestObjectInventoryChanges` (`:28`) | `RequestObjectInventoryChanges` | `GameServer.cpp:257-271` | *Sem assinante em `Code/server/Services`* |
| `kRequestInventoryChanges` (`:29`) | `RequestInventoryChanges` | `GameServer.cpp:257-271` | `InventoryService::OnInventoryChanges` (`InventoryService.cpp:23,28`) |
| `kSpellCastRequest` (`:30`) | `SpellCastRequest` | `GameServer.cpp:257-271` | `MagicService::OnSpellCastRequest` (`MagicService.cpp:18`) |
| `kInterruptCastRequest` (`:31`) | `InterruptCastRequest` | `GameServer.cpp:257-271` | `MagicService::OnInterruptCastRequest` (`MagicService.cpp:19`) |
| `kAddTargetRequest` (`:32`) | `AddTargetRequest` | `GameServer.cpp:257-271` | `MagicService::OnAddTargetRequest` (`MagicService.cpp:20`) |
| `kRequestRemoveSpell` (`:33`) | `RemoveSpellRequest` | `GameServer.cpp:257-271` | `MagicService::OnRemoveSpellRequest` (`MagicService.cpp:21`) |
| `kProjectileLaunchRequest` (`:34`) | `ProjectileLaunchRequest` | `GameServer.cpp:257-271` | `CombatService::OnProjectileLaunchRequest` (`CombatService.cpp:12`) |
| `kScriptAnimationRequest` (`:35`) | `ScriptAnimationRequest` | `GameServer.cpp:257-271` | `ObjectService::OnScriptAnimationRequest` (`ObjectService.cpp:25`) |
| `kDrawWeaponRequest` (`:36`) | `DrawWeaponRequest` | `GameServer.cpp:257-271` | `InventoryService::OnWeaponDrawnRequest` (`InventoryService.cpp:25`) |
| `kMountRequest` (`:37`) | `MountRequest` | `GameServer.cpp:257-271` | `CharacterService::OnMountRequest` (`CharacterService.cpp:63`) |
| `kNewPackageRequest` (`:38`) | `NewPackageRequest` | `GameServer.cpp:257-271` | `CharacterService::OnNewPackageRequest` (`CharacterService.cpp:64`) |
| `kRequestRespawn` (`:39`) | `RequestRespawn` | `GameServer.cpp:257-271` | `CharacterService::OnRequestRespawn` (`CharacterService.cpp:65`) |
| `kSyncExperienceRequest` (`:40`) | `SyncExperienceRequest` | `GameServer.cpp:257-271` | `CharacterService::OnSyncExperienceRequest` (`CharacterService.cpp:66`) |
| `kRequestEquipmentChanges` (`:41`) | `RequestEquipmentChanges` | `GameServer.cpp:257-271` | `InventoryService::OnEquipmentChanges` (`InventoryService.cpp:24,99`) |
| `kSendChatMessageRequest` (`:42`) | `SendChatMessageRequest` | `GameServer.cpp:257-271` | `OverlayService::HandleChatMessage` (`OverlayService.cpp:24`) |
| `kTeleportCommandRequest` (`:43`) | `TeleportCommandRequest` | `GameServer.cpp:257-271` | `CommandService::OnTeleportCommandRequest` (`CommandService.cpp:23`) |
| `kPlayerRespawnRequest` (`:44`) | `PlayerRespawnRequest` | `GameServer.cpp:257-271` | `PlayerService::OnPlayerRespawnRequest` (`PlayerService.cpp:32,153`) |
| `kDialogueRequest` (`:45`) | `DialogueRequest` | `GameServer.cpp:257-271` | `CharacterService::OnDialogueRequest` (`CharacterService.cpp:67`) |
| `kSubtitleRequest` (`:46`) | `SubtitleRequest` | `GameServer.cpp:257-271` | `CharacterService::OnSubtitleRequest` (`CharacterService.cpp:68`) |
| `kPlayerDialogueRequest` (`:47`) | `PlayerDialogueRequest` | `GameServer.cpp:257-271` | `OverlayService::OnPlayerDialogue` (`OverlayService.cpp:25`) |
| `kPlayerLevelRequest` (`:48`) | `PlayerLevelRequest` | `GameServer.cpp:257-271` | `PlayerService::OnPlayerLevelRequest` (`PlayerService.cpp:33,208`) |
| `kTeleportRequest` (`:49`) | `TeleportRequest` | `GameServer.cpp:257-271` | `OverlayService::OnTeleport` (`OverlayService.cpp:26`) |
| `kRequestPlayerHealthUpdate` (`:50`) | `RequestPlayerHealthUpdate` | `GameServer.cpp:257-271` | `OverlayService::OnPlayerHealthUpdate` (`OverlayService.cpp:27,100`) |
| `kRequestWeatherChange` (`:51`) | `RequestWeatherChange` | `GameServer.cpp:257-271` | `WeatherService::OnWeatherChange` (`WeatherService.cpp:14,18`) |
| `kRequestCurrentWeather` (`:52`) | `RequestCurrentWeather` | `GameServer.cpp:257-271` | `WeatherService::OnRequestCurrentWeather` (`WeatherService.cpp:15,37`) |
| `kRequestSetWaypoint` (`:53`) | `RequestSetWaypoint` | `GameServer.cpp:257-271` | `MapService::OnSetWaypointRequest` (`MapService.cpp:13,18`) |
| `kRequestRemoveWaypoint` (`:54`) | `RequestRemoveWaypoint` | `GameServer.cpp:257-271` | `MapService::OnRemoveWaypointRequest` (`MapService.cpp:15,33`) |
| `kSetTimeCommandRequest` (`:55`) | `SetTimeCommandRequest` | `GameServer.cpp:257-271` | `CommandService::OnSetTimeCommand` (`CommandService.cpp:22`) |
| `kRequestActionEvents` (`:56`) | `RequestActionEvents` | `GameServer.cpp:257-271` | `CharacterService::OnActionEventsRequest` (`CharacterService.cpp:61,422`) |

### 2.2 `ServerOpcode` (`Code/encoding/Opcodes.h:60-118`, `Code/encoding/Messages/ServerMessageFactory.h:69-79`)
Despacho genérico em `TransportService::TransportService` (`Code/client/Services/Generic/TransportService.cpp:46-59`): `m_dispatcher.trigger(*pRealMessage)`. Exceção: `AuthenticationResponse` (`TransportService.cpp:62-66`).

| `ServerOpcode` (`Opcodes.h`) | Struct | Despacho Cliente | Assinante / Handler (`Code/client/Services/*`) |
| --- | --- | --- | --- |
| `kAuthenticationResponse` (`:62`) | `AuthenticationResponse` | `TransportService.cpp:62-66` | `TransportService::HandleAuthenticationResponse` (`TransportService.cpp:205`) |
| `kAssignCharacterResponse` (`:63`) | `AssignCharacterResponse` | `TransportService.cpp:50-54` | `CharacterService::OnAssignCharacter` (`CharacterService.cpp:85`) |
| `kServerReferencesMoveRequest` (`:64`) | `ServerReferencesMoveRequest` | `TransportService.cpp:50-54` | `CharacterService::OnReferencesMoveRequest` (`CharacterService.cpp:87,651`) |
| `kServerTimeSettings` (`:65`) | `ServerTimeSettings` | `TransportService.cpp:50-54` | `CalendarService::OnTimeUpdate` (`CalendarService.cpp:24`) |
| `kCharacterSpawnRequest` (`:66`) | `CharacterSpawnRequest` | `TransportService.cpp:50-54` | `CharacterService::OnCharacterSpawn` (`CharacterService.cpp:86`) |
| `kNotifyFactionsChanges` (`:67`) | `NotifyFactionsChanges` | `TransportService.cpp:50-54` | `CharacterService::OnFactionsChanges` (`CharacterService.cpp:89`) |
| `kNotifyRemoveCharacter` (`:68`) | `NotifyRemoveCharacter` | `TransportService.cpp:50-54` | `CharacterService::OnRemoveCharacter` (`CharacterService.cpp:91`) |
| `kNotifyQuestUpdate` (`:69`) | `NotifyQuestUpdate` | `TransportService.cpp:50-54` | `QuestService::OnQuestUpdate` (`QuestService.cpp:45`) |
| `kNotifyPlayerList` (`:70`) | `NotifyPlayerList` | `TransportService.cpp:50-54` | `PartyService::OnPlayerList` (`PartyService.cpp:33,109`) |
| `kNotifyPartyInfo` (`:71`) | `NotifyPartyInfo` | `TransportService.cpp:50-54` | `PartyService::OnPartyInfo` (`PartyService.cpp:34,114`) |
| `kNotifyPartyInvite` (`:72`) | `NotifyPartyInvite` | `TransportService.cpp:50-54` | `PartyService::OnPartyInvite` (`PartyService.cpp:35,143`) |
| `kNotifyPartyJoined` (`:73`) | `NotifyPartyJoined` | `TransportService.cpp:50-54` | `PartyService::OnPartyJoined` (`PartyService.cpp:36,154`) |
| `kNotifyPartyLeft` (`:74`) | `NotifyPartyLeft` | `TransportService.cpp:50-54` | `PartyService::OnPartyLeft` (`PartyService.cpp:37,166`) |
| `kNotifyActorValueChanges` (`:75`) | `NotifyActorValueChanges` | `TransportService.cpp:50-54` | `ActorValueService::OnActorValueChanges` (`ActorValueService.cpp:35`) |
| `kNotifyActorMaxValueChanges` (`:76`) | `NotifyActorMaxValueChanges` | `TransportService.cpp:50-54` | `ActorValueService::OnActorMaxValueChanges` (`ActorValueService.cpp:36`) |
| `kNotifyHealthChangeBroadcast` (`:77`) | `NotifyHealthChangeBroadcast` | `TransportService.cpp:50-54` | `ActorValueService::OnHealthChangeBroadcast` (`ActorValueService.cpp:38`) |
| `kNotifyActivate` (`:78`) | `NotifyActivate` | `TransportService.cpp:50-54` | `ObjectService::OnActivateNotify` (`ObjectService.cpp:36`) |
| `kNotifyLockChange` (`:79`) | `NotifyLockChange` | `TransportService.cpp:50-54` | `ObjectService::OnLockChangeNotify` (`ObjectService.cpp:38`) |
| `kAssignObjectsResponse` (`:80`) | `AssignObjectsResponse` | `TransportService.cpp:50-54` | `ObjectService::OnAssignObjectsResponse` (`ObjectService.cpp:39`) |
| `kNotifyDeathStateChange` (`:81`) | `NotifyDeathStateChange` | `TransportService.cpp:50-54` | `ActorValueService::OnDeathStateChange` (`ActorValueService.cpp:39`) |
| `kNotifyOwnershipTransfer` (`:82`) | `NotifyOwnershipTransfer` | `TransportService.cpp:50-54` | `CharacterService::OnOwnershipTransfer` (`CharacterService.cpp:90`) |
| `kNotifyObjectInventoryChanges` (`:83`) | `NotifyObjectInventoryChanges` | `TransportService.cpp:50-54` | *Sem assinante em `Code/client/Services`* |
| `kNotifyInventoryChanges` (`:84`) | `NotifyInventoryChanges` | `TransportService.cpp:50-54` | `InventoryService::OnNotifyInventoryChanges` (`InventoryService.cpp:38,148`) |
| `kNotifySpellCast` (`:85`) | `NotifySpellCast` | `TransportService.cpp:50-54` | `MagicService::OnNotifySpellCast` (`MagicService.cpp:41`) |
| `kNotifyInterruptCast` (`:86`) | `NotifyInterruptCast` | `TransportService.cpp:50-54` | `MagicService::OnNotifyInterruptCast` (`MagicService.cpp:43`) |
| `kNotifyAddTarget` (`:87`) | `NotifyAddTarget` | `TransportService.cpp:50-54` | `MagicService::OnNotifyAddTarget` (`MagicService.cpp:45`) |
| `kNotifyRemoveSpell` (`:88`) | `NotifyRemoveSpell` | `TransportService.cpp:50-54` | `MagicService::OnNotifyRemoveSpell` (`MagicService.cpp:47`) |
| `kNotifyProjectileLaunch` (`:89`) | `NotifyProjectileLaunch` | `TransportService.cpp:50-54` | `CombatService::OnNotifyProjectileLaunch` (`CombatService.cpp:27`) |
| `kNotifyScriptAnimation` (`:90`) | `NotifyScriptAnimation` | `TransportService.cpp:50-54` | `ObjectService::OnNotifyScriptAnimation` (`ObjectService.cpp:41`) |
| `kNotifyDrawWeapon` (`:91`) | `NotifyDrawWeapon` | `TransportService.cpp:50-54` | *Sem assinante em `Code/client/Services`* (`InventoryService.cpp:10` só inclui header) |
| `kNotifyMount` (`:92`) | `NotifyMount` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyMount` (`CharacterService.cpp:94`) |
| `kNotifyNewPackage` (`:93`) | `NotifyNewPackage` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyNewPackage` (`CharacterService.cpp:97`) |
| `kNotifyRespawn` (`:94`) | `NotifyRespawn` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyRespawn` (`CharacterService.cpp:99`) |
| `kNotifySyncExperience` (`:95`) | `NotifySyncExperience` | `TransportService.cpp:50-54` | `CharacterService::OnNotifySyncExperience` (`CharacterService.cpp:103`) |
| `kNotifyEquipmentChanges` (`:96`) | `NotifyEquipmentChanges` | `TransportService.cpp:50-54` | `InventoryService::OnNotifyEquipmentChanges` (`InventoryService.cpp:39,200`) |
| `kNotifyChatMessageBroadcast` (`:97`) | `NotifyChatMessageBroadcast` | `TransportService.cpp:50-54` | `OverlayService::OnChatMessageReceived` (`OverlayService.cpp:118,332`) |
| `kTeleportCommandResponse` (`:98`) | `TeleportCommandResponse` | `TransportService.cpp:50-54` | `CommandService::OnTeleportCommandResponse` (`CommandService.cpp:25`) |
| `kStringCacheUpdate` (`:99`) | `StringCacheUpdate` | `TransportService.cpp:50-54` | `StringCacheService::HandleStringCacheUpdate` (`StringCacheService.cpp:14`) |
| `kNotifyPlayerRespawn` (`:100`) | `NotifyPlayerRespawn` | `TransportService.cpp:50-54` | `PlayerService::OnNotifyPlayerRespawn` (`PlayerService.cpp:44`) |
| `kNotifyDialogue` (`:101`) | `NotifyDialogue` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyDialogue` (`CharacterService.cpp:106,1180`) |
| `kNotifySubtitle` (`:102`) | `NotifySubtitle` | `TransportService.cpp:50-54` | `CharacterService::OnNotifySubtitle` (`CharacterService.cpp:109,1228`) |
| `kNotifyPlayerDialogue` (`:103`) | `NotifyPlayerDialogue` | `TransportService.cpp:50-54` | `OverlayService::OnPlayerDialogue` (`OverlayService.cpp:121,345`) |
| `kNotifyActorTeleport` (`:104`) | `NotifyActorTeleport` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyActorTeleport` (`CharacterService.cpp:111,1246`) |
| `kNotifyPlayerLeft` (`:105`) | `NotifyPlayerLeft` | `TransportService.cpp:50-54` | `OverlayService::OnPlayerLeft` (`OverlayService.cpp:120,378`) |
| `kNotifyPlayerJoined` (`:106`) | `NotifyPlayerJoined` | `TransportService.cpp:50-54` | `OverlayService::OnPlayerJoined` (`OverlayService.cpp:119,365`) |
| `kNotifyPlayerLevel` (`:107`) | `NotifyPlayerLevel` | `TransportService.cpp:50-54` | `OverlayService::OnPlayerLevel` (`OverlayService.cpp:124,386`) |
| `kNotifyPlayerCellChanged` (`:108`) | `NotifyPlayerCellChanged` | `TransportService.cpp:50-54` | `OverlayService::OnPlayerCellChanged` (`OverlayService.cpp:125,394`) |
| `kNotifyTeleport` (`:109`) | `NotifyTeleport` | `TransportService.cpp:50-54` | `OverlayService::OnNotifyTeleport` (`OverlayService.cpp:126,403`) |
| `kNotifyPlayerHealthUpdate` (`:110`) | `NotifyPlayerHealthUpdate` | `TransportService.cpp:50-54` | `OverlayService::OnNotifyPlayerHealthUpdate` (`OverlayService.cpp:127,430`) |
| `kNotifySettingsChange` (`:111`) | `NotifySettingsChange` | `TransportService.cpp:50-54` | `TransportService::HandleNotifySettingsChange` (`TransportService.cpp:40,284`) |
| `kNotifyWeatherChange` (`:112`) | `NotifyWeatherChange` | `TransportService.cpp:50-54` | `WeatherService::OnWeatherChange` (`WeatherService.cpp:25`) |
| `kNotifySetWaypoint` (`:113`) | `NotifySetWaypoint` | `TransportService.cpp:50-54` | `MapService::OnNotifySetWaypoint` (`MapService.cpp:18`) |
| `kNotifyRemoveWaypoint` (`:114`) | `NotifyRemoveWaypoint` | `TransportService.cpp:50-54` | `MapService::OnNotifyRemoveWaypoint` (`MapService.cpp:20`) |
| `kNotifySetTimeResult` (`:115`) | `NotifySetTimeResult` | `TransportService.cpp:50-54` | *Sem assinante em `Code/client/Services`* |
| `kNotifyActionEvents` (`:116`) | `NotifyActionEvents` | `TransportService.cpp:50-54` | `CharacterService::OnNotifyActionEvents` (`CharacterService.cpp:88,679`) |

---

## 3. Serviços e Assinaturas de Eventos

### 3.1 Cliente (`Code/client/World.cpp:30-57`)
- **`RunnerService`** (`Generic/RunnerService.cpp:7-10`): sem `.connect`, drenado em `World::Update()` (`World.cpp:74`).
- **`TransportService`** (`Generic/TransportService.cpp:39-42`): `UpdateEvent`, `NotifySettingsChange`, `ConnectedEvent`, `DisconnectedEvent`.
- **`ImguiService`** (`Generic/ImguiService.cpp:13-16`): sem `.connect` (emite `OnDraw`).
- **`DiscoveryService`** (`Generic/DiscoveryService.cpp:55-56`): `PreUpdateEvent`, `ConnectedEvent`.
- **`OverlayService`** (`Generic/OverlayService.cpp:114-129`): `UpdateEvent`, `ConnectedEvent`, `DisconnectedEvent`, `ConnectionErrorEvent`, `NotifyChatMessageBroadcast`, `NotifyPlayerJoined`, `NotifyPlayerLeft`, `NotifyPlayerDialogue`, `on_destroy<WaitingFor3D>`, `on_destroy<PlayerComponent>`, `NotifyPlayerLevel`, `NotifyPlayerCellChanged`, `NotifyTeleport`, `NotifyPlayerHealthUpdate`, `PartyJoinedEvent`, `PartyLeftEvent`.
- **`InputService`** (`Generic/InputService.cpp`): sem `.connect`.
- **`CharacterService`** (`Generic/CharacterService.cpp:76-113`): `ActorAddedEvent`, `ActorRemovedEvent`, `UpdateEvent`, `ActionEvent`, `ConnectedEvent`, `DisconnectedEvent`, `AssignCharacterResponse`, `CharacterSpawnRequest`, `ServerReferencesMoveRequest`, `NotifyActionEvents`, `NotifyFactionsChanges`, `NotifyOwnershipTransfer`, `NotifyRemoveCharacter`, `MountEvent`, `NotifyMount`, `InitPackageEvent`, `NotifyNewPackage`, `NotifyRespawn`, `BeastFormChangeEvent`, `AddExperienceEvent`, `NotifySyncExperience`, `DialogueEvent`, `NotifyDialogue`, `SubtitleEvent`, `NotifySubtitle`, `NotifyActorTeleport`, `PartyJoinedEvent`.
- **`DebugService`** (`Debug/DebugService.cpp:104-108`): `UpdateEvent`, `ImguiService::OnDraw`, `DialogueEvent`, `SubtitleEvent`, `MoveActorEvent`.
- **`PapyrusService`** (`Generic/PapyrusService.cpp:9`): `PapyrusFunctionRegisterEvent`.
- **`DiscordService`** (`Generic/DiscordService.cpp:26`): `LocationChangeEvent`.
- **`ObjectService`** (`Generic/ObjectService.cpp:33-41`): `DisconnectedEvent`, `CellChangeEvent`, `ActivateEvent`, `NotifyActivate`, `LockChangeEvent`, `NotifyLockChange`, `AssignObjectsResponse`, `ScriptAnimationEvent`, `NotifyScriptAnimation`.
- **`CalendarService`** (`Generic/CalendarService.cpp:24-26`): `ServerTimeSettings`, `UpdateEvent`, `DisconnectedEvent`.
- **`QuestService`** (`Generic/QuestService.cpp:41-45`): `ConnectedEvent`, `UpdateEvent`, `DisconnectedEvent`, `PartyLeftEvent`, `NotifyQuestUpdate`.
- **`PartyService`** (`Generic/PartyService.cpp:30-37`): `UpdateEvent`, `DisconnectedEvent`, `NotifyPlayerList`, `NotifyPartyInfo`, `NotifyPartyInvite`, `NotifyPartyJoined`, `NotifyPartyLeft`.
- **`ActorValueService`** (`Generic/ActorValueService.cpp:31-39`): `on_construct<LocalComponent>`, `DisconnectedEvent`, `ActorRemovedEvent`, `UpdateEvent`, `NotifyActorValueChanges`, `NotifyActorMaxValueChanges`, `HealthChangeEvent`, `NotifyHealthChangeBroadcast`, `NotifyDeathStateChange`.
- **`InventoryService`** (`Generic/InventoryService.cpp:35-39`): `UpdateEvent`, `InventoryChangeEvent`, `EquipmentChangeEvent`, `NotifyInventoryChanges`, `NotifyEquipmentChanges`.
- **`MagicService`** (`Generic/MagicService.cpp:39-47`): `UpdateEvent`, `SpellCastEvent`, `NotifySpellCast`, `InterruptCastEvent`, `NotifyInterruptCast`, `AddTargetEvent`, `NotifyAddTarget`, `RemoveSpellEvent`, `NotifyRemoveSpell`.
- **`CommandService`** (`Generic/CommandService.cpp:24-25`): `SetTimeCommandEvent`, `TeleportCommandResponse`.
- **`PlayerService`** (`Generic/PlayerService.cpp:40-50`): `UpdateEvent`, `ConnectedEvent`, `DisconnectedEvent`, `ServerSettings`, `NotifyPlayerRespawn`, `GridCellChangeEvent`, `CellChangeEvent`, `PlayerDialogueEvent`, `PlayerLevelEvent`, `PartyJoinedEvent`, `PartyLeftEvent`.
- **`StringCacheService`** (`Generic/StringCacheService.cpp:12-14`): `ConnectedEvent`, `DisconnectedEvent`, `StringCacheUpdate`.
- **`CombatService`** (`Generic/CombatService.cpp:23-27`): `UpdateEvent`, `HitEvent`, `on_destroy<LocalComponent>`, `ProjectileLaunchedEvent`, `NotifyProjectileLaunch`.
- **`WeatherService`** (`Generic/WeatherService.cpp:19-25`): `UpdateEvent`, `DisconnectedEvent`, `PartyJoinedEvent`, `PartyLeftEvent`, `on_destroy<WaitingFor3D>`, `on_destroy<PlayerComponent>`, `NotifyWeatherChange`.
- **`MapService`** (`Generic/MapService.cpp:18-24`): `NotifySetWaypoint`, `NotifyRemoveWaypoint`, `SetWaypointEvent`, `RemoveWaypointEvent`.

### 3.2 Servidor (`Code/server/World.cpp:23-50`)
- **`CharacterService`** (`CharacterService.cpp:51-68`): `UpdateEvent`, `CharacterInteriorCellChangeEvent`, `CharacterExteriorCellChangeEvent`, `OwnershipTransferEvent`, `CharacterRemoveEvent`, `CharacterSpawnedEvent`, e `PacketEvent<...>` de `AssignCharacterRequest`, `RequestOwnershipTransfer`, `RequestOwnershipClaim`, `ClientReferencesMoveRequest`, `RequestActionEvents`, `RequestFactionsChanges`, `MountRequest`, `NewPackageRequest`, `RequestRespawn`, `SyncExperienceRequest`, `DialogueRequest`, `SubtitleRequest`.
- **`PlayerService`** (`PlayerService.cpp:29-33`): `PacketEvent<EnterInteriorCellRequest>`, `PacketEvent<ShiftGridCellRequest>`, `PacketEvent<EnterExteriorCellRequest>`, `PacketEvent<PlayerRespawnRequest>`, `PacketEvent<PlayerLevelRequest>`.
- **`CalendarService`** (`CalendarService.cpp:16-17`): `UpdateEvent`, `PlayerJoinEvent`.
- **`ObjectService`** (`ObjectService.cpp:21-25`): `PlayerLeaveCellEvent`, `PacketEvent<AssignObjectsRequest>`, `PacketEvent<ActivateRequest>`, `PacketEvent<LockChangeRequest>`, `PacketEvent<ScriptAnimationRequest>`.
- **`ServerListService`** (`ServerListService.cpp:23`): `UpdateEvent`.
- **`QuestService`** (`QuestService.cpp:20`): `PacketEvent<RequestQuestUpdate>`.
- **`PartyService`** (`PartyService.cpp:24-32`): `UpdateEvent`, `PlayerJoinEvent`, `PlayerLeaveEvent`, e `PacketEvent<...>` de `PartyInviteRequest`, `PartyAcceptInviteRequest`, `PartyLeaveRequest`, `PartyCreateRequest`, `PartyChangeLeaderRequest`, `PartyKickRequest`.
- **`ActorValueService`** (`ActorValueService.cpp:17-20`): `PacketEvent<RequestActorValueChanges>`, `PacketEvent<RequestActorMaxValueChanges>`, `PacketEvent<RequestHealthChangeBroadcast>`, `PacketEvent<RequestDeathStateChange>`.
- **`InventoryService`** (`InventoryService.cpp:23-25`): `PacketEvent<RequestInventoryChanges>`, `PacketEvent<RequestEquipmentChanges>`, `PacketEvent<DrawWeaponRequest>`.
- **`MagicService`** (`MagicService.cpp:18-21`): `PacketEvent<SpellCastRequest>`, `PacketEvent<InterruptCastRequest>`, `PacketEvent<AddTargetRequest>`, `PacketEvent<RemoveSpellRequest>`.
- **`OverlayService`** (`OverlayService.cpp:24-27`): `PacketEvent<SendChatMessageRequest>`, `PacketEvent<PlayerDialogueRequest>`, `PacketEvent<TeleportRequest>`, `PacketEvent<RequestPlayerHealthUpdate>`.
- **`CommandService`** (`CommandService.cpp:22-23`): `PacketEvent<SetTimeCommandRequest>`, `PacketEvent<TeleportCommandRequest>`.
- **`StringCacheService`** (`StringCacheService.cpp:10`): `UpdateEvent`.
- **`CombatService`** (`CombatService.cpp:12`): `PacketEvent<ProjectileLaunchRequest>`.
- **`WeatherService`** (`WeatherService.cpp:14-15`): `PacketEvent<RequestWeatherChange>`, `PacketEvent<RequestCurrentWeather>`.
- **`MapService`** (`MapService.cpp:12-15`): `PacketEvent<RequestSetWaypoint>`, `PacketEvent<RequestRemoveWaypoint>`.
- **`ScriptService`** (`ScriptService.cpp:56-60`): `UpdateEvent`, `PlayerEnterWorldEvent`.

---

## 4. Hooks de Engine e Threads Conhecidas

Ver inventário completo de 24 arquivos e premissas de thread/lifetime em [ARQUITETURA-AUDITORIA.md](ARQUITETURA-AUDITORIA.md#2-invent%C3%A1rio-de-call-sites-de-hooks-de-engine-evb-011) (Seção 2 e Seção 3.3). Em resumo:
- **Instalação:** `RunTiltedInit` (`Code/client/main.cpp:79-80`) chama `TiltedOnlineApp::InstallHooks2()` (`TiltedOnlineApp.cpp:145-151`, que executa `TiltedPhoques::Initializer::RunAll()` + `DInputHook::Install()`) e `TP_HOOK_COMMIT`.
- **Threads conhecidas:** Main/Game thread (`World::Update()` + `RunnerService::OnUpdate`), Render thread (`BSGraphicsRenderer.cpp` `Hook_StopTimer` -> `OnRender()`), Input poll thread (`BSInputDeviceManager.cpp`), Tasklet worker threads (`BSTaskletManager.cpp` `TaskletThread0..5`), Memory/allocation threads (`Memory.cpp` IAT hooks), `DiscordService` detached thread (16ms), e no servidor `ServerListService::Announce` detached thread + GNS/libuv.

---

## 5. Testes Existentes

- **Compilação e execução em `everbound-dev`:** **NAO VERIFICADO** (nenhum build executado nesta tarefa; Neon 2 executando `EVB-002`).

| Alvo | Framework | Arquivos | O que cobre | O que NÃO cobre |
| --- | --- | --- | --- | --- |
| `TPTests` | Catch2 | `Code/tests/main.cpp`, `encoding.cpp`, `playback_clock.cpp`, `../client/Systems/PlaybackClock.cpp` | `ClientMessageFactory::Extract` (2 msgs), `GameId`, `Vector3/2_NetQuantize`, `Rotator2_NetQuantize`, diffs de `ActionEvent`/`Mods`/`AnimationVariables`, 6 pacotes (`AuthenticationRequest/Response`, `AssignCharacterRequest`, `ClientReferencesMoveRequest`, `Request/NotifyActionEvents`), `StringCacheUpdate`, 10 seções de `PlaybackClock`. | Restante dos ~45+ tipos de mensagem/struct; fuzzing/truncamento/EOF/limites de `ReadVarInt`; todo `Code/client/Services` e `Games/Skyrim`; todo `Code/server`. |
| `Console_Tests` | GoogleTest | `Code/components/console/ConsoleRegistryTest.cpp`, `ConsoleUtilsTest.cpp`, `StringTokenizerTest.cpp` | Registro/execução de comandos, UTF-8, `IsNumber`, `StringTokenizer`. (`RegisterSetting` está comentado/vazio). | `CommandQueue` sob contenção/multithread; `IniSettingsProvider` / `CommandSettingsProvider`. |
| `ESLoader_Tests` | GoogleTest | `Code/components/es_loader/ESLoaderTest.cpp` | Leitura de `loadorder.txt` e registros ESM/ESP (depende de `Data\` do Skyrim ao lado do binário). | Arquivos malformados/truncados; comportamento quando `LoadFiles()` está desabilitado em `ESLoader::BuildRecordCollection`. |
| `Resources_Tests` | GoogleTest | `Code/components/resources/SemanticVersionTest.cpp` | Parsing e comparação de `SemanticVersion2`. | `ResourceCollection` e carregamento real de manifests. |
| `TiltedReverse_Tests` | Catch2 | `Libraries/TiltedReverse/Code/tests/src/main.cpp`, `reverse.cpp` | Load de `DLL.dll`/`DLL_r.dll` e `AutoPtr`. | Detours/ABI de hooks do jogo. |
| *Sem alvo ativo / vazios* | — | `Code/base/tests/*` (vazio/stub), `TiltedConnect/Code/tests/src/connect.cpp` (loop manual), `TiltedUi_Tests` (comentado), `Code/skyrim_ui/src/` (sem specs) | — | Toda a camada de transporte (`TiltedConnect`), `BaseLib`, `CommonLib`, launcher/early loader e UI Angular. |

---

## 6. Grafo de Chamadas Textual (3 Fluxos)

### 6.1 Fluxo 1: Join / Auth
```text
OverlayClient::ProcessConnectMessage (Code/client/Services/Generic/OverlayClient.cpp:92-106)
  -> TransportService::Connect (Code/client/Services/TransportService.h:22)
  -> TransportService::OnConnected (Code/client/Services/Generic/TransportService.cpp:113-167)
     -> preenche AuthenticationRequest -> Send(request) (:166)
  ==[rede: kAuthenticationRequest]==>
GameServer::OnConsume (Code/server/GameServer.cpp:554-568)
  -> m_messageHandlers[AuthenticationRequest::Opcode] (:279-283)
  -> GameServer::HandleAuthenticationRequest (Code/server/GameServer.cpp:769-966)
     -> valida versao/slots/SKSE/MO2/senha/ModPolicy (:789-882)
     -> PlayerManager::Create(aConnectionId) (:904) -> ScriptService::HandlePlayerJoin (:913)
     -> Send(aConnectionId, AuthenticationResponse{kAccepted}) (:929-930)
     -> envia StringCache (:937) + NotifyPlayerJoined (:939-957)
     -> m_pWorld->GetDispatcher().trigger(PlayerJoinEvent) (:959)
  ==[rede: kAuthenticationResponse]==>
TransportService::OnConsume (Code/client/Services/Generic/TransportService.cpp:97-111)
  -> m_messageHandlers[AuthenticationResponse::Opcode] (:62-66)
  -> TransportService::HandleAuthenticationResponse (Code/client/Services/Generic/TransportService.cpp:205-282)
     -> [kAccepted] m_connected=true (:210) -> SetServerSettings (:212)
     -> trigger(UserMods) (:214), trigger(Settings) (:215), trigger(ConnectedEvent) (:216)
     -> [rejeicao] trigger(ConnectionErrorEvent) (:281)
```

### 6.2 Fluxo 2: Movimento de Ator
```text
[Hook] HookSetPosition (Code/client/Games/Skyrim/Actor.cpp:907-925, hook :1337) [bloqueia remoto; permite local]
[Frame] World::Update -> CharacterService::OnUpdate (Code/client/Services/Generic/CharacterService.cpp:298-304)
  -> CharacterService::RunLocalUpdates (:1814-1874, throttle 30ms)
     -> AnimationSystem::SerializeMovement(m_world, pActor, movementMessage.Updates[id]) (:1865)
     -> TransportService::Send(movementMessage, kUnreliableNoNagle/kUnreliable) (:1861,1873)
  ==[rede: kClientReferencesMoveRequest]==>
GameServer::OnConsume -> m_messageHandlers[ClientReferencesMoveRequest::Opcode] (Code/server/GameServer.cpp:257-271)
  -> CharacterService::OnReferencesMoveRequest (Code/server/Services/CharacterService.cpp:371-420)
     -> OwnerView<MovementComponent, CellIdComponent, CharacterComponent> (:373)
     -> atualiza MovementComponent/CellIdComponent (:392-404)
     -> monta ServerReferencesMoveRequest por jogador em range -> pPlayer->Send(relay, kUnreliableNoNagle) (:406-419)
  ==[rede: kServerReferencesMoveRequest]==>
TransportService::OnConsume -> m_dispatcher.trigger(*pRealMessage) (Code/client/Services/Generic/TransportService.cpp:50-54)
  -> CharacterService::OnReferencesMoveRequest (Code/client/Services/Generic/CharacterService.cpp:651-677)
     -> InterpolationSystem::AddPoint(interpolationComponent, point, cArrivalTime) (:675)
[Frame] CharacterService::RunRemoteUpdates (:1876-1930)
  -> InterpolationSystem::Update(pActor, interpolationComponent, cNow) (Code/client/Systems/InterpolationSystem.cpp:25-120)
     -> apActor->ForcePosition(aInterpolationComponent.Position) (:99)
```

### 6.3 Fluxo 3: Troca de Inventário
```text
[Hooks] Actor::HookAddInventoryItem (:1063), HookPickUpObject (:1082), HookDropObject (:1110) -> QueueActorInventoryChange (Actor.cpp:61-73)
        PlayerCharacter::HookPickUpObject (PlayerCharacter.cpp:165-190) -> Runner::Trigger
        TESObjectREFR::HookAddInventoryItem (:1051), HookRemoveInventoryItem (:1072) -> QueueReferenceInventoryChange (TESObjectREFR.cpp:43-59)
  -> RunnerService::Trigger(InventoryChangeEvent) (Code/client/Services/RunnerService.h:25-28)
[Main thread] World::Update -> RunnerService::OnUpdate (World.cpp:74, RunnerService.cpp:17-20)
  -> InventoryService::OnInventoryChangeEvent (Code/client/Services/Generic/InventoryService.cpp:47-100)
     -> valida OwnershipEpoch/ServerId (:60-88) -> TransportService::Send(RequestInventoryChanges) (:90-97)
  ==[rede: kRequestInventoryChanges]==>
GameServer::OnConsume -> m_messageHandlers[RequestInventoryChanges::Opcode] (Code/server/GameServer.cpp:257-271)
  -> InventoryService::OnInventoryChanges (Code/server/Services/InventoryService.cpp:28-97)
     -> valida OwnerComponent/OwnershipEpoch ou interacao NPC em range (:54-71)
     -> inventoryComponent.Content.AddOrRemoveEntry(message.Item) (:81-82)
     -> SendToPlayersInRange(NotifyInventoryChanges, cOrigin, sender) (:87-96)
  ==[rede: kNotifyInventoryChanges]==>
TransportService::OnConsume -> m_dispatcher.trigger(*pRealMessage) (TransportService.cpp:50-54)
  -> InventoryService::OnNotifyInventoryChanges (Code/client/Services/Generic/InventoryService.cpp:148-198)
     -> ScopedInventoryOverride _ (:182,196)
     -> [ator + Drop] pActor->DropOrPickUpObject(acMessage.Item, nullptr, nullptr) (:185, Actor.cpp:1128-1145)
     -> [ator / objeto] pActor->AddOrRemoveItem(acMessage.Item) / pObject->AddOrRemoveItem(acMessage.Item) (:187,197, TESObjectREFR.cpp:884-938)
```
