# EVB-ENG-04 · Auditoria de ABI, thread, reentrada e ciclo de vida dos hooks críticos

Runtime Skyrim SE 1.7.104.0, executável SHA-256 `846efccf…402f`. Atualizado em 2026-11-29. Cada linha separa o que tem evidência do que continua aberto. Detalhes de assinatura em [contratos nativos](EVB-ENG-01-contratos-nativos.md).

## Hooks do piloto de equipamento

| Hook (ID) | ABI | Thread | Reentrada | Evidência |
|---|---|---|---|---|
| Equip 38929, Unequip 38934, spells 38928/38933, shouts 38930/38935 | 4 argumentos RCX/RDX/R8/R9; retorno ignorado pelos chamadores observados. Declaração `void*` compatível. Prefixo de 16–36 bytes verificado em jogo (7 de 7). | Observado fora do último contexto de update (ADR-0010). Não se deduz thread única. | Contadores `thread_local` (`ScopedEquipOverride`, `ScopedUnequipOverride`, `ScopedInventoryOverride`). Remoção nativa 19689 chega ao equip 38929 por dois caminhos. | Ghidra + preflight em jogo + rodada manual 29080 |
| RemoveItem 19689, inventário ator 19708 | 9 e 5 argumentos; saída de 32 bits corroborada por chamador. | Observado `on_update` e `off_update`. | O equip emitido durante a remoção ocorre sob guard. | Ghidra, `inventory-2331.txt` |
| VMUpdate 53926 | Objeto em RCX, float em XMM1; retorno **não** consumido. O `int` declarado não é corroborado. | Vários chamadores; o nome não prova thread única. | Sem exercício. | Ghidra |

**Equip que precede as remoções (V1, legado, sem piloto, 2026-11-29 00:15).** No cliente receptor, as chamadas de equip no ator remoto com `equipOverride=true` e `inventoryOverride=true` (isto é, dentro da remoção aplicada pelo mod) retornam em RVA `0x6DC485`, logo após o `call` em `0x1406DC480` do wrapper `0x1406DC310` para o alvo 38929. O unequip no mesmo contexto retorna em `0x6DCCBE`, após o chamador `0x1406DCCB9` do 38934. Isso coincide com a auditoria estática (remoção nativa 19689 → helper → wrapper de equip). Conclusão: o equip é a reação nativa à remoção e **ocorre sem o piloto**. Limite: a pilha trunca no wrapper (CaptureStackBackTrace), então os quadros acima dele não foram capturados. Falta repetir na V2 para comparar. Artefatos em `testlab/reports/engine-qa-v02a/matriz/V1/`.

## Attach e remoção

- **Instalação parcial.** `FunctionHookManager::InstallDelayedHooks` ignora o retorno de `MH_CreateHook`/`MH_EnableHook` e registra o hook como instalado. Provado em processo isolado (`evb-eng-04-hook-lifecycle-probe`): um alvo inválido no meio não impede os demais.
- **Tratamento adotado.** Preflight de assinaturas antes do attach (aborta com código 4 e deixa `logs/enginebridge_preflight.log`) e verificação pós-commit `FirstUnattached` (cada alvo precisa ter o prólogo auditado substituído por `E9`; aborta com código 4 se não). Só no piloto e só em 1.7.104.0. O legado mantém o comportamento anterior. O submódulo `TiltedReverse` não foi alterado.
- **Remoção.** `UninstallHooks` zera `m_ppDetourFunction` antes de limpar a lista, o que desativa o `MH_DisableHook/RemoveHook` do destrutor de `FunctionHook`. Ou seja, **não há remoção de detours em runtime** e o `TiltedOnlineApp::UninstallHooks` do cliente é vazio. Contrato: hooks vivem até o fim do processo. Detach seguro não é suportado e não foi testado (exigiria quiescência).

## 37175 e ActorExtension

- 37175 (`0x140670E20`) é o corpo base de Actor, alcançado por wrapper deleting de Character, por PlayerCharacter (JMP em `0x140741342`) e por funclets de unwind. O PlayerCharacter limpa o singleton (401069) em `0x140740781` **antes** de chegar a 37175. **Permanece desativado.**
- **Proveniência.** `HookFormAllocate` escolhe o tipo apenas pelo tamanho (`0x2B8`, `0xBF0`), aumenta a alocação e constrói `ActorExtension` por placement new. Os caminhos nativos de alocação de Character e PlayerCharacter foram confirmados no binário. Não foi provado que nenhum outro tipo usa esses tamanhos.
- **Destruição.** Com 37175 desativado, **nenhuma destruição de `ActorExtension` acontece hoje** (as strings e vetores de `ActionEvent` vazam até o fim do processo). Isso preserva a v1.8.4 e é estável, mas não é "destruição única". Para ativar um detour: identificar a extensão pela alocação e reivindicar a destruição uma vez por objeto e geração, sem depender do singleton.
- **Runtime (V1).** O launcher `bf989942…` registrou 2765 construções por cliente em ~5 min: 2499 durante o carregamento do save, tamanhos 944 (Actor) e 3304 (PlayerCharacter) bytes ampliados, o mesmo endereço reutilizado até 30 vezes. `actor_lifecycle removed` (1) só conta atores rastreados pelo mod e **não é um denominador válido** para destruição. Consequência: a seleção por tamanho dispara muito mais vezes do que o número de atores nominais, e a unicidade do tamanho **não está provada**. Varredura estática do relatório de chamadas ao alocador encontrou, além dos sítios já auditados, dois sítios com `0x2B8` (`0x1403D86B0`, `0x1403D5EF0`). Decompilados com Ghidra (`scripts/ghidra/DecompileFunctions.java`, relatórios `evb-eng-01-size-sites.txt` e `evb-eng-01-size-ctor.txt`): ambos passam o bloco a `FUN_140739280`, que instala `Character::vftable`. Ou seja, **todos os sítios `0x2B8` encontrados constroem Character**, o que sustenta a seleção por tamanho. Limites: a varredura é por padrão de instrução e pode não ser exaustiva (alocações com tamanho calculado em runtime, por exemplo), e 2765 construções em ~5 min continuam acima do que atores nominais explicam (churn de Characters temporários é a hipótese, não medida).

## Pendências para fechar

QA2-ENG-03 em jogo: attach negativo (`bin-attachneg`), reentrada observada, shutdown com jogadores no piloto. O caminho positivo do attach está provado em jogo (V2, 00:19: "7 signatures verified", "attach verified: 7 hooks patched", nos dois clientes). A sobreposição de `World::Update` em dois contextos também segue sem prova de serialização.
