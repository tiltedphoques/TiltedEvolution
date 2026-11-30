# EVB-ENG-01 · Inventário de ponteiros e hooks (1.7.104)

Gerado por `testlab/scripts/hook_inventory.py`. **Evidência: código-fonte + ID resolvido em `versionlib-1-7-104-0.bin` (formato 5, tabela u32 por ID) + 12 primeiros bytes lidos do `SkyrimSE.exe`.** A relação de hooks usa declarações e atribuições diretas anteriores no mesmo arquivo.
As instalações condicionais e os casos sem atribuição direta pedem revisão manual.
Convenção de chamada, layout e threads continuam NÃO VERIFICADOS (exigem IDA/Ghidra).

Total: 239 declarações Address Library, 73 locais TP_HOOK (72 ligados diretamente, 1 para revisão).

| Arquivo:linha | Nome | ID | Tipo | Detour no código | RVA (seção) | Bytes no arquivo | ABI/threads |
|---|---|---|---|---|---|---|---|
| Code/client/Games/Animation.cpp:69 | s_actorMediator | 403567 | `ActorMediator*` | — | 0x3230A38 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Animation.cpp:86 | ApplyAnimationVariables | 39004 | `TApplyAnimationVariables` | — | 0x6E2250 (.text) | `4c 8b dc 56 57 41 54 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Animation.cpp:87 | PerformComplexAction | 38953 | `TAnimationStep` | — | 0x6DFF90 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Animation.cpp:88 | qword_142F271B8 | 403566 | `void*` | — | 0x3230A30 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Animation.cpp:146 | s_vtbl | 188603 | `void*` | — | 0x18058F8 (.rdata) | `70 07 24 40 01 00 00 00 20 db 78 40` | NÃO VERIFICADO |
| Code/client/Games/Animation.cpp:162 | performAction | 38949 | `TPerformAction` | HookPerformAction (Code/client/Games/Animation.cpp:166) | 0x6DFBC0 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/BGSCreatedObjectManager.cpp:5 | pObjManager | 400320 | `BGSCreatedObjectManager*` | — | 0x219E588 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/FormFactory.cpp:10 | s_factories | 400508 | `IFormFactory*` | — | 0x21A3810 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Forms.cpp:15 | getFormById | 14617 | `TGetFormById` | — | 0x1E5860 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Forms.cpp:106 | internalGetChangeFlags | 35503 | `InternalGetChangeFlags` | — | 0x6132C0 (.text) | `89 54 24 10 57 48 83 ec 30 48 c7 44` | NÃO VERIFICADO |
| Code/client/Games/Forms.cpp:108 | s_singleton | 403330 | `Unk*` | — | 0x3223E18 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/IAnimationGraphManagerHolder.cpp:10 | InternalSetFloatVariable | 32887 | `TSetFloatVariable` | — | 0x5535A0 (.text) | `f3 0f 11 54 24 18 48 83 ec 28 4c 8d` | NÃO VERIFICADO |
| Code/client/Games/IAnimationGraphManagerHolder.cpp:18 | InternalSetIntVariable | 32886 | `TSetIntVariable` | — | 0x553580 (.text) | `44 89 44 24 18 48 83 ec 28 4c 8d 44` | NÃO VERIFICADO |
| Code/client/Games/IAnimationGraphManagerHolder.cpp:26 | InternalSetBoolVariable | 32885 | `TSetBoolVariable` | — | 0x553560 (.text) | `44 88 44 24 18 48 83 ec 28 4c 8d 44` | NÃO VERIFICADO |
| Code/client/Games/IAnimationGraphManagerHolder.cpp:34 | InternalRevertAnimationGraphManager | 32883 | `TRevertAnimationGraphManager` | — | 0x5532C0 (.text) | `40 55 56 57 41 56 41 57 48 83 ec 30` | NÃO VERIFICADO |
| Code/client/Games/INISettingCollection.cpp:7 | settingCollection | 411155 | `INISettingCollection*` | — | 0x3327860 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Memory.cpp:15 | s_gameHeap | 400188 | `GameHeap` | — | 0x369A810 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Memory.cpp:72 | s_formAllocate | 68115 | `TFormAllocate` | — | 0xCDE250 (.text) | `48 89 5c 24 20 55 57 41 54 41 55 41` | NÃO VERIFICADO |
| Code/client/Games/Memory.cpp:136 | s_formAllocate | 68115 | `TFormAllocate` | HookFormAllocate (Code/client/Games/Memory.cpp:165) | 0xCDE250 (.text) | `48 89 5c 24 20 55 57 41 54 41 55 41` | NÃO VERIFICADO |
| Code/client/Games/Memory.cpp:138 | s_formFree | 68117 | `TFormFree` | — | 0xCDE6A0 (.text) | `48 85 d2 0f 84 0a 01 00 00 48 89 5c` | NÃO VERIFICADO |
| Code/client/Games/Misc/BSScript.cpp:98 | s_registerPapyrusFunction | 104788 | `TRegisterPapyrusFunction` | HookRegisterPapyrusFunction (Code/client/Games/Misc/BSScript.cpp:109) | 0x14B1FF0 (.text) | `40 53 55 56 57 41 54 41 55 41 56 41` | NÃO VERIFICADO |
| Code/client/Games/Misc/BSScript.cpp:99 | s_bindEverythingToScript | 55739 | `TBindEverythingToScript` | HookBindEverythingToScript (Code/client/Games/Misc/BSScript.cpp:110) | 0xA325A0 (.text) | `40 53 48 83 ec 20 48 8b d9 e8 12 5a` | NÃO VERIFICADO |
| Code/client/Games/Misc/BSScript.cpp:100 | s_signaturesMatch | 104359 | `TSignaturesMatch` | HookSignaturesMatch (Code/client/Games/Misc/BSScript.cpp:111) | 0x1496BB0 (.text) | `40 53 55 56 57 41 56 48 83 ec 30 48` | NÃO VERIFICADO |
| Code/client/Games/Misc/Lock.cpp:6 | realSetLock | 12401 | `TSetLock` | — | 0x180D30 (.text) | `0f b6 41 10 84 d2 74 06 0c 01 88 41` | NÃO VERIFICADO |
| Code/client/Games/Misc/MenuTopicManager.cpp:11 | s_singleton | 401099 | `MenuTopicManager*` | — | 0x31DF408 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Misc/MenuTopicManager.cpp:52 | s_playDialogueOption | 35269 | `TPlayDialogueOption` | HookPlayDialogueOption (Code/client/Games/Misc/MenuTopicManager.cpp:56) | 0x5EE6D0 (.text) | `40 57 48 83 ec 40 48 c7 44 24 30 fe` | NÃO VERIFICADO |
| Code/client/Games/Misc/SubtitleManager.cpp:15 | s_singleton | 400443 | `SubtitleManager*` | — | 0x21A05B0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Misc/SubtitleManager.cpp:30 | s_hideSubtitle | 52627 | `THideSubtitle` | — | 0x984080 (.text) | `4c 8b dc 53 55 56 57 41 54 41 56 41` | NÃO VERIFICADO |
| Code/client/Games/Misc/SubtitleManager.cpp:62 | s_showSubtitle | 52626 | `TShowSubtitle` | HookShowSubtitle (Code/client/Games/Misc/SubtitleManager.cpp:66) | 0x983E80 (.text) | `4c 8b dc 55 56 57 41 54 41 55 41 56` | NÃO VERIFICADO |
| Code/client/Games/ModManager.cpp:9 | modManager | 400269 | `ModManager*` | — | 0x219DED8 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/ModManager.cpp:68 | getCell | 13718 | `TModManager` | — | 0x1BB4E0 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/ModManager.cpp:76 | s_realSpawnNewREFR | 13723 | `TSpawnNewREFR` | — | 0x1BC1C0 (.text) | `48 8b c4 4c 89 48 20 48 89 50 10 55` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:38 | s_difficulty | 381472 | `int32_t` | — | 0x20B7278 (.data) | `00 00 00 00 00 00 00 00 70 49 92 41` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:44 | s_greetDistance | 370892 | `float` | — | 0x209FFC8 (.data) | `00 00 16 43 00 00 00 00 c0 c0 86 41` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:56 | s_getDifficultyMultiplier | 26503 | `TGetDifficultyMultiplier` | — | 0x421CC0 (.text) | `83 fa 18 75 2b 48 63 c9 48 8d 05 31` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:77 | fadeOutGame | 52847 | `TFadeOutGame` | — | 0x98DD00 (.text) | `40 57 41 56 41 57 48 83 ec 40 48 c7` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:136 | s_checkForNewPackage | 39114 | `TCheckForNewPackage` | HookCheckForNewPackage (Code/client/Games/References.cpp:144) | 0x6E8240 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:137 | s_initFromPackage | 38959 | `TInitFromPackage` | HookInitFromPackage (Code/client/Games/References.cpp:145) | 0x6E0420 (.text) | `40 55 56 57 41 56 41 57 48 83 ec 50` | NÃO VERIFICADO |
| Code/client/Games/References.cpp:138 | s_setCurrentPickREFR | 51093 | `TSetCurrentPickREFR` | HookSetCurrentPickREFR (Code/client/Games/References.cpp:146) | 0x90B9D0 (.text) | `4c 8b dc 56 57 41 56 48 81 ec 70 01` | NÃO VERIFICADO |
| Code/client/Games/Renderer.cpp:21 | s_instance | 411347 | `BGSRenderer*` | — | 0x3330188 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Renderer.cpp:28 | s_device | 411348 | `ID3D11Device*` | — | 0x3330190 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/SaveLoad.cpp:20 | ctor | 36035 | `CtorT` | — | 0x639590 (.text) | `40 53 48 83 ec 20 48 8b d9 e8 62 03` | NÃO VERIFICADO |
| Code/client/Games/SaveLoad.cpp:49 | ctor | 35993 | `CtorT` | — | 0x637820 (.text) | `48 8d 05 71 47 2d 01 48 89 01 33 c0` | NÃO VERIFICADO |
| Code/client/Games/SaveLoad.cpp:123 | s_readFormId | 36000 | `TBGSLoadFormBuffer_ReadFormId` | BGSLoadFormBuffer_LoadFormId (Code/client/Games/SaveLoad.cpp:131) | 0x637AB0 (.text) | `40 53 48 83 ec 20 44 8b 49 24 48 8b` | NÃO VERIFICADO |
| Code/client/Games/SaveLoad.cpp:124 | s_writeFormId | 36048 | `TBGSSaveFormBuffer_WriteFormId` | BGSSaveFormBuffer_WriteFormId (Code/client/Games/SaveLoad.cpp:132) | 0x639B00 (.text) | `48 89 5c 24 10 48 89 74 24 18 57 48` | NÃO VERIFICADO |
| Code/client/Games/SaveLoad.cpp:125 | s_writeId | 36047 | `TBGSSaveFormBuffer_WriteId` | BGSSaveFormBuffer_WriteId (Code/client/Games/SaveLoad.cpp:133) | 0x639A80 (.text) | `48 89 5c 24 10 48 89 74 24 18 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:179 | s_getLevel | 37334 | `TGetLevel` | — | 0x6797A0 (.text) | `48 8b 49 40 48 83 c1 30 e9 03 3c b6` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:210 | QueueUpdate | 40255 | `TQueueUpdate` | — | 0x739A40 (.text) | `40 55 56 57 48 83 ec 30 48 c7 44 24` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:261 | realSetLevelMod | 11806 | `TActorSetLevelMod` | — | 0x1693E0 (.text) | `40 53 55 56 57 41 56 48 83 ec 30 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:350 | s_setNoBleedoutRecovery | 38533 | `TSetNoBleedoutRecovery` | — | 0x6C7C50 (.text) | `40 53 48 83 ec 20 44 8b 89 04 02 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:423 | getPerkRank | 37698 | `TGetPerkRank` | — | 0x69F920 (.text) | `48 8b 81 f8 00 00 00 48 85 c0 74 0e` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:491 | s_interruptCast | 38757 | `TInterruptCast` | — | 0x6D6690 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:679 | s_getGoldAmount | 37527 | `TGetGoldAmount` | — | 0x68BE50 (.text) | `48 83 ec 28 48 83 c1 70 e8 c3 8d ad` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:791 | s_setFactionRankInternal | 37677 | `TSetFactionRankInternal` | — | 0x69D450 (.text) | `48 85 d2 0f 84 16 02 00 00 48 8b c4` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:799 | setPlayerTeammate | 37717 | `TSetPlayerTeammate` | — | 0x6A01C0 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1330 | s_actorProcess | 37356 | `TActorProcess` | HookActorProcess (Code/client/Games/Skyrim/Actor.cpp:1375) | 0x67C380 (.text) | `48 8b c4 55 56 57 41 54 41 55 41 56` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1331 | s_setPosition | 19790 | `TSetPosition` | HookSetPosition (Code/client/Games/Skyrim/Actor.cpp:1376) | 0x2F0EF0 (.text) | `48 89 5c 24 18 57 48 83 ec 20 8b 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1332 | s_removeSpell | 38717 | `TRemoveSpell` | HookRemoveSpell (Code/client/Games/Skyrim/Actor.cpp:1377) | 0x6D3F70 (.text) | `40 53 57 41 56 48 83 ec 40 32 db 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1333 | s_characterCtor | 40245 | `TCharacterConstructor` | HookCharacterConstructor (Code/client/Games/Skyrim/Actor.cpp:1378) | 0x739180 (.text) | `48 89 4c 24 08 53 48 83 ec 30 48 c7` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1334 | s_characterCtor2 | 40246 | `TCharacterConstructor2` | HookCharacterConstructor2 (Code/client/Games/Skyrim/Actor.cpp:1379) | 0x739280 (.text) | `48 89 4c 24 08 53 48 83 ec 30 48 c7` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1335 | s_characterDtor | 37175 | `TCharacterDestructor` | — | 0x670E20 (.text) | `40 57 41 56 41 57 48 83 ec 30 48 c7` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1336 | s_GetActorLocation | 19812 | `TGetLocation` | — | 0x2F3B70 (.text) | `40 53 48 83 ec 20 83 79 14 14 48 8b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1337 | s_ForceState | 37313 | `TForceState` | HookForceState (Code/client/Games/Skyrim/Actor.cpp:1380) | 0x677370 (.text) | `48 8b c4 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1338 | s_SpawnActorInWorld | 19742 | `TSpawnActorInWorld` | HookSpawnActorInWorld (Code/client/Games/Skyrim/Actor.cpp:1381) | 0x2EE6D0 (.text) | `40 55 56 57 41 56 41 57 48 83 ec 30` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1339 | s_damageActor | 37335 | `TDamageActor` | HookDamageActor (Code/client/Games/Skyrim/Actor.cpp:1382) | 0x6797C0 (.text) | `48 89 5c 24 10 48 89 74 24 18 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1340 | s_applyActorEffect | 35086 | `TApplyActorEffect` | HookApplyActorEffect (Code/client/Games/Skyrim/Actor.cpp:1383) | 0x5E7630 (.text) | `48 85 d2 0f 84 38 03 00 00 48 8b c4` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1341 | s_regenAttributes | 37448 | `TRegenAttributes` | HookRegenAttributes (Code/client/Games/Skyrim/Actor.cpp:1384) | 0x685C30 (.text) | `48 89 5c 24 08 57 48 83 ec 40 0f 29` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1342 | s_addInventoryItem | 37525 | `TAddInventoryItem` | HookAddInventoryItem (Code/client/Games/Skyrim/Actor.cpp:1385) | 0x68BA50 (.text) | `44 89 4c 24 20 55 56 57 41 54 41 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1343 | s_pickUpObject | 37521 | `TPickUpObject` | HookPickUpObject (Code/client/Games/Skyrim/Actor.cpp:1386) | 0x68B0E0 (.text) | `44 88 4c 24 20 55 56 57 41 54 41 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1344 | s_dropObject | 40454 | `TDropObject` | HookDropObject (Code/client/Games/Skyrim/Actor.cpp:1387) | 0x746E00 (.text) | `40 55 56 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1345 | s_updateDetectionState | 42704 | `TUpdateDetectionState` | HookUpdateDetectionState (Code/client/Games/Skyrim/Actor.cpp:1388) | 0x7C3FC0 (.text) | `40 53 48 83 ec 20 48 8b d9 48 8b 49` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1346 | s_processResponse | 39643 | `TProcessResponse` | HookProcessResponse (Code/client/Games/Skyrim/Actor.cpp:1389) | 0x70ABF0 (.text) | `48 8b c4 48 89 50 10 56 57 41 54 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1347 | s_initiateMountPackage | 37905 | `TInitiateMountPackage` | HookInitiateMountPackage (Code/client/Games/Skyrim/Actor.cpp:1390) | 0x6ABE40 (.text) | `4c 8b dc 53 55 56 57 41 54 41 56 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1348 | s_unequipObject | 37975 | `TUnequipObject` | HookUnequipObject (Code/client/Games/Skyrim/Actor.cpp:1391) | 0x6AFD40 (.text) | `48 8b c4 44 89 48 20 48 89 48 08 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1349 | s_speakSoundFunction | 37542 | `TSpeakSoundFunction` | HookSpeakSoundFunction (Code/client/Games/Skyrim/Actor.cpp:1392) | 0x68D490 (.text) | `48 8b c4 44 89 48 20 48 89 50 10 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1350 | addDeathItems | 37198 | `TAddDeathItems` | HookAddDeathItems (Code/client/Games/Skyrim/Actor.cpp:1393) | 0x672B90 (.text) | `40 55 56 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Actor.cpp:1351 | isFleeing | 37577 | `TIsFleeing` | HookIsFleeing (Code/client/Games/Skyrim/Actor.cpp:1394) | 0x691AA0 (.text) | `40 53 48 83 ec 20 48 8b d9 48 8b 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/AIProcess.cpp:6 | getCharController | 39856 | `TGetCharController` | — | 0x722110 (.text) | `48 8b 41 08 48 85 c0 74 08 48 8b 80` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/AIProcess.cpp:13 | knockExplosion | 39895 | `TKnockExplosion` | — | 0x7237C0 (.text) | `48 89 5c 24 18 55 56 57 48 8b ec 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:10 | s_instance | 400864 | `PlayerControls*` | — | 0x31A5698 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:17 | setActivateEnabled | 42345 | `TSetActivateEnabled` | — | 0x7AE150 (.text) | `48 8b 81 a0 01 00 00 48 85 c0 74 06` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:28 | s_instance | 400863 | `BSInputEnableManager*` | — | 0x31A5690 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:35 | s_isMovementControlsEnabled | 55485 | `TIsMovementControlsEnabled` | — | 0xA25270 (.text) | `48 8b 05 19 04 78 02 8b 88 20 01 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:42 | setEnabled | 68545 | `TSetEnabled` | — | 0xCEFAA0 (.text) | `48 83 ec 28 44 8b 91 20 01 00 00 45` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:66 | s_processInputEvent | 42338 | `TProcessInputEvent` | HookProcessInputEvent (Code/client/Games/Skyrim/AI/Movement/PlayerControls.cpp:70) | 0x7AD900 (.text) | `48 8b c4 56 57 41 54 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Camera/PlayerCamera.cpp:8 | s_instance | 400802 | `PlayerCamera*` | — | 0x31A5478 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Camera/PlayerCamera.cpp:15 | isFirstPerson | 21600 | `TIsFirstPerson` | — | 0x3389C0 (.text) | `40 53 48 83 ec 20 33 d2 49 8b d9 49` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Camera/PlayerCamera.cpp:37 | forceFirstPerson | 50790 | `TForceFirstPerson` | — | 0x8F8DE0 (.text) | `40 53 48 83 ec 20 8b 05 88 79 93 02` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Camera/PlayerCamera.cpp:44 | forceThirdPerson | 50796 | `TForceThirdPerson` | — | 0x8F8F40 (.text) | `40 57 48 83 ec 20 48 8b f9 33 c0 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Camera/TESCamera.cpp:8 | NiCameraRTTI | 410506 | `NiRTTI` | — | 0x331C690 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Combat/CombatController.cpp:8 | arrayQuickSort | 33285 | `TArrayQuickSort` | — | 0x564190 (.text) | `45 3b c1 0f 83 ee 00 00 00 44 89 4c` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Combat/CombatController.cpp:11 | sortTargetSelectors | 33282 | `TSortTargetSelectors` | — | 0x564090 (.text) | `8b 41 1c 8b 4a 1c 3b c8 76 06 b8 01` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Combat/CombatController.cpp:73 | setTarget | 33235 | `TSetTarget` | — | 0x5614A0 (.text) | `40 55 53 56 57 41 55 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Combat/CombatController.cpp:81 | s_updateTarget | 33236 | `TUpdateTarget` | HookUpdateTarget (Code/client/Games/Skyrim/Combat/CombatController.cpp:85) | 0x5617A0 (.text) | `40 53 56 57 41 56 48 83 ec 38 48 c7` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Components/TESActorBaseData.cpp:27 | s_CreateTemplateActorBase | 14375 | `TCreateTemplateActorBase` | — | 0x1DCF40 (.text) | `40 56 57 41 54 41 56 41 57 48 83 ec` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Components/TESContainer.cpp:7 | s_getItemCount | 14529 | `TGetItemCount` | — | 0x1E0B10 (.text) | `44 8b 49 10 33 c0 45 85 c9 74 1f 4c` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Components/TESTexture.cpp:9 | s_constructor | 14953 | `TConstructor` | — | 0x1F2950 (.text) | `48 89 4c 24 08 55 56 57 48 83 ec 30` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/DefaultObjectManager.cpp:9 | GetDefaultObjectManager | 13894 | `TGetDefaultObjectManager` | — | 0x1C8530 (.text) | `40 53 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/DefaultStringManager.cpp:9 | GetDefaultStringManager | 11437 | `TGetDefaultStringManager` | — | 0x1544F0 (.text) | `40 53 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Effects/InvisibilityEffect.cpp:27 | s_finish | 34370 | `TFinish` | HookFinish (Code/client/Games/Skyrim/Effects/InvisibilityEffect.cpp:31) | 0x5C9180 (.text) | `40 57 48 83 ec 50 48 8b f9 e8 e2 e3` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:80 | s_singleton | 400636 | `EquipManager*` | — | 0x31A42F8 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:88 | s_equipFunc | 38894 | `TEquipInternal` | — | 0x6DC310 (.text) | `48 85 d2 0f 84 c3 01 00 00 48 8b c4` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:100 | s_unequipFunc | 38901 | `TUnEquipInternal` | — | 0x6DCB00 (.text) | `4c 8b dc 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:112 | s_equipFunc | 38896 | `TEquipSpellInternal` | — | 0x6DC560 (.text) | `48 85 d2 74 61 48 89 5c 24 08 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:122 | s_unequipFunc | 38903 | `TUnEquipSpellInternal` | — | 0x6DCDA0 (.text) | `48 85 d2 74 61 48 89 5c 24 08 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:132 | s_equipFunc | 38897 | `TEquipShoutInternal` | — | 0x6DC5D0 (.text) | `48 83 ec 38 48 85 d2 74 1d 4d 85 c0` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:142 | s_unequipFunc | 38903 | `TUnEquipShoutInternal` | — | 0x6DCDA0 (.text) | `48 85 d2 74 61 48 89 5c 24 08 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:152 | s_unequipAll | 38899 | `TUnEquipAll` | — | 0x6DC8A0 (.text) | `40 57 48 83 ec 40 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:328 | s_equipFunc | 38929 | `TEquip` | EquipHook (Code/client/Games/Skyrim/EquipManager.cpp:342) | 0x6DE920 (.text) | `40 53 56 57 41 55 48 83 ec 38 48 3b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:329 | s_unequipFunc | 38934 | `TUnEquip` | UnEquipHook (Code/client/Games/Skyrim/EquipManager.cpp:343) | 0x6DF300 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:330 | s_equipSpellFunc | 38928 | `TEquipSpell` | EquipSpellHook (Code/client/Games/Skyrim/EquipManager.cpp:344) | 0x6DE5C0 (.text) | `40 53 56 57 41 55 48 83 ec 38 48 3b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:331 | s_unequipSpellFunc | 38933 | `TUnEquipSpell` | UnEquipSpellHook (Code/client/Games/Skyrim/EquipManager.cpp:345) | 0x6DF010 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:332 | s_equipShoutFunc | 38930 | `TEquipShout` | EquipShoutHook (Code/client/Games/Skyrim/EquipManager.cpp:346) | 0x6DEC80 (.text) | `40 56 57 41 55 41 57 48 83 ec 38 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/EquipManager.cpp:333 | s_unequipShoutFunc | 38935 | `TUnEquipShout` | UnEquipShoutHook (Code/client/Games/Skyrim/EquipManager.cpp:347) | 0x6DF550 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Events/EventDispacther.cpp:12 | s_registerSink | 54425 | `TRegisterSink` | — | 0x9F1EB0 (.text) | `48 85 d2 0f 84 60 01 00 00 48 89 54` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Events/EventDispacther.cpp:22 | s_unregisterSink | 54522 | `TUnRegisterSink` | — | 0x9F7730 (.text) | `48 85 d2 0f 84 6d 01 00 00 48 89 54` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Events/EventDispacther.cpp:32 | s_pushEvent | 19364 | `TPushEvent` | — | 0x2D5130 (.text) | `48 8b c4 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Events/EventDispacther.cpp:42 | s_getEventDispatcherManager | 14298 | `TGetEventDispatcherManager` | — | 0x1DA8F0 (.text) | `40 53 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraContainerChanges.cpp:9 | s_save | 16142 | `TSaveFunc` | — | 0x23EA40 (.text) | `48 89 5c 24 20 55 57 41 55 41 56 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraContainerChanges.cpp:18 | s_load | 16143 | `TLoadFunc` | — | 0x23EB70 (.text) | `4c 8b dc 49 89 4b 08 53 55 56 57 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraContainerChanges.cpp:27 | s_isQuestObject | 16005 | `TIsQuestObject` | — | 0x228E90 (.text) | `48 89 5c 24 10 57 48 83 ec 20 48 8b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraContainerChanges.cpp:36 | s_getArmor | 16113 | `TGetArmor` | — | 0x239820 (.text) | `48 83 ec 48 48 c7 44 24 20 fe ff ff` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:97 | setSoulData | 11620 | `TSetSoulData` | — | 0x160A60 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:104 | setChargeData | 11619 | `TSetChargeData` | — | 0x160960 (.text) | `40 53 55 56 57 41 56 48 83 ec 40 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:112 | setWornData | 11612 | `TSetWornData` | — | 0x1600D0 (.text) | `40 55 56 57 41 56 41 57 48 83 ec 30` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:119 | setPoison | 11822 | `TSetPoison` | — | 0x169C60 (.text) | `40 53 55 56 57 41 55 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:126 | setHealth | 11616 | `TSetHealth` | — | 0x160630 (.text) | `40 53 55 56 57 41 56 48 83 ec 40 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:133 | setEnchantmentData | 12060 | `TSetEnchantmentData` | — | 0x173170 (.text) | `40 56 57 41 54 41 56 41 57 48 83 ec` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/ExtraData/ExtraDataList.cpp:140 | s_hasQuestObjectAlias | 12052 | `THasQuestObjectAlias` | — | 0x172D30 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/EnchantmentItem.cpp:11 | addWeaponEnchantment | 36165 | `TAddWeaponEnchantment` | — | 0x63F130 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/EnchantmentItem.cpp:13 | addArmorEnchantment | 36166 | `TAddArmorEnchantment` | — | 0x63F1D0 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESObjectCELL.cpp:30 | s_getCOCPlacementInfo | 19075 | `TGetCOCPlacementInfo` | — | 0x2C35C0 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:10 | getAliasedRef | 25066 | `TGetAliasedRef` | — | 0x3D8590 (.text) | `44 89 44 24 18 57 48 83 ec 30 48 c7` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:36 | SetCompleted | 24991 | `TSetCompleted` | — | 0x3D0630 (.text) | `40 53 48 83 ec 30 48 8b d9 0f b7 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:43 | CompleteAll | 23231 | `TCompleteAllObjectives` | — | 0x382A60 (.text) | `48 89 5c 24 08 57 48 83 ec 20 48 8d` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:58 | IsStageDone | 25011 | `TIsStageDone` | — | 0x3D0EC0 (.text) | `48 8d 81 e8 00 00 00 44 0f b7 c2 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:65 | SetStopped | 24987 | `TSetStopped` | — | 0x3D0390 (.text) | `44 0f b7 81 dc 00 00 00 41 b9 fe ff` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:83 | SetRunning | 25003 | `TSetRunning` | — | 0x3D0CB0 (.text) | `48 89 74 24 18 57 48 83 ec 20 c6 02` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESQuest.cpp:92 | SetStage | 25004 | `TSetStage` | — | 0x3D0DC0 (.text) | `40 57 48 83 ec 20 f6 81 dc 00 00 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Forms/TESWorldSpace.cpp:6 | s_loadCell | 20460 | `TLoadCell` | — | 0x30D0E0 (.text) | `4c 8b dc 53 55 56 57 41 54 41 55 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Havok/bhkCharacterController.cpp:6 | s_physicsDeltaTime | 389089 | `float` | — | 0x20D1748 (.data) | `6f 12 83 3c 6f 12 83 3c 6f 12 83 3c` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/MenuControls.cpp:11 | s_instance | 401263 | `MenuControls*` | — | 0x31DFD78 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/Menus/HUDMenuUtils.cpp:19 | s_matrix | 406126 | `float[4][4]` | — | 0x32566D0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/Menus/HUDMenuUtils.cpp:20 | s_port | 406160 | `NiRect<float>` | — | 0x3257C78 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/UI.cpp:13 | s_instance | 400327 | `UI*` | — | 0x219E5C0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/UI.cpp:23 | s_isMenuOpen | 82074 | `TMenuSystem_IsOpen` | — | 0x1169530 (.text) | `40 53 48 83 ec 40 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Interface/UI.cpp:31 | s_CloseAll | 82088 | `TUI_CloseAll` | — | 0x116B3B0 (.text) | `40 56 57 41 54 41 56 41 57 48 83 ec` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/LoadingScreen.cpp:49 | s_requestLoadingText | 51925 | `TRequestLoadingText` | — | 0x94B8A0 (.text) | `48 8b c4 55 41 56 41 57 48 8d 68 a1` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:63 | s_spellCast | 34144 | `TSpellCast` | HookSpellCast (Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:69) | 0x5BFDD0 (.text) | `48 8b c4 56 57 41 54 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:64 | s_interruptCast | 34140 | `TInterruptCast` | HookInterruptCast (Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:70) | 0x5BF6A0 (.text) | `40 53 48 83 ec 20 48 89 7c 24 30 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicCaster.cpp:7 | s_castSpell | 34401 | `TCastSpell` | — | 0x5CA260 (.text) | `40 57 48 83 ec 50 48 c7 44 24 30 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicCaster.cpp:16 | s_interruptCast | 34408 | `TInterruptCast` | — | 0x5CAAE0 (.text) | `40 53 48 83 ec 20 48 83 79 28 00 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:42 | dispelAllSpells | 34512 | `TDispelAllSpells` | — | 0x5D1400 (.text) | `40 53 48 83 ec 40 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:90 | getTargetAsActor | 34529 | `TGetTargetAsActor` | — | 0x5D26E0 (.text) | `40 53 48 83 ec 20 48 8b 01 48 8b d9` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:248 | addTarget | 34526 | `TAddTarget` | HookAddTarget (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:262) | 0x5D1DA0 (.text) | `40 55 53 56 57 41 56 48 8b ec 48 81` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:249 | checkAddEffectTargetData | 34525 | `TCheckAddEffectTargetData` | HookCheckAddEffectTargetData (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:263) | 0x5D1C10 (.text) | `48 89 5c 24 20 57 48 83 ec 40 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:250 | findTargets | 34410 | `TFindTargets` | HookFindTargets (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:264) | 0x5CACA0 (.text) | `48 8b c4 4c 89 48 20 4c 89 40 18 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:251 | adjustForPerks | 34053 | `TAdjustForPerks` | HookAdjustForPerks (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:265) | 0x5BAED0 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:252 | hasPerk | 21622 | `THasPerk` | HookHasPerk (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:266) | 0x3394E0 (.text) | `40 57 48 83 ec 20 48 8b c1 49 8b f9` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Magic/MagicTarget.cpp:253 | getPerkRank | 37698 | `TGetPerkRank` | — | 0x69F920 (.text) | `48 8b 81 f8 00 00 00 48 85 c0 74 0e` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/ActorState.cpp:6 | setWeaponState | 38979 | `TSetWeaponState` | — | 0x6E13C0 (.text) | `44 8b 49 0c b8 01 00 00 00 45 8b c1` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSFixedString.cpp:14 | s_constructor | 69161 | `TConstructor` | — | 0xEB0F90 (.text) | `40 53 48 83 ec 20 48 c7 01 00 00 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSFixedString.cpp:28 | s_set | 69165 | `TSet` | — | 0xEB1120 (.text) | `40 53 48 83 ec 20 48 8b 01 45 33 d2` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSFixedString.cpp:37 | s_release | 69192 | `TRelease` | — | 0xEB2360 (.text) | `48 89 4c 24 08 55 56 57 41 54 41 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSScript.cpp:7 | s_getHandle | 104247 | `TGetHandle` | — | 0x148E250 (.text) | `48 89 5c 24 08 57 48 83 ec 20 48 8b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSScript.cpp:24 | s_reset | 104296 | `TReset` | — | 0x1491A00 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSScript.cpp:102 | s_setSize | 53915 | `TSetSize` | — | 0x9D5630 (.text) | `41 56 48 83 ec 40 48 c7 44 24 30 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSScript.cpp:108 | s_policy | 414391 | `BSScript::IObjectHandlePolicy*` | — | 0x33D3750 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/BSScript.cpp:195 | s_call | 104651 | `TCall` | — | 0x14A9C10 (.text) | `4c 89 44 24 18 55 56 57 41 54 41 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/GameVM.cpp:7 | s_instance | 400475 | `SkyrimVM*` | — | 0x21A36E0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/GarbageCollector.cpp:7 | s_singleton | 400329 | `GarbageCollector*` | — | 0x219E5D0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/GarbageCollector.cpp:15 | s_add | 36460 | `TAdd` | — | 0x64DF30 (.text) | `40 56 57 41 56 48 83 ec 40 48 c7 44` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Misc/WeatherManager.cpp:7 | s_instance | 403759 | `WeatherManager*` | — | 0x3242650 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/NetImmerse/NiCamera.cpp:10 | s_w2s | 70639 | `TW2S` | — | 0xEF0FB0 (.text) | `48 83 ec 18 f3 0f 10 62 04 f3 0f 10` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/NetImmerse/NiCamera.cpp:23 | s_w2s | 70640 | `TWorldPtToScreenPt3` | — | 0xEF1180 (.text) | `48 83 ec 18 f3 41 0f 10 60 04 f3 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:46 | s_character | 401069 | `PlayerCharacter*` | — | 0x31DF300 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:61 | bGodMode | 404238 | `bool` | — | 0x3244C86 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:270 | s_pickUpObject | 40533 | `TPickUpObject` | HookPickUpObject (Code/client/Games/Skyrim/PlayerCharacter.cpp:284) | 0x74C560 (.text) | `48 8b c4 44 88 48 20 44 89 40 18 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:271 | s_setBeastForm | 55497 | `TSetBeastForm` | HookSetBeastForm (Code/client/Games/Skyrim/PlayerCharacter.cpp:285) | 0xA25610 (.text) | `40 53 48 83 ec 20 48 8b 0d 5b a7 7b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:272 | s_addSkillExperience | 40488 | `TAddSkillExperience` | HookAddSkillExperience (Code/client/Games/Skyrim/PlayerCharacter.cpp:286) | 0x7499E0 (.text) | `48 83 ec 48 0f 57 c0 0f 2f d0 76 1e` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:273 | s_calculateExperience | 27244 | `TCalculateExperience` | HookCalculateExperience (Code/client/Games/Skyrim/PlayerCharacter.cpp:287) | 0x4454E0 (.text) | `81 f9 a3 00 00 00 77 52 48 8b 05 d9` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:274 | s_setWaypoint | 40535 | `TSetWaypoint` | HookSetWaypoint (Code/client/Games/Skyrim/PlayerCharacter.cpp:288) | 0x74CC30 (.text) | `40 55 56 57 41 56 41 57 48 83 ec 30` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/PlayerCharacter.cpp:275 | s_removeWaypoint | 40536 | `TRemoveWaypoint` | HookRemoveWaypoint (Code/client/Games/Skyrim/PlayerCharacter.cpp:289) | 0x74CD90 (.text) | `48 89 5c 24 08 57 48 83 ec 20 8b 81` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Projectiles/Projectile.cpp:125 | s_launch | 44108 | `TLaunch` | HookLaunch (Code/client/Games/Skyrim/Projectiles/Projectile.cpp:129) | 0x7F9300 (.text) | `48 89 4c 24 08 55 53 56 57 41 54 41` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:13 | skyGet | 13878 | `SkyGet` | — | 0x1C7D00 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:33 | releaseWeatherOverride | 26244 | `TReleaseWeatherOverride` | — | 0x4155F0 (.text) | `48 83 79 60 00 74 12 81 89 dc 01 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:41 | resetWeather | 26242 | `TResetWeather` | — | 0x4154C0 (.text) | `40 53 48 83 ec 20 83 a1 dc 01 00 00` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:91 | setWeather | 26241 | `TSetWeather` | HookSetWeather (Code/client/Games/Skyrim/Sky/Sky.cpp:99) | 0x415440 (.text) | `48 83 79 48 00 74 63 45 33 d2 45 84` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:92 | forceWeather | 26243 | `TForceWeather` | HookForceWeather (Code/client/Games/Skyrim/Sky/Sky.cpp:100) | 0x415540 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/Sky/Sky.cpp:93 | updateWeather | 26231 | `TUpdateWeather` | HookUpdateWeather (Code/client/Games/Skyrim/Sky/Sky.cpp:101) | 0x412810 (.text) | `48 8b c4 53 48 83 ec 50 48 8b d9 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:152 | s_getRefrByHandle | 17201 | `TGetRefrByHandle` | — | 0x2676C0 (.text) | `48 89 5c 24 10 48 89 6c 24 18 56 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:165 | s_getHandle | 19846 | `TGetHandle` | — | 0x2F60C0 (.text) | `40 53 48 83 ec 20 48 8b da 48 85 c9` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:175 | s_nullHandle | 400312 | `uint32_t` | — | 0x219E55C (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:190 | s_SetLeveledCreature | 20231 | `TSetLeveledCreature` | — | 0x3016E0 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:406 | s_internalMoveTo | 56626 | `TInternalMoveTo` | — | 0xA5D370 (.text) | `48 89 54 24 10 55 56 57 41 54 41 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:420 | s_payGoldToContainer | 37511 | `TPayGoldToContainer` | — | 0x68A930 (.text) | `48 89 5c 24 08 48 89 74 24 10 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:427 | realGetLock | 20223 | `TGetLock` | — | 0x301360 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:435 | realCreateLock | 20221 | `TCreateLock` | — | 0x301160 (.text) | `40 57 48 83 ec 20 48 8d 79 70 48 8b` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:464 | s_getContainerChangs | 16040 | `TGetContainterChanges` | — | 0x22B2E0 (.text) | `40 55 56 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:484 | s_getContainer | 19702 | `TGetContainer` | — | 0x2E8660 (.text) | `48 8b 41 40 48 85 c0 74 1a 0f b6 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:959 | updateItemList | 52849 | `TUpdateItemList` | — | 0x98DEA0 (.text) | `40 56 57 41 56 48 83 ec 30 48 c7 44` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:974 | s_enable | 19800 | `TEnableImpl` | — | 0x2F2840 (.text) | `40 53 55 56 57 41 54 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1168 | s_lockChange | 19512 | `TLockChange` | HookLockChange (Code/client/Games/Skyrim/TESObjectREFR.cpp:1190) | 0x2DF840 (.text) | `40 57 48 83 ec 40 48 c7 44 24 38 fe` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1170 | s_rotateX | 19787 | `TRotate` | HookRotateX (Code/client/Games/Skyrim/TESObjectREFR.cpp:1192) | 0x2F0D20 (.text) | `40 53 48 83 ec 30 0f 29 74 24 20 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1171 | s_rotateY | 19788 | `TRotate` | HookRotateY (Code/client/Games/Skyrim/TESObjectREFR.cpp:1193) | 0x2F0DA0 (.text) | `40 53 48 83 ec 30 0f 29 74 24 20 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1172 | s_rotateZ | 19789 | `TRotate` | HookRotateZ (Code/client/Games/Skyrim/TESObjectREFR.cpp:1194) | 0x2F0E20 (.text) | `40 53 48 83 ec 30 0f 29 74 24 20 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1173 | s_activate | 19796 | `TActivate` | HookActivate (Code/client/Games/Skyrim/TESObjectREFR.cpp:1195) | 0x2F11B0 (.text) | `48 8b c4 4c 89 48 20 44 88 40 18 55` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1174 | s_addInventoryItem | 19708 | `TAddInventoryItem` | HookAddInventoryItem (Code/client/Games/Skyrim/TESObjectREFR.cpp:1196) | 0x2E8940 (.text) | `40 55 56 57 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1175 | s_removeInventoryItem | 19689 | `TRemoveInventoryItem` | HookRemoveInventoryItem (Code/client/Games/Skyrim/TESObjectREFR.cpp:1197) | 0x2E7CC0 (.text) | `48 89 5c 24 18 55 56 57 48 83 ec 50` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1176 | s_playAnimationAndWait | 56206 | `TPlayAnimationAndWait` | HookPlayAnimationAndWait (Code/client/Games/Skyrim/TESObjectREFR.cpp:1198) | 0xA473F0 (.text) | `4c 8b dc 56 57 41 54 41 56 41 57 48` | NÃO VERIFICADO |
| Code/client/Games/Skyrim/TESObjectREFR.cpp:1177 | s_playAnimation | 56205 | `TPlayAnimation` | HookPlayAnimation (Code/client/Games/Skyrim/TESObjectREFR.cpp:1199) | 0xA47370 (.text) | `40 53 48 83 ec 40 48 c7 44 24 30 fe` | NÃO VERIFICADO |
| Code/client/Games/TES.cpp:7 | tes | 400441 | `TES*` | — | 0x21A05A0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/TES.cpp:14 | processLists | 400315 | `ProcessLists*` | — | 0x219E570 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/TimeManager.cpp:6 | s_instance | 400447 | `TimeData*` | — | 0x21A05D0 (.data) | `` | NÃO VERIFICADO |
| Code/client/Games/TimeManager.cpp:25 | s_SimulateTime | 36291 | `TSimulateTime` | HookSimulateTime (Code/client/Games/TimeManager.cpp:27) | 0x645D60 (.text) | `40 53 48 81 ec 80 00 00 00 48 8b 41` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:36 | getLocationEncounterZone | 20203 | `TGetLocationEncounterZone` | — | 0x300B20 (.text) | `48 83 ec 28 48 8b 41 60 48 85 c0 74` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:44 | isValidTarget | 47196 | `TIsValidTarget` | — | 0x8629A0 (.text) | `48 89 5c 24 08 48 89 6c 24 10 48 89` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:51 | getDetectionState | 37757 | `TGetDetectionState` | — | 0x6A22D0 (.text) | `48 83 ec 28 48 8b 89 f8 00 00 00 48` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:57 | s_value | 382393 | `float` | — | 0x20B9D90 (.data) | `00 00 00 40 00 00 7a 44 00 00 7a 44` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:63 | s_value | 382400 | `float` | — | 0x20B9DAC (.data) | `00 00 00 40 00 00 00 45 00 00 fa 44` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:70 | actorHasEquippedRangedWeapon_m | 47303 | `TActorHasEquippedRangedWeapon_m` | — | 0x868DF0 (.text) | `48 89 5c 24 08 57 48 83 ec 20 48 8b` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:77 | refrGetWorldLocation | 19784 | `TRefrGetWorldLocation` | — | 0x2F0B70 (.text) | `48 89 5c 24 08 57 48 83 ec 20 48 8b` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:84 | getModifiedDistance | 18518 | `TGetModifiedDistance` | — | 0x2A0F40 (.text) | `48 8b 42 10 48 39 41 10 74 09 f3 0f` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:90 | s_value | 405282 | `float` | — | 0x3254BA8 (.data) | `` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:97 | checkMovement | 33261 | `TCheckMovement` | — | 0x563180 (.text) | `48 83 ec 28 48 8b 89 98 00 00 00 48` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:104 | func | 47307 | `TFunc` | — | 0x868F80 (.text) | `40 53 48 83 ec 20 48 8b da e8 32 bb` | NÃO VERIFICADO |
| Code/client/Services/Debug/Views/CombatView.cpp:111 | func | 37577 | `TFunc` | — | 0x691AA0 (.text) | `40 53 48 83 ec 20 48 8b d9 48 8b 89` | NÃO VERIFICADO |
| Code/client/SkyrimVM64.cpp:42 | cMainLoop | 36564 | `TMainLoop` | HookMainLoop (Code/client/SkyrimVM64.cpp:51) | 0x658870 (.text) | `48 8b c4 55 41 54 41 55 41 56 41 57` | NÃO VERIFICADO |
| Code/client/SkyrimVM64.cpp:43 | cVMUpdate | 53926 | `TVMUpdate` | HookVMUpdate (Code/client/SkyrimVM64.cpp:50) | 0x9D7450 (.text) | `48 8b c4 55 53 56 57 41 54 41 55 41` | NÃO VERIFICADO |
| Code/client/SkyrimVM64.cpp:44 | cVMDestructor | 40412 | `TVMDestructor` | HookVMDestructor (Code/client/SkyrimVM64.cpp:52) | 0x740690 (.text) | `40 57 41 54 41 55 41 56 41 57 48 83` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:25 | GetObjectByName | 76207 | `TGetObjectByName` | — | 0xFDDAC0 (.text) | `48 89 5c 24 10 48 89 74 24 18 57 48` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:61 | NiMaskedShaderRTTI | 414675 | `NiRTTI` | — | 0x33D49D8 (.data) | `` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:62 | CreateTexture | 70717 | `TCreateTexture` | — | 0xEF3B40 (.text) | `40 57 48 83 ec 30 48 c7 44 24 20 fe` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:63 | CreateResourceView | 77299 | `TCreateResourceView` | — | 0x100D990 (.text) | `48 8b c4 55 57 41 56 48 8b ec 48 81` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:64 | CreateTints | 27040 | `TCreateTints` | — | 0x43C530 (.text) | `40 53 55 56 57 41 54 41 55 41 56 41` | NÃO VERIFICADO |
| Code/client/Systems/FaceGenSystem.cpp:65 | s_textureHolder | 411393 | `TextureHolder` | — | 0x3331F40 (.data) | `` | NÃO VERIFICADO |
| Code/client/TiltedOnlineApp.cpp:93 | winMain | 36544 | `void` | — | 0x651300 (.text) | `48 81 ec 88 00 00 00 48 89 0d 3a f2` | NÃO VERIFICADO |
| Code/client/TiltedOnlineApp.cpp:134 | bAlwaysActive | 380768 | `uint32_t` | — | 0x20B58C0 (.data) | `00 00 00 00 00 00 00 00 38 05 91 41` | NÃO VERIFICADO |
| Code/client/Utils.cpp:131 | s_showHudMessage | 52933 | `TShowHudMessage` | — | 0x991A30 (.text) | `40 57 41 54 41 55 41 56 41 57 48 83` | NÃO VERIFICADO |

## IDs referenciados por mais de um nome

- 68115: s_formAllocate (Code/client/Games/Memory.cpp:72), s_formAllocate (Code/client/Games/Memory.cpp:136)
- 37698: getPerkRank (Code/client/Games/Skyrim/Actor.cpp:423), getPerkRank (Code/client/Games/Skyrim/Magic/MagicTarget.cpp:253)
- 37577: isFleeing (Code/client/Games/Skyrim/Actor.cpp:1351), func (Code/client/Services/Debug/Views/CombatView.cpp:111)
- 38903: s_unequipFunc (Code/client/Games/Skyrim/EquipManager.cpp:122), s_unequipFunc (Code/client/Games/Skyrim/EquipManager.cpp:142)

## Hooks sem ligação direta à Address Library

- RealFormAllocate → HookFormAllocate (Code/client/Games/Memory.cpp:100)
