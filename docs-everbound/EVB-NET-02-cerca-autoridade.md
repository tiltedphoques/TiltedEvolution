# EVB-NET-02 — Cerca de Autoridade no Servidor Dedicado (Offline / Loopback)

## Escopo e Artefatos

Validação offline em loopback (`127.0.0.1`) das cercas de autoridade e deduplicação já existentes em [CharacterService.cpp](file:///D:/projetos/skyrimeverbound/Code/server/Services/CharacterService.cpp), sem alterar código do servidor:

- Cliente headless estendido: [main.cpp](file:///D:/projetos/skyrimeverbound/testlab/headless/main.cpp) (`everbound_headless.exe`)
  - `--mode stale-ownership`: autentica, envia `AssignCharacterRequest` (NPC `0:12345`), recebe `AssignCharacterResponse` com `ServerId` e `OwnershipEpoch`, e envia dois `RequestOwnershipTransfer`:
    1. `ServerId=0xDEADBEEF` (inexistente) com epoch atual.
    2. `ServerId` real com `OwnershipEpoch = actual + 99` (obsoleto/errado).
    Verifica que nenhum `NotifyOwnershipTransfer` é recebido e fecha limpo.
  - `--mode dup-assign-npc`: envia dois `AssignCharacterRequest` idênticos para o mesmo NPC (`0:22345`, cookies `101` e `102`) e valida que ambos retornam `AssignCharacterResponse` com o mesmo `ServerId`.
  - `--mode dup-assign-player`: envia dois `AssignCharacterRequest` idênticos para o personagem do jogador (`0:14`, cookies `201` e `202`) e valida que apenas 1 `AssignCharacterResponse` é emitido.
- Suíte pytest (`@pytest.mark.server`): [test_authority_fence.py](file:///D:/projetos/skyrimeverbound/testlab/tests/test_authority_fence.py)

> Nota de protocolo: `CharacterSpawnRequest` ([CharacterSpawnRequest.h](file:///D:/projetos/skyrimeverbound/Code/encoding/Messages/CharacterSpawnRequest.h)) é uma `ServerMessage` (servidor → cliente), não uma `ClientMessage`. Portanto, a não-duplicação de entidade é provada pelo replay de `AssignCharacterRequest` (NPC e jogador) e pela contagem única de criação no log do servidor.

## Resultados Reais Obtidos

### Build do cliente headless e restauração do root

1. `xmake f -P testlab/headless -c -y --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44 && xmake -P testlab/headless -y`: **OK** (`5.125s`), binário copiado para `testlab/headless/build/windows/x64/releasedbg/everbound_headless.exe`.
2. Root restaurado com `xmake f -P . -y --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44`: **OK**.

### Suíte pytest (`testlab/.venv/Scripts/python.exe -m pytest testlab/tests -q`)

Resultado real: **`47 passed, 2 skipped in 94.52s (0:01:34)`** (`exit code 0`).

| Cenário (`test_authority_fence.py`) | Status | Evidência Real Observada |
| --- | --- | --- |
| `test_ownership_transfer_rejects_missing_server_id_and_stale_epoch` | **PASS** | Cliente saiu com `0`; servidor permaneceu vivo e aceitou cliente `valid` em seguida; log `STServerOut.log` registrou `"Ignored ownership release from player ... for missing actor DEADBEEF"` e `"Ignored ownership release from player ... for actor ...; current owner is ... and requested epoch ... does not match ..."`. |
| `test_duplicate_assign_character_does_not_duplicate_npc_entity` | **PASS** | Cliente saiu com `0` recebendo exatamente 2 `AssignCharacterResponse` com o mesmo `ServerId`; log registrou `"FormId: 0:22345 is already managed"` e apenas 1 criação (`"FormId: 0:22345 - NpcId: 0:6789 assigned to"`); servidor permaneceu vivo e aceitou cliente `valid` em seguida. |
| `test_duplicate_assign_player_does_not_duplicate_player_entity` | **PASS** | Cliente saiu com `0` recebendo exatamente 1 `AssignCharacterResponse`; log registrou `"Player ... sent duplicate player AssignCharacterRequest"` e apenas 1 criação (`"FormId: 0:14 - NpcId: 0:0 assigned to"`); servidor permaneceu vivo e aceitou cliente `valid` em seguida. |
| Transferência de posse real entre 2 clientes in-game com troca de célula / Havok | **BLOCKED** | Exige jogo em execução (fora do escopo offline/headless). |

## Conclusão

Nenhum bug real foi encontrado no servidor nos caminhos testados de `CharacterService.cpp`: a cerca de `OwnershipEpoch`, a rejeição de `ServerId` inexistente e a deduplicação de `AssignCharacterRequest` (NPC e jogador) funcionaram conforme esperado em loopback.
