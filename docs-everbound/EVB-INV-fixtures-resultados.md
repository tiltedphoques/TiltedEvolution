# EVB-INV — Resultados Reais das Fixtures de Caracterização de Inventário (Item 4)

## Escopo e Artefatos

Testes de caracterização offline em loopback (`127.0.0.1`) contra o servidor dedicado real usando as mensagens **atuais** (`AssignObjectsRequest` / `AssignObjectsResponse`, `AssignCharacterRequest` / `AssignCharacterResponse`, `RequestInventoryChanges`), sem alterar `Code/server` nem `Code/encoding`:

- Cliente headless estendido: [main.cpp](file:///D:/projetos/skyrimeverbound/testlab/headless/main.cpp)
  - `--mode inv-conservation`: registra dois contêineres (`0:55001` com `100` de ouro `0:F`, `0:55002` com `0`), envia deltas balanceados (`-25` e `+25`) e consulta o oráculo via `AssignObjectsRequest`.
  - `--mode inv-dup-delta`: registra contêiner (`0:55003` com `100`), reenvia o **mesmo** `RequestInventoryChanges` (`Count=-10`, `OwnershipEpoch=0`) duas vezes e consulta o oráculo.
  - `--mode inv-order`: registra NPC (`0:55004` com `100`), envia `RequestInventoryChanges` com `OwnershipEpoch` obsoleto (`actual + 5`, `-30`) seguido de `OwnershipEpoch` atual (`actual`, `-15`), e consulta o oráculo via `AssignCharacterRequest`.
  - `--mode inv-disconnect-mid`: registra contêiner (`0:55005` com `100`), envia `RequestInventoryChanges` (`-20`) e fecha a conexão imediatamente no meio da sequência.
- Suíte pytest (`@pytest.mark.server`): [test_inventory_fixtures.py](file:///D:/projetos/skyrimeverbound/testlab/tests/test_inventory_fixtures.py)

## Build e Execução

1. Build do cliente headless: `xmake f -P testlab/headless -c -y --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44 && xmake -P testlab/headless -y` (**OK**, `4.5s`), binário copiado para `testlab/headless/build/windows/x64/releasedbg/everbound_headless.exe`.
2. Root xmake restaurado: `xmake f -P . -y --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44` (**OK**).
3. Suíte completa: `testlab/.venv/Scripts/python.exe -m pytest testlab/tests -q` → **`51 passed, 2 skipped in 101.27s (0:01:41)`** (`exit code 0`).

## Resultados Reais e Achados

| Cenário (`test_inventory_fixtures.py`) | Status | Evidência Real Observada |
| --- | --- | --- |
| `test_inventory_conservation_balanced_deltas` | **PASS** | Oráculo: `g1=75`, `g2=25`, `sum=100` (`client_rc=0`, `server_alive=true`). |
| `test_inventory_duplicate_delta_characterization` | **PASS (Achado registrado)** | Oráculo: `initial=100`, `final_after_2x_minus_10=80` (`applied_twice_finding=true`). **Divergência/Achado:** o servidor atual não possui ID de operação nem idempotência em `RequestInventoryChanges` (`Code/server/Services/InventoryService.cpp:81-82`); reenviar o mesmo delta `-10` aplica a subtração **2x** (não corrigido conforme instruído). |
| `test_inventory_order_and_stale_epoch_guard` | **PASS** | Oráculo: `final_gold=85` (`-30` em época obsoleta recusado, `-15` em época atual aplicado). Log `STServerOut.log` registrou `"Rejected inventory change from player ... for actor ... at stale epoch ..."`. |
| `test_inventory_disconnect_mid_sequence_keeps_server_alive` | **PASS** | Servidor permaneceu vivo após desconexão abrupta pós-delta (`server_alive=true`) e aceitou cliente `valid` em seguida (`followup_client_ok=true`). |
| Disputa QA-004/005 in-game, efeitos locais de UI/equipar/drop no motor Skyrim | **BLOCKED** | Exige jogo em execução (fora do escopo headless/loopback). |

## Idempotência de inventário (2026-11-29, offline)

`RequestInventoryChanges` ganhou `OperationId` (varint no fim; 0 = remetente legado, sem deduplicação). O servidor registra os últimos 1024 ids por jogador (`Player::RegisterOperation`) depois da autorização e descarta repetições (`Ignored duplicate inventory operation N ...`). O cliente numera cada troca (`m_nextOperationId`).

| Cenário | Resultado real (loopback) |
| --- | --- |
| mesmo -10 duas vezes **com** `--op-id 777` | final **90** (aplicado 1x), log de duplicata |
| mesmo -10 duas vezes **sem** id (legado) | final **80** (comportamento antigo preservado) |

Testes: `test_inventory_fixtures.py` 5 casos e `test_protagonist_mode.py` 2 casos, 7 passam. TPTests 13 + 1 falha esperada. **Não verificado em jogo:** o cliente real gera os ids; loot simultâneo e perda de pacote seguem pendentes (P-INV em `PENDENTE-INGAME.md`). Compatibilidade: id 0 mantém o comportamento anterior; um servidor antigo ignora o campo final.
