# Relatório de Validação e Patches — `STAB-003` e `STAB-004` (Client)

- **Branch / Baseline:** `everbound-dev` (`v1.8.4`, `54b3a858`), alvo Skyrim SE `1.7.104`
- **Data:** 2026-11-28
- **Escopo:** Validação estática em código dos achados `A-01` (`STAB-003`) e `A-02`..`A-08` (`STAB-004`) de `docs-everbound/ARQUITETURA-AUDITORIA.md`, sem editar `Code/` ou `Libraries/`, sem rodar `xmake`/build e sem operações git de escrita.
- **Patches entregues (verificados com `git apply --check` = exit `0`):**
  - `docs-everbound/patches/STAB-003-hook-character-destructor.patch`
  - `docs-everbound/patches/STAB-004-events-and-nullchecks.patch`

---

## Resumo Executivo

Todos os 8 achados (`A-01`..`A-08`) foram **CONFIRMADOS** na leitura direta do código-fonte atual:
- **A-01 (`STAB-003`)**: `HookCharacterDestructor` (`Actor.cpp:460-474`) e `RealCharacterDestructor` (`Actor.cpp:140`) existem e `s_characterDtor` (`37175`) é resolvido em `Actor.cpp:1296`, mas `RealCharacterDestructor` nunca é atribuído nem conectado com `TP_HOOK` em `s_actorHooks` (`Actor.cpp:1314-1356`). Enquanto isso, `HookFormAllocate` (`Memory.cpp:54`) faz placement-new de `ActorExtension` (que contém `ActionEvent LatestAnimation` com `TiltedPhoques::String`s).
- **A-02 e A-03 (`STAB-004`)**: `ActivateEvent` (`ActivateEvent.h:24-26`) e `SpellCastEvent` (`SpellCastEvent.h:17`) armazenam ponteiros crus (`TESObjectREFR*`, `Actor*`, `TESBoundObject*`, `ActorMagicCaster*`) e são enfileirados via `World::Get().GetRunner().Trigger(...)` para execução na main thread no frame seguinte (`World.cpp:74`).
- **A-04..A-08 (`STAB-004`)**: Faltam checagens de nulidade / `view.end()` em `CharacterService::OnBeastFormChange`, `InventoryService::RunWeaponStateUpdates`, `CharacterService::OnActorAdded`, `MagicService::OnNotifySpellCast`, `MagicService::OnNotifyInterruptCast` e `ObjectService::OnLockChange`.

### O que NÃO pôde ser confirmado (limites desta tarefa)
1. **Compilação e testes unitários/in-game:** não executados (proibido rodar `xmake`/build nesta tarefa).
2. **Semântica binária exata do ID `37175` em Skyrim SE `1.7.104` (A-01):** sem execução em jogo ou inspeção de IDB/disassembly da `1.7.104`, não foi confirmado em runtime se `37175` cobre todos os caminhos de destruição de `ExActor`/`ExPlayerCharacter` nem se há interação com `EngineFixes` ou destrutores alternativos.
3. **Reprodução em runtime (A-01..A-08):** nenhum crash ou leak foi reproduzido em jogo nesta etapa; a severidade real em campo depende de reprodução controlada no TestLab/smoke de 2 clientes.

---

## Validação Detalhada por Achado

### `STAB-003` — `A-01`: `HookCharacterDestructor` / `ActorExtension` nunca conectado
- **Status:** **CONFIRMADO**
- **Localização:**
  - `Code/client/Games/Memory.cpp:45-55` (`HookFormAllocate` faz `new (pExtension) ActorExtension;` para `ExActor` e `ExPlayerCharacter`)
  - `Code/client/Games/ActorExtension.h:28` (`ActionEvent LatestAnimation{}` com `TiltedPhoques::String`s)
  - `Code/client/Games/Skyrim/Actor.cpp:140` (`TCharacterDestructor* RealCharacterDestructor;`)
  - `Code/client/Games/Skyrim/Actor.cpp:460-474` (`HookCharacterDestructor` chama `pExtension->~ActorExtension()` e depois `RealCharacterDestructor`)
  - `Code/client/Games/Skyrim/Actor.cpp:1296, 1318-1320, 1339-1341` (`s_characterDtor` resolvido com ID `37175`, mas ausente na atribuição de `Real*` e nos `TP_HOOK`s)
- **Risco real:** Vazamento de memória de `ActorExtension::LatestAnimation` (strings/vetores alocados dinamicamente) a cada ator destruído e violação de lifetime (destrutor não executado antes da liberação de memória).
- **Patch proposto (`STAB-003-hook-character-destructor.patch`):**
  - Atribui `RealCharacterDestructor = s_characterDtor.Get();` e adiciona `TP_HOOK(&RealCharacterDestructor, HookCharacterDestructor);` em `s_actorHooks`.
  - **Nota de ABI/Hook:** `HookCharacterDestructor` já chama `apThis->GetExtension()` **antes** de `RealCharacterDestructor`, preservando vtable/campos do `Actor` durante a detecção de `AsExActor()`/`AsExPlayerCharacter()` (`Actor.cpp:266-279`). Exige validação in-game em `1.7.104` (transições repetidas de célula / despawn de NPCs).

---

### `STAB-004` — `A-02`: Ponteiros crus em `ActivateEvent` entre frames
- **Status:** **CONFIRMADO**
- **Localização:**
  - `Code/client/Events/ActivateEvent.h:12-26` (`TESObjectREFR* pObject`, `Actor* pActivator`, `TESBoundObject* pObjectToGet`)
  - `Code/client/Games/Skyrim/TESObjectREFR.cpp:1043-1045` (`HookActivate` chama `World::Get().GetRunner().Trigger(ActivateEvent(...))`)
  - `Code/client/Services/Generic/ObjectService.cpp:251-289` (`OnActivate` desreferencia `acEvent.pObject` e `acEvent.pActivator`)
- **Risco real:** Use-After-Free (UAF) se o objeto ativado ou o ator ativador for descarregado/deletado entre o hook (`HookActivate`) e o drain da fila do `RunnerService` na main thread (`World::Update()`).
- **Patch proposto (`STAB-004-events-and-nullchecks.patch`):**
  - Substitui os 3 ponteiros crus por `ObjectFormId`, `ActivatorFormId` e `ObjectToGetFormId` (`uint32_t`) em `ActivateEvent`.
  - Atualiza o único caller (`TESObjectREFR.cpp:1044`) e resolve via `TESForm::GetById(...)` + `Cast<...>` com guarda `if (!pObject || !pActivator) return;` em `ObjectService::OnActivate`.

### `STAB-004` — `A-03`: Ponteiro cru `ActorMagicCaster*` em `SpellCastEvent` entre frames
- **Status:** **CONFIRMADO**
- **Localização:**
  - `Code/client/Events/SpellCastEvent.h:10-17` (`ActorMagicCaster* pCaster`)
  - `Code/client/Games/Skyrim/Magic/ActorMagicCaster.cpp:43-44` (`HookSpellCast` chama `World::Get().GetRunner().Trigger(SpellCastEvent(apThis, ...))`, já após validar `apThis->pCasterActor` na linha 22)
  - `Code/client/Services/Generic/MagicService.cpp:65, 92, 105-106` (`OnSpellCastEvent` desreferencia `acEvent.pCaster->pCasterActor`, `GetCastingSource()`, `GetIsDualCasting()`)
- **Risco real:** UAF se o `ActorMagicCaster` ou seu `Actor` for destruído antes do `RunnerService::OnUpdate` na main thread.
- **Patch proposto (`STAB-004-events-and-nullchecks.patch`):**
  - Substitui `ActorMagicCaster* pCaster` por `CasterActorFormId` (`uint32_t`), `CastingSource` (`uint32_t`) e `IsDualCasting` (`bool`) capturados por valor no hook (`ActorMagicCaster.cpp:44`).
  - Em `MagicService::OnSpellCastEvent`, resolve `Actor* pCasterActor = Cast<Actor>(TESForm::GetById(acEvent.CasterActorFormId))` e valida `if (!pCasterActor || !pCasterActor->GetNiNode()) return;`.

### `STAB-004` — `A-04`: Desreferência de `view.end()` em `CharacterService::OnBeastFormChange`
- **Status:** **CONFIRMADO**
- **Localização:** `Code/client/Services/Generic/CharacterService.cpp:921-925`
- **Risco real:** UB / crash se `0x14` não possuir `FormIdComponent` no momento do evento (`*it` sem checar `it == view.end()`).
- **Patch proposto:** Adiciona `if (it == view.end()) { spdlog::warn(...); return; }` antes de `Utils::GetServerId(*it)`.

### `STAB-004` — `A-05`: Null pointer dereference em `InventoryService::RunWeaponStateUpdates`
- **Status:** **CONFIRMADO**
- **Localização:** `Code/client/Services/Generic/InventoryService.cpp:309-312`
- **Risco real:** Crash em `pActor->actorState.IsWeaponDrawn()` se `TESForm::GetById(formIdComponent.Id)` retornar `nullptr` ou form não-`Actor`.
- **Patch proposto:** Adiciona `if (!pActor) continue;`.

### `STAB-004` — `A-06`: Null pointer dereference e sombreamento em `CharacterService::OnActorAdded`
- **Status:** **CONFIRMADO**
- **Localização:** `Code/client/Services/Generic/CharacterService.cpp:232-255`
- **Risco real:** Crash em `pActor->GetExtension()` se `TESForm::GetById(acEvent.FormId)` retornar `nullptr` (ou se `GetExtension()` retornar `nullptr`). Também há variável `Actor* pActor` sombreada na linha 252.
- **Patch proposto:** Checa `if (!pActor)` no início de `OnActorAdded`, remove o sombreamento na linha 252 e guarda `pActor->GetExtension()` contra `nullptr`.

### `STAB-004` — `A-07`: Null pointer dereference em `MagicService::OnNotifySpellCast` e `OnNotifyInterruptCast`
- **Status:** **CONFIRMADO**
- **Localização:** `Code/client/Services/Generic/MagicService.cpp:149-154` e `284-286`
- **Risco real:** Crash se `pActor` for `nullptr` após `Cast<Actor>(TESForm::GetById(...))`, ou se `pActor->casters[CS::LEFT_HAND]` for `nullptr` em `OnNotifySpellCast`.
- **Patch proposto:** Adiciona `if (!pActor)` em ambas as funções e `if (pActor->casters[CS::LEFT_HAND])` antes de `SetDualCasting`.

### `STAB-004` — `A-08`: Null pointer dereference em `ObjectService::OnLockChange`
- **Status:** **CONFIRMADO**
- **Localização:** `Code/client/Services/Generic/ObjectService.cpp:355-357`
- **Risco real:** Crash em `pObject->GetParentCellEx()` se o objeto for descarregado entre o enfileiramento de `LockChangeEvent` e o processamento na main thread.
- **Patch proposto:** Adiciona `if (!pObject) return;`.
