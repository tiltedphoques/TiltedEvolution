# EVB-ENG-01 · Contratos nativos para STAB-003 e STAB-010

**Evidência estática, Skyrim SE 1.7.104.0.** Executável SHA-256 `846efccf0c1374d71f892907f46549560f2fcb0a75cb87a3eed438baa0f1402f`. Address Library V5 SHA-256 `8aab3dd251d135b849bd983f86a4a205c920fa3e81f8e30c0e63ccfef9423842`. Os endereços abaixo usam image base `0x140000000`.

| ID e VA | Evidência Ghidra | Consequência |
|---|---|---|
| 38929 / `0x1406DE920` | Quatro argumentos. Os chamadores `0x1406DC2DC` e `0x1406DC480` usam a sequência RCX/RDX/R8/R9. O decompilado acessa o ponteiro de slot em `R9+0x10` e flags a partir de `R9+0x20`, compatíveis com parte de `EquipData`. Os dois chamadores observados ignoram RAX. | A declaração atual retorna `void*`. A evidência é compatível com void nesses caminhos, com outros chamadores ainda para revisar. O significado das flags e a reentrada precisam de teste. |
| 38934 / `0x1406DF300` | Quatro argumentos e leitura do campo `+0x10` da quarta entrada. O chamador em `0x1406DCCB9` não usa o valor de RAX. | Mesmo limite de evidência de retorno. O inventory-remove nativo pode chamar um wrapper de equipamento, portanto preservar a supressão de eventos por thread. |
| 19708 / `0x1402E8940` | Cinco argumentos, quarto de 32 bits e quinto em pilha. O decompilador infere void; 13 referências de dados e nenhum chamador direto no projeto atual. | Compatível com a forma da declaração C++; despacho indireto e contextos de thread ainda precisam de observação. |
| 19689 / `0x1402E7CC0` | Nove argumentos, com segundo parâmetro de saída de 32 bits. Em `0x1406A53E1`, o chamador lê `[RAX]` após o call, corroborando o ponteiro de retorno. O decompilado devolve o segundo argumento. | Preservar posição e tamanho do resultado e a ordem do original. Parâmetros de referência e objetos emprestados têm de ser consumidos no callback atual. |
| 53926 / `0x1409D7450` | Chamadores observados passam objeto em RCX e float em XMM1. Sete sítios não consomem RAX após o call, incluindo `0x140658DB5` no main loop. Há um retorno que segue a chamada a outra função, sem atribuição explícita de RAX na janela. | O `int` declarado no Everbound não está corroborado. A existência de vários chamadores também impede deduzir uma única thread a partir do nome `VMUpdate`. A medição do Runner é uma identidade observada, não uma propriedade provada pelo binário. |
| 37175 / `0x140670E20` | Destrutor-base de Actor. O wrapper deleting de Character chama o corpo e usa seus próprios argumentos para liberar 0x2B8 bytes. O destrutor de PlayerCharacter transfere controle ao mesmo corpo por JMP, em `0x140741342`. Dois funclets de unwind (`0x141698727`, `0x141698733`) e um thunk (`0x140768770`) também transferem por JMP. | Já há múltiplas origens de teardown. Antes de ativar qualquer detour para destruir ActorExtension, provar a presença da extensão por origem da alocação e a validade no unwind, sem depender apenas de tipo/singleton. |
| 40412 / `0x140740690` | O wrapper deleting de PlayerCharacter chama esse corpo em `0x14076950F`; o retorno é ignorado e a liberação opcional usa 0xBF0 bytes. O código do mod registra `HookVMDestructor` nesse alvo. | O `uintptr_t` do esqueleto existente não está corroborado. Instrumentar attach/teardown antes de alterar um contrato vivo. |

Os guards `ScopedEquipOverride` e `ScopedInventoryOverride` são contadores `thread_local`. O `RunnerService::Trigger` carrega o valor do evento até o update, mas os helpers de posse consultam o ECS antes do enfileiramento. O teste de runtime precisa distinguir o contexto do hook da execução já serializada no Runner. Se houver desvio, preservar a semântica de época observada no momento do evento ou definir explicitamente quais eventos devem ser revalidados e descartados em caso de troca de dono. Os dois fluxos ainda não foram certificados em jogo.

## Proveniência da extensão e ordem de teardown

Auditoria estática do executável Skyrim SE 1.7.104.0 com SHA-256 `846efccf0c1374d71f892907f46549560f2fcb0a75cb87a3eed438baa0f1402f`. Ghidra 12.1.4 em modo somente leitura. As instruções abaixo também foram conferidas com `llvm-objdump`.

| Caminho | Evidência |
|---|---|
| Alocação de Character | `0x140A471D2` solicita `0x2B8` bytes. `0x140A471DE` chama o alocador GameHeap (ID 68115, `0x140CDE250`) e `0x140A471F3` chama o construtor Character (ID 40245). Outro caminho em `0x1401BC721` chega ao mesmo alocador pelo wrapper `0x14010B9F0`. |
| Alocação de PlayerCharacter | `0x14065D2AE` solicita `0xBF0` bytes. `0x14065D2BA` chama o mesmo alocador e `0x14065D2D1` usa o retorno como `this` do construtor `0x14073F670`. O construtor chama Character, instala as vtables do jogador e publica o singleton no fim. |
| Teardown do jogador | `0x14074077E` zera R12D e `0x140740781` grava R12 no endereço do singleton `0x1431DF300` (ID 401069). O mesmo corpo termina no JMP `0x140741342` para 37175. Um wrapper em `0x140769500` faz a liberação condicional após o retorno. |
| Liberação | Os wrappers passam pelo thunk `0x1415A743C` rumo a `0x14010BA70`. Esse destino passa o ponteiro e a flag de alinhamento falsa ao free de GameHeap (ID 68117, `0x140CDE6A0`), sem propagar o tamanho original. Funclets de unwind também chamam o thunk. |

`HookFormAllocate` amplia alocações pelo tamanho base e constrói `ActorExtension` por placement new. Isso comprova a regra do mod e os caminhos nativos listados. Ainda falta verificar a origem de cada alocação observada em runtime e de cada chamada de teardown. A extensão mantém strings e vetores por meio de `ActionEvent`, portanto sua destruição tem efeitos reais.

**Risco do esqueleto atual.** `HookCharacterDestructor` chamaria `Actor::GetExtension()` antes de encaminhar para 37175. A classificação do jogador por igualdade com `PlayerCharacter::Get()` falharia nesse caminho porque o singleton já foi limpo. Com o form type Character, a rotina pode selecionar a área de `ExActor` dentro do objeto PlayerCharacter, onde a extensão do jogador não foi construída. A existência desse caminho está comprovada no binário. A leitura de uma extensão incorreta é uma consequência prevista para o detour hoje desativado.

Manter 37175 desativado. Qualquer solução precisa identificar a extensão pela proveniência da alocação e reivindicar a destruição uma única vez para o ponteiro e a geração corretos. O local de teardown exige observação de ordem, thread, reentrada e unwind inclusive para liberações sem passagem por 37175. As amostras estáticas acima ainda não estabelecem essas garantias.

Artefatos locais de QA em `testlab/reports/evb-eng-01-actor-allocator-calls.txt` e `testlab/reports/evb-eng-01-actor-free-chain.txt`.

## STAB-010 · Equipamento disparado durante remoção de inventário

Evidência estática em Skyrim SE 1.7.104.0. Ghidra 12.1.4 em projeto somente leitura, com instruções conferidas no executável de QA por `llvm-objdump`.

- A remoção nativa 19689 (`0x1402E7CC0`) chama `0x14022DA70` em `0x1402E7D84`. Dentro do helper, `0x14023040F` chama o wrapper de equip `0x1406DC310`. A ramificação checa um ator associado, uma entrada válida, quantidade original maior que 1 e saldo positivo após a remoção. O wrapper chama o alvo do EquipHook 38929 (`0x1406DE920`) em `0x1406DC480`.
- Há outro ponto de chamada ao mesmo wrapper em `0x1402E7E71`. A comparação com o singleton em `0x1402E7DC4` exclui o PlayerCharacter desse caminho direto. O recorte manual identificou o jogador local pelo FormID 0x14. Isso reduz os caminhos a considerar, mas o recorte não identifica a pilha do equip.
- A remoção no código do mod chama o original sob `ScopedEquipOverride`. Tanto na tag v1.8.4 quanto na árvore atual, o `EquipHook` consulta esse guard para autorizar a aplicação a atores remotos. A publicação de um equip local usa outras condições e não é suprimida por esse guard. O piloto muda a captura de posse e o despacho. Os modos piloto e legado usam a mesma fila do `RunnerService`.
- Nas sete sequências observadas, o cliente 2 enviou o equip e o delta -1 do mesmo item na mesma thread, com até 1 ms de diferença. O cliente 1 chamou o equip no ator remoto e aplicou a remoção em seguida. A coincidência não demonstra qual ramificação nativa foi executada. A próxima rodada comparável deve registrar o ponto de chamada, o tipo de operação e a quantidade em ambos os modos para distinguir um equip legítimo de uma publicação redundante.

Artefatos `testlab/reports/evb-eng-02-inventory-nested-equip.txt` e `testlab/reports/enginebridge-a-b/manual-handoff/inventory-2331.txt`.

## Reprodução

Ghidra 12.1.4, projeto local de `SkyrimSE.exe` aberto em modo somente leitura com `-process SkyrimSE.exe -readOnly -noanalysis`. Usar `testlab/scripts/ghidra/AuditNativeCallers.java` como `-postScript`, passando o caminho do relatório e os VAs acima. O relatório de descompilação com o script de auditoria anterior ficou em `testlab/reports/evb-eng-01-stab010-abi.txt`; as janelas decodificadas ficam em `testlab/reports/evb-eng-01-stab010-calls.txt`. Artefatos de análise locais ignorados pelo Git.

[Status](STAB-STATUS.md) · [Inventário](EVB-ENG-01-inventario-hooks.md) · [Investigação STAB-003](EVB-ENG-01-ghidra-STAB-003.md)
