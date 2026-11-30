# Gate 0.2 Engine Integration

**Rascunho. Gate aberto em 2026-11-28; revisão de 2026-11-29: NÃO APROVADO.** Base Everbound `4b1814c9f929b130fb1399bd2377447d727ee6c5`, originada de TiltedEvolution v1.8.4. Runtime de certificação Skyrim SE 1.7.104.0. A instrumentação e a validação V5 estão na árvore local. O SHA de um candidato final ainda está pendente.

## Evidência e condições para aprovação

| Entrega | Estado | Evidência disponível | Condição para fechar |
|---|---|---|---|
| EVB-ENG-01 · ABI | Parcial | Inventário de 239 declarações e 73 pontos de instalação no fonte. Ghidra identifica o destrutor de Actor (37175), o de PlayerCharacter (40412) e a relação entre eles. | Confirmar os contratos do piloto, incluindo assinatura, layout, dono do trampolim, ordem do original, reentrada, vida útil e contexto de execução. Medir Actor/PlayerCharacter e ActorExtension sem ativar um detour especulativo. |
| EVB-ENG-02 · Seleção | Selecionado, revisão pendente | Equipamento e inventário de atores registraram execução fora do último contexto de update. O ADR-0010 seleciona equipamento. | Revisar o ADR, validar o executor e rodar A/B no perfil isolado. |
| EVB-ENG-03 · Adapter | Candidato verificado em uma rodada multiplayer | O legado permanece padrão. CTest confirma captura/revalidação de posse. Os dois modos passaram pelo smoke de startup. A rodada do candidato com duas portas CEF confirmou duas autenticações e aplicação inicial de equipamento remoto. Validação V5 permanece antes do commit dos hooks do cliente. | Comparar paridade no A/B. Verificar troca de posse/despawn, saturação e custo. |
| EVB-ENG-04 · Lifecycle | Pendente | Compilação e verificação offline de preflight. | Apresentar QA2-ENG-01..03 no runtime, incluindo instalação repetida, falha parcial, transições, chamadas ao original, reentrada e desligamento seguro. |
| EVB-ENG-05 · Migração | Parcial | CommonLibSSE V5 fixado por commit. 565.759 posições comparadas, 435.162 resoluções, zero divergências offline. | Comparar a operação em jogo nas variantes, custo e compatibilidade de build/SKSE, comportamento e assinatura de crashes. Registrar a disposição e a revisão do ADR. |

## Matriz de validação final

- **QA2-ENG-01.** Preservar a validação offline e capturar a recusa de runtime incompatível ou assinatura alterada antes da instalação do hook do piloto. Registrar mensagem e estado do attach.
- **QA2-ENG-02.** Repetir o mesmo cenário com baseline v1.8.4, legado do EngineBridge e candidato. Cobrir equipamento, inventário, transição de célula, destruição de ator, reconexão e chamada ao original. Registrar cenários tentados, caminhos observados, threads, comportamento e tempo/denominador.
- **QA2-ENG-03.** Verificar falha parcial e desligamento conforme contrato da implementação. Registrar processos e recursos, logs, presença de dump e se houve estado parcialmente ativo. Só testar detach onde o backend suportar garantias de quiescência.
- **Desempenho.** Fixar executável, fixture e carga. Comparar carga do launcher, custo do hook ou fila, frame time e crashes por duração. Os tempos do leitor offline são uma medida separada.
- **Regressões.** Acompanhar STAB-003/009/010/026/027/028 e sincronização de morte/drop quando pertinente ao piloto. Documentar reprodução, evidência e pendências nas saídas da rodada.

Na rodada manual com o candidato, os dois clientes autenticaram, e equip e unequip chegaram ao ator remoto nos dois sentidos. A sequência de 0x12E49 foi confirmada nos logs e por observação visual. A restauração visual após equip foi confirmada pelo dono. A/B, reconexão e shutdown com jogadores conectados continuam pendentes. Em um processo isolado, o gerenciador MinHook demonstrou instalação parcial e ausência de remoção dos detours por `UninstallHooks()`. A rodada do servidor ocioso saiu com código 0 via `/quit`.

## Revisão de 2026-11-29 (estado por condição)

| Condição | Estado | Evidência |
|---|---|---|
| QA2-ENG-01 preflight positivo e recusa em jogo | **PASS** | Launcher `bin-preflightlog`: "preflight passed: 7 signatures verified", piloto ativo e hooks em uso. Launcher de teste `bin-preflightneg` (byte alterado no ID 38930): `logs/enginebridge_preflight.log` com FAILED, sem `tp_client.log`, sem attach, processo encerrado sozinho. Saves verificados contra o backup (2032 arquivos, 0 diferenças). Limitações: código de saída 4 não capturado; diálogo modal não visto; teste usa define de compilação, não executável adulterado. |
| EVB-ENG-01 ABI/ciclo de vida | **Parcial** | [Auditoria](EVB-ENG-04-auditoria-ciclo-de-vida.md). Sítios `0x2B8` estáticos constroem Character; destruição de `ActorExtension` segue ausente por desenho (37175 desativado). |
| EVB-ENG-04 attach parcial | **Parcial** | `FirstUnattached` com testes unitários passando. Caminho positivo em jogo (V2, dois clientes): "attach verified: 7 hooks patched". `bin-attachneg` ainda não executado. |
| QA2-ENG-02 matriz A/B | **Parcial** | V0 (~10 min) e V1 (~5 min) executadas e arquivadas em `testlab/reports/engine-qa-v02a/matriz/`; S7 nas duas: servidor código 0, sem dumps, saves intactos, cliente nota a queda após ~10,3 s. Reconexão não exercitada. V2 aberta em 00:19 mas **sem roteiro**: servidor sem jogadores, logs de cliente terminam em ~00:20, sem dumps; no `/quit` (00:26) o servidor saiu com código 3221225786 (0xC000013A), não 0, após os clientes já terem fechado. Roteiros parciais e não idênticos. Protocolo em [EVB-ENG-03](EVB-ENG-03-protocolo-matriz-ab.md). Observação do dono em V0: cadáver gira no mesmo lugar (também no baseline; STAB-026/027). |
| Atribuição do equip antes das remoções | **Parcial (V1)** | Reação nativa à remoção, sem piloto (RVA 0x6DC485/0x6DCCBE). Falta V2. Ver auditoria. |
| Desempenho | **NOT_RUN** | Sem comparação entre as variantes. |
| EVB-ENG-05 CommonLibSSE | **Fechado por dispensa do dono (2026-11-29)** | [ADR-0011](../docs/adr/0011-commonlibsse-adoption.md): não adotar. Comparação em jogo NOT_RUN e dispensada; sem evidência de paridade. |
| Testes automáticos | **PASS** | `xmake -y` OK; TPTests 63 asserções, Console_Tests 6, Resources_Tests 13; CTest EngineBridge 2/2; TestLab 23 passed, 2 skipped. ESLoader_Tests e TiltedReverse_Tests seguem com falhas conhecidas (não reexecutados). |

**Conclusão: a v0.2 não pode ser declarada concluída.** Faltam V1, V2, attach negativo, desempenho e a dispensa formal (ou execução) da comparação de bibliotecas. Entrada no save de teste: `coc qasmoke`.

## Aprovação

ADR-0003 segue proposto. O isolamento do perfil foi verificado. A revisão independente e o restante da matriz em jogo continuam pendentes. O marco v0.3 depende do fechamento deste gate e de autorização explícita. [Status técnico](STAB-STATUS.md) · [Inventário](EVB-ENG-01-inventario-hooks.md) · [Experimento V5](EVB-ENG-05-address-library.md)

## Revisão independente do EngineBridge (Luna, Maestri, estática, 2026-11-29)

Somente leitura; nada foi compilado, executado ou editado em resposta. Todos os itens abaixo são **não verificados em runtime**.

| Sev. | Achado | Local | Estado |
| --- | --- | --- | --- |
| P2 | `UpdateScope` (`atomic_flag`) descarta a atualização inteira quando há chamada concorrente: exclusão com descarte, não serialização. Sob sobreposição real pode atrasar ou perder trabalho de frame | `World.cpp:123-125`, ADR-0010 l.28 | aberto; sobreposição ainda não comprovada |
| P2 | `ActorExtension` é construída por placement-new e liberada sem destrutor; seus membros (`ActionEvent`, vetores de `AnimationVariables`) vazam sob churn de atores | `Memory.cpp:52-57`, EVB-ENG-01 l.28-32 | aberto (já no backlog; 37175 desativado) |
| P3 | Mutex bloqueante em `Capture` no hook nativo pode bloquear a thread do equip se disputar com `Publish`/`Revoke` | `EquipmentOwnership.h:46-53`, `EquipmentDispatch.cpp:55-71` | não medido |
| — | ABI: retorno `void*` repassado; só se viu que os chamadores observados ignoram RAX; offsets de `EquipData` só parcialmente corroborados | `EquipManager.cpp:73-78,196-269` | parcial |
| — | Preflight prova patch no prólogo (`E9` + prefixo mudou), não que o detour seja o nosso; falha pós-commit abre diálogo e encerra sem rollback, com hooks ativos na janela | `EquipmentPreflight.h:59-82`, `main.cpp:114-127` | janela não validada |
| — | Callback captura `this` cru na fila do Runner; sem drain/cancel explícito no teardown de `World` | `EquipmentDispatch.cpp:69` | sem caminho normal de destruição achado |
| — | `TESObjectREFR.cpp:47-59` ainda consulta o ECS no produtor de inventário (fora do piloto); a checagem de thread só diagnostica | `TESObjectREFR.cpp:47-59` | fora do piloto |

Consequência para o gate: o piloto continua **em QA**, sem promoção; o item 2 (`ActorExtension`) e a prova de sobreposição de `Update` seguem como bloqueios do ciclo de vida.
