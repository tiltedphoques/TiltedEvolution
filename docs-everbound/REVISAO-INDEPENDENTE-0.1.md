# Revisão Independente — `D:\tmp\everbound-qa\applied-so-far.diff` (v0.1)

- **Branch / Base:** `everbound-dev` (`v1.8.4`)
- **Artefato revisado:** `D:\tmp\everbound-qa\applied-so-far.diff` (2.434 linhas; `.github/workflows/windows.yml`, `Code/client/**`, `Code/components/**`, `Code/encoding/**`, `Code/server/**`, `Code/server_runner/**`)
- **Data:** 2026-11-28
- **Escopo:** Revisão estática independente. Não foram executados `xmake`/build, compilação Linux nem testes in-game nesta tarefa.
- **Patch corretivo gerado (sem remoções espúrias; `git apply --check` = exit `0`):**
  - `docs-everbound/patches/REVISAO-FIX-01-actorvalue-cmath.patch`

---

## Resumo Executivo

Os patches aplicados em `applied-so-far.diff` estão em geral limpos e bem contidos (sem `DecRef` pulado por `break`/`return`, `CrashHandler.cpp` sólido com `CREATE_NEW` e `std::unique_lock`, `OwnerView` e `PartyService` consistentes). Foram encontrados **2 achados BLOQUEANTES** (1 erro potencial de compilação cross-platform em Linux/GCC por header ausente e 1 risco de regressão funcional em anúncio público TLS sem CA store), **4 achados IMPORTANTES** e **4 NITs**.

### O que NÃO pôde ser confirmado
1. Compilação em **Linux (GCC/Clang)** e em **debug/release** (apenas MSVC `14.44` Windows foi reportado em `docs/PROGRESS.md`).
2. Comportamento em jogo (`Skyrim SE 1.7.104`) dos hooks alterados — em especial `PlayerControls.cpp:351` (ID `42338`, `#939`), `Actor.cpp`, `EquipManager.cpp`, `MagicTarget.cpp`, `EnchantmentItem.cpp`, `Projectile.cpp` e `TESObjectREFR.cpp`.
3. Execução real da CI no GitHub (`.github/workflows/windows.yml`).
4. Anúncio HTTPS real ao master server (`ServerListService::PostAnnouncement`) com `enable_server_certificate_verification(true)`.

---

## Achados BLOQUEANTES

### [B-01] Falta `#include <cmath>` para `std::isfinite` em `Code/server/Services/ActorValueService.cpp`
- **Localização:** `Code/server/Services/ActorValueService.cpp:1-13, 80` (e `Code/server/Pch.h:1-55`)
- **Evidência:** O diff adiciona `if (!std::isfinite(message.DeltaHealth)) return;` (`applied-so-far.diff:1918`), mas nem `ActorValueService.cpp` (`lines 1-13`) nem `Code/server/Pch.h` incluem `<cmath>`.
- **Risco:** Compilou no Windows porque `<entt/entt.hpp>` ou `<glm/glm.hpp>` puxam `<cmath>` transitivamente na STL da MSVC, mas **pode falhar a compilação no servidor Linux (`libstdc++` / GCC ou Clang)** ou com alteração de PCH/headers.
- **Correção:** Adicionar `#include <cmath>` em `Code/server/Services/ActorValueService.cpp`.
- **Patch:** `docs-everbound/patches/REVISAO-FIX-01-actorvalue-cmath.patch` (`git apply --check` = exit `0`).

### [B-02] `enable_server_certificate_verification(true)` sem CA bundle/store configurado em `ServerListService`
- **Localização:** `Code/server/Services/ServerListService.cpp:95-96` (`applied-so-far.diff:2348-2349`)
- **Evidência:** O diff troca `client.enable_server_certificate_verification(false)` por `true` usando `cpp-httplib` + `openssl 1.1.1-w` (`xmake.lua:68`), sem configurar `set_ca_cert_path` nem `set_ca_cert_store`.
- **Risco:** Como o OpenSSL `1.1.1-w` é compilado via `xmake-repo` (sem integração automática com o Windows Certificate Store e potencialmente com `OPENSSLDIR` apontando para diretório inexistente no Windows/distros), todas as chamadas `POST /announce` para `kMasterServerEndpoint` quando `bAnnounceServer=true` podem falhar com erro de verificação TLS (regressão silenciosa para listagem de servidores públicos; não testado em TestLab).
- **Ação recomendada:** Testar um anúncio real contra `kMasterServerEndpoint` antes de manter `true`, ou carregar CA certs explicitamente / manter `false` com `TODO` até configurar CA store.

---

## Achados IMPORTANTES

### [I-01] `MagicTarget::HookAddTarget`: falta null-check de `pCasterExtension` no ramo `IsLocalPlayer()`
- **Localização:** `Code/client/Games/Skyrim/Magic/MagicTarget.cpp:152-153` (comparado com `132-133` em `applied-so-far.diff:774-777`)
- **Evidência:** No ramo `IsRemotePlayer()`, o patch corrigiu para `if (!pCasterExtension || !pCasterExtension->IsLocalPlayer())`, mas no ramo `IsLocalPlayer()` logo abaixo (linha 153) permaneceu `ActorExtension* pCasterExtension = arData.pCaster->GetExtension(); if (pCasterExtension->IsRemotePlayer())`.
- **Risco:** Null pointer dereference caso `arData.pCaster` não seja `ExActor`/`ExPlayerCharacter` (`GetExtension() == nullptr`).
- **Correção:** `if (pCasterExtension && pCasterExtension->IsRemotePlayer())`.

### [I-02] `Server`: `OnHealthChangeBroadcast` e `OnAddTargetRequest` ainda aceitam remetente fora de range
- **Localização:**
  - `Code/server/Services/ActorValueService.cpp:77-99` (`applied-so-far.diff:1914-1947`)
  - `Code/server/Services/MagicService.cpp:75-88` (`applied-so-far.diff:2104-2122`)
- **Evidência:** `OnHealthChangeBroadcast` valida `std::isfinite` e existência em `ActorValuesComponent, OwnerComponent`, mas não verifica se `acMessage.pPlayer` está em range da célula de `cEntity` (ou é dono). Em `OnAddTargetRequest`, se o jogador for dono de `CasterId`, ele ainda pode enviar qualquer `TargetId` de outra célula e disparar `SendToPlayersInRange` ao redor do alvo.
- **Risco:** Spoofing remoto de dano/efeitos mágicos entre células distintas por cliente malicioso.

### [I-03] `Code/encoding`: comparação `int` vs `uint32_t` após `ReadBoundedCount` (`-Wsign-compare`)
- **Localização:**
  - `Code/encoding/Messages/NotifyActorMaxValueChanges.cpp:25` (`applied-so-far.diff:1588`)
  - `Code/encoding/Messages/NotifyActorValueChanges.cpp:25` (`applied-so-far.diff:1607`)
  - `Code/encoding/Messages/RequestActorValueChanges.cpp:25` (`applied-so-far.diff:1691`)
  - `Code/encoding/Structs/ActorValues.cpp:37, 45` (`applied-so-far.diff:1729, 1738`)
- **Evidência:** `ReadBoundedCount(aReader)` retorna `uint32_t` (`ReadCount.h:15`), mas os loops usam `for (int i = 0; i < count; i++)`.
- **Risco:** Gera warnings `-Wsign-compare` em builds Linux (GCC/Clang) com `-Wall`. (Em runtime só envolveria overflow se um único pacote tivesse >256 MiB.)
- **Correção:** Usar `uint32_t i = 0` ou `decltype(count) i = 0` (como já feito em `RequestActorMaxValueChanges.cpp:25`).

### [I-04] `ServerListService::~ServerListService()`: `std::future` de `std::async` bloqueia até 30s no shutdown
- **Localização:** `Code/server/Services/ServerListService.h:45`, `ServerListService.cpp:32-40, 75-78` (`applied-so-far.diff:2333-2336`)
- **Evidência:** `m_announcement = std::async(std::launch::async, ...)` com timeout HTTP de `30000 ms`.
- **Risco:** Seguro contra UAF (elimina o risco da thread detached), porém se o servidor for encerrado durante um `/announce` travado na rede, o destrutor de `std::future` bloqueará o shutdown por até 30 segundos.

---

## Achados NIT (Baixo Risco / Higiene)

1. **`Code/client/Games/Skyrim/Forms/EnchantmentItem.cpp:53` (`applied-so-far.diff:645`):** `BGSCreatedObjectManager* objManager = BGSCreatedObjectManager::Get();` segue sem null-check antes de `TiltedPhoques::ThisCall`.
2. **`Code/client/CrashHandler.cpp:196` (`applied-so-far.diff:196`):** `spdlog::shutdown();` é chamado mesmo se o filtro externo retornar `EXCEPTION_CONTINUE_EXECUTION`, encerrando os loggers do cliente se a execução continuar.
3. **`Code/client/Games/Skyrim/Interface/UI.cpp:663-669` (`applied-so-far.diff:663-669`):** `new BSFixedString[std::size(kAllowList)]` sem `delete[]` (vazamento intencional de singleton estático para evitar destrutor após shutdown do alocador do jogo).
4. **`Code/encoding/Messages/ServerMessageFactory.cpp`:** Diferente de `ClientMessageFactory.cpp` (`STAB-A23`), `ServerMessageFactory::Extract` não foi atualizado no diff para checar o retorno de `aReader.ReadBits(...)` (menor risco pois o servidor é confiável, mas bom alinhar por simetria).
