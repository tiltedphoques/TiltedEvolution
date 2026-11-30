---
tipo: analise
projeto: Skyrim-EverBound
status: em-validacao
data: 2026-11-29
fonte: logs da rodada 1 (testeamigo) + código atual
---
# Rodada 1: cinco defeitos multiplayer (STAB-029 a STAB-033)

**Requisito do produto (vale para tudo abaixo): o Modo Protagonista fica ligado e suportado.** Desligá-lo não é correção. Uma tentativa anterior que desligava protagonista e misc no pacote foi **revertida**: o pacote volta com `bProtagonistMode=true`.

Convenção: **provado** = leitura direta de log/código; **hipótese** = coerente com os logs, sem confirmação.

## STAB-033 (Bug 5, prioridade máxima): NPC duplicado ao sair antes do fim da cena (21:09)
**Provado (logs do servidor e do jogador 2, 21:09:06–21:09:23):**
- Os guardas de Whiterun FF000EF0/EF3/EF4/EF5/EF6 são atores **dinâmicos** (criados por script no cliente do jogador 2; a referência `FF…` é local daquele PC). O servidor os registra como "temporários" (`ModId=0xFFFFFFFF`), sem `FormIdComponent`.
- Quando o jogador 2 sai da área, o cliente dele "transfere" a posse dos atores locais. O servidor passa a posse para o jogador 1 (`owner relinquished control`, época 1→2): as entidades antigas (1000A4..1000AA) continuam vivas e viram réplicas no PC do host.
- O jogador 2 volta, o script recria os mesmos guardas (mesmos ids `FF000EF0…`) e o cliente pede novo registro. `OnAssignCharacterRequest` só reaproveita entidade para FormIds estáticos; para temporários **sempre cria entidade nova** (ex.: 900005, depois B0001C para FF000EF0). Resultado: duas gerações da mesma criatura no mundo, uma a cada saída/volta (21:09:11, 21:09:21).
- Irileth (1A67F) e Farengar (1A67E) são estáticos: o servidor responde `is already managed` e o id recicla porque o slot é destruído por `no eligible owner remains` (2000A3→3000A3 é o **mesmo slot A3 com a versão do entt incrementada**, não duas entidades vivas).
- O jogador 2 recebe e roda a cena (estágios 45/46/48/50/55/60 da quest 2610C aparecem primeiro nele; o servidor ignora o avanço de convidado, mas o cliente dele executa o script mesmo assim). Duas execuções independentes são a origem dos atores dinâmicos de cada lado.
**Correção implementada (servidor, testada em loopback):** ator temporário agora guarda a origem (`DynamicOriginComponent`: jogador criador + referência local). Se o mesmo jogador registra de novo a mesma referência local com a mesma base de NPC, o servidor **adota a entidade existente**: atualiza com o estado vivo, devolve a posse ao criador (nova época, razão `Reclaim`) e responde com o mesmo ServerId. Nunca deduplica por FormId de base ou nome. Arquivos: `Code/server/Components/DynamicOriginComponent.h`, `Components.h`, `Services/CharacterService.{h,cpp}`.
**Teste de regressão:** `testlab/tests/test_authority_fence.py::test_duplicate_dynamic_assign_adopts_existing_entity` (cliente headless, modo `dup-assign-dynamic`). Vermelho antes (2 ServerIds diferentes), verde depois.
**Limites / não feito:** a adoção cobre o caso em que a entidade ainda existe (há outro jogador elegível). Se não sobra jogador elegível, o servidor ainda destrói a entidade (estado "dormente" limitado **não implementado**). O teste cobre registro repetido, não o ciclo completo saída/volta com dois clientes. Execução independente da cena nos dois clientes e rastreamento de cena (id, fase, participantes) **não implementados**. Sem validação em jogo.

## STAB-032 (Bug 4): armas/objetos invisíveis (21:01, ator 3706E)
**Provado:** 21:01:25.376 o servidor registra 200046 (dono: jogador 2); .422 passa a posse ao jogador 1 (`owner relinquished`); .428 o jogador 1 recusa (`actor is not ready`); .435 o servidor destrói a entidade (sem dono elegível); .828 o jogador 2 registra de novo como 300046; .848 o líder (jogador 1) assume (época 2); **.862 o servidor descarta o pedido de ações do jogador 2 para 300046 (`requested actions … but does not exist`)**. O pedido tinha sido enviado quando o jogador 2 ainda era dono e chegou depois da troca.
**Hipótese:** as ações descartadas incluíam equipar/sacar arma, e o dono novo não as recebe. A mensagem de log estava errada (a entidade existe; o remetente é que deixou de ser dono). **Instrumentação feita:** o servidor agora registra `sent N action(s) for X but is no longer its owner (current owner …, epoch …); actions dropped`.
**Não feito:** reaplicar ações perdidas. `RequestActionEvents` não carrega época de posse, então não dá para validar geração; exige mudança de protocolo versionada. Nada foi duplicado para compensar visual.

## STAB-030 (Bug 2): armas de draugr (20:44, 380B5/380B9/380B3)
**Provado:** nos três atores o dono envia, em sequência: `item F +N` (ouro), `equipment request` da arma e `item arma -1` (a arma equipada sai do inventário do cadáver ao morrer), depois `death state true`. Isto é mutação legítima da morte (queda da arma), não defeito de réplica. O jogador 2 não registra nada nessa janela.
**Hipótese:** a segunda arma/ausência vem de duas cópias do corpo (STAB-033) ou da ordem spawn→inventário→equipamento nos clientes remotos. O cliente passa a registrar `[WeaponLog]` (armas recebidas, presentes e na morte) para separar os casos. Não foi analisada a janela 20:50:16 dos atores 9BCD6/38E5F/9B0F9 em profundidade.
**Não feito:** contrato de inicialização ordenada de ator, fila de operações, rejeição de geração obsoleta no cliente.

## STAB-031 (Bug 3): draugr deitados/aparentemente mortos (20:51)
**Sem análise concluída.** Falta separar morte real, animação de despertar de tumba e ragdoll com log próprio. Instrumentação de morte (`[WeaponLog] kill-to-match`) existe; falta registrar saúde, ragdoll e variáveis do grafo no spawn remoto.

## STAB-029 (Bug 1): NPC sentado no ar (20:33, 13487/13488)
**Provado:** 20:33:01 o jogador 2 teleporta/recebe inventário dos dois; 20:33:03–04 ambos clientes removem os atores; 20:33:03.7 o jogador 1 os recebe como remotos e remove de novo; 20:33:05–07 reconstrução com `Request id`, e o jogador 1 envia a reivindicação de posse duas vezes para 13488 (40000B).
**Hipótese:** o estado de sentar (mobília) é local do simulador anterior e não sobrevive à reconstrução em outra célula. Nenhuma referência de mobília aparece nos logs. **Não feito:** reconciliação de mobília.

## Modo Protagonista (conclusão do lado cliente)
**Não concluído.** Sem bloqueio no cliente. O log `[DialogueLog]` do jogador 2 já traz DIAL/INFO (ex.: DIAL 000D1978, INFO 000D1981 às 21:00:41), útil para classificar escolhas. O gancho `HookPlayDialogueOption` não pode simplesmente retornar falso (o chamador consome a seleção anterior).
**Relação com os defeitos:** a execução independente de scripts de cena no convidado alimenta STAB-033. Resolver exige a política cliente (cena/diálogo) descrita no requisito, ainda por implementar.

## Verificação
TestLab: 55 passed, 2 skipped (+ o teste novo e o ajuste de `protocol 2` em `test_protocol_version.py`, que estava desatualizado). Nada verificado em jogo.


---
## Atualização 2 (2026-11-29, noite): auditoria, pesquisa paralela e STAB-032

**Correção de uma afirmação anterior.** Eu disse que as "ações descartadas" no 21:01:25 eram equipar e sacar arma. Pelo código: `ActionEvent` (`Code/encoding/Structs/ActionEvent.h`) é só **evento de animação** (Tick, ActorId, ActionId, TargetId, IdleId, State1/2, Type, EventName, Variables). Equipamento e inventário vão por mensagens próprias (`RequestEquipmentChanges`/`RequestInventoryChanges`) e **já validam dono e época** no servidor. O que foi descartado foi animação, não equipamento.

### STAB-032: lacunas reais encontradas (provado no código)
1. **Corrida snapshot × delta no cliente (causa provável de equipamento perdido na reconstrução).** `CharacterService.cpp` (~1987) aplica `SetActorInventory(SpawnRequest.InventoryContent)` (RemoveAllItems + reinserção) quando o 3D aparece. Antes, `OnNotifyInventoryChanges`/`OnNotifyEquipmentChanges` aplicavam direto no ator mesmo com `WaitingFor3D`. O snapshot posterior apagava essas mudanças.
2. `DrawWeaponRequest` **não tem época** e o servidor (`InventoryService::OnWeaponDrawnRequest`) só confere o dono. `RequestActionEvents` também não tem época. Gap de protocolo, **ainda não corrigido**.

**Implementado (cliente, ainda sem validação em jogo):** reconciliação adiada e idempotente por época. Enquanto o ator tem `WaitingFor3D`: (a) deltas de inventário são **dobrados no snapshot** pendente (`Inventory::AddOrRemoveEntry`); (b) mudanças de equipamento entram em `WaitingFor3D::DeferredEquipment` e são **reaplicadas após o snapshot**, na ordem de chegada, pelo mesmo tratador (a checagem de época continua valendo). Logs `[Deferred] …`. Arquivos: `Code/client/Components/WaitingFor3D.h`, `Services/Generic/InventoryService.cpp`, `Services/Generic/CharacterService.cpp`.
**Testes offline:** `Code/tests/inventory_delta.cpp` (5 casos, 8 asserções: conservação, remoção até zero, empilhamento, cópia da mensagem de equipamento enfileirada). A lógica no cliente com o jogo **não** é testável offline.

### STAB-033: auditoria de identidade (pesquisador de rede, só leitura)
Chave de adoção = (jogador criador, ref local, base do NPC), excluindo jogador e summon. Colisões analisadas:
- **Mesmo id local reusado para outro NPC base:** coberto, vira entidade nova. **Teste novo passa** (`test_dynamic_ref_reused_for_different_npc_creates_new_entity`).
- **Reconexão:** novo PlayerId → entidade nova, sem adoção. **Teste novo passa** (`test_dynamic_ref_after_reconnect_is_a_new_entity`).
- **Mesmo ator com ref FF diferente:** não adota (é a duplicação original; só se resolve na origem da cena).
- **Mesmo ref local, mesmo NPC, mas outro ator real após reuso de id:** o servidor adota e sobrescreve estado; uma cópia remota antiga em outro cliente pode ficar com o formID local divergente. Risco **documentado, não eliminado**.
- **Herança de entidade dinâmica por outro jogador (`TransferToNextOwner`):** o `DynamicOriginComponent` mantém o criador antigo; o novo dono nunca adota. Lacuna de design.
- **Reuso de slot do entt (versão incrementada):** pacote atrasado com ServerId antigo pode alcançar entidade nova; época mitiga, mas `OnWeaponDrawnRequest` não a verifica.
- **`NotifyRemoveCharacter` depois de uma adoção com o mesmo ServerId:** pode apagar a cópia nova no cliente; ordem de entrega **não provada**.
**Não implementado:** entidade dormente com limite (pesquisa só). Pede decisão de limites e de limpeza de quest.

### STAB-029 (mobília) e engine (pesquisador de motor)
Não há tratamento de mobília/sentar em `Code/client` (só RTTI e declaração de evento `TESFurnitureEvent`). A única ponte de animação é `SaveAnimationVariables`/`LoadAnimationVariables`; o ator remoto recebe `ForcePosition` + `LoadAnimationVariables` a cada tick (`InterpolationSystem.cpp:99-100`). Hipótese coerente: remoto fica na pose sentada sem a cadeira. **Nenhum ID Ghidra validado cobre mobília, ragdoll ou morte**; os validados (equip 38929, unequip 38934, remoção de inventário 19689, etc.) estão em `EVB-ENG-01-contratos-nativos.md`. Instrumentação possível sem endereço novo: logar `Reconciliation`, `parentCell`, flags de animação e `IsDead` na transferência. **Não implementada ainda.**

### Protagonista / Dragon Rising (pesquisador de quest)
- Servidor descarta o convidado (`QuestService.cpp:38-42`); o cliente do convidado **aplica estágios remotos** e também gera eventos locais (estágios 50/48/55/60 aparecem localmente no jogador 2 antes do remoto; relógios: o jogador 2 está ~1,8 s atrás do servidor). Guarda atual do cliente (`QuestService.cpp:~536`) só segura estágios do **líder** que uma cena em curso checa.
- O ponto natural de política é o cliente do convidado em `OnQuestUpdate` (~511-567) e na origem do evento local, **não** supressão global de Papyrus. Não implementado.
- Não há xEdit/BSArch/Champollion na máquina; só 10 PEX do mod em `GameFiles`. Faltam os PEX da cena de Whiterun para provar a origem dos atores FF. O log só sustenta: bases FF com leveled pick criadas localmente em cada cliente e reconciliadas depois por pick e posse.

### Verificação
TestLab 58 passed, 2 skipped. TPTests: 20 casos, 19 passam + 1 falha esperada (N2, truncamento, antiga). **Nenhum defeito está marcado como resolvido.**


---
## Atualização 3 (2026-11-29, madrugada): protocolo v3, ferramentas de pesquisa e prova da origem dos atores dinâmicos

### Checkpoint de estado (para retomar após compactação)
- Protagonista continua **ligado** no pacote (requisito do produto). Nada foi marcado como resolvido em jogo.
- Código novo: protocolo **v3** (épocas em `DrawWeaponRequest` e `RequestActionEvents`), reconciliação adiada de inventário/equipamento, adoção de ator dinâmico, `[ActorState]`, `[WeaponLog]`, `[Deferred]`.
- Testes: TestLab **59 passed, 2 skipped**; TPTests **22 passam + 1 falha esperada (N2)**.
- Pendente: controlador de protagonista no cliente, mobília, ragdoll/morte, revisão de snapshot, estado dormente.

### Protocolo v3 (STAB-032)
- `kProtocolVersion` 2→3; capability `kCapOwnershipEpochEvents` (bit 1). Campos finais **opcionais** (mesmo padrão do `ProtagonistMode`): `DrawWeaponRequest.OwnershipEpoch` e `RequestActionEvents.OwnershipEpochs` (id→época). Peer sem o campo decodifica como época 0 = "não informado": o servidor só confere o dono (compatível com o formato anterior; o handshake continua exigindo `Version == BUILD_COMMIT`).
- Servidor: época obsoleta é rejeitada (`Rejected weapon drawn update … at stale epoch`, `… action(s) … at stale epoch … dropped`). Eventos de animação são transitórios e podem ser descartados; equipamento, inventário e estado de arma sacada são persistentes, têm mensagens próprias com época, e **não** são afetados.
- Testes: TPTests `[protocol.epoch]` (3 casos, 25 asserções: ida e volta, formato legado sem o campo, dois atores com épocas independentes, mensagem duplicada idêntica); TestLab `test_stale_epoch_weapon_and_action_events_are_rejected` (época velha rejeitada, atual e legada aceitas); `test_protocol_version` agora espera `protocol 3 capabilities 0x3 negotiated 0x3`.
- **Não coberto:** mensagens reordenadas entre épocas e snapshot com revisão (a revisão de snapshot **não** foi implementada). O cliente ainda não envia época numa reconexão que reaproveite a entidade (não analisado).

### Ferramentas de pesquisa (infraestrutura)
- **Champollion v1.3.2** (decompilador de PEX), baixado do release oficial `Orvid/Champollion` para `D:\tmp\everbound-tools\champollion` (SHA-256 do zip: `EA53054276AC8006CCD3B323286BFBC6E34A454FA419D08DA9BD440CBD31B383`; o GitHub não publica digest do asset, então só a origem do release está verificada).
- **Extrator BSA próprio** `testlab/scripts/bsa_extract.py` (v104/v105, LZ4 em venv isolado `D:\tmp\everbound-tools\venv`): extraiu 14026 PEX de `Skyrim - Misc.bsa` para `D:\tmp\everbound-research\pex` (fora do repositório; **não redistribuir**).
- **Leitor de QUST** `testlab/scripts/esm_quest_dump.py` (lê alias de um QUST do `Skyrim.esm` local).
- **xEdit 4.1.5f** disponível no release oficial `TES5Edit/TES5Edit` (7z, 31 MB), **não instalado**: não há 7-Zip na máquina e as duas ferramentas próprias já cobrem a necessidade atual. Falta decidir se vale instalar 7-Zip para o xEdit.

### STAB-033 / Protagonista: origem dos atores dinâmicos (PROVADA)
Quest **MQ104** (`2610C`, "Dragon Rising"), do `Skyrim.esm` local:
- Aliases **Soldier1–6, Messenger, Survivor e JarlWeapon** são **"Create Reference to Object"** (`ALCO`): cada cliente que executa o preenchimento de alias **cria o seu próprio ator dinâmico `FF…`**. Bases: Soldier1/6 = `000A27CC`, Soldier2/5 = `000A4A3B`, Soldier3 = `00101996`, Soldier4 = `00101997`.
- Isso casa com o log: os guardas `FF000EF3/EF4/EF5/EF6` do servidor têm NpcId `A4A3B`, `A27CC`, `101997`, `101996`. **São os soldados do alias, um conjunto por cliente.**
- Irileth, Farengar, Balgruuf, Delphine e outros são aliases **`unique-actor`** (atores persistentes: identidade estável `1A67F`/`1A67E`). O dragão é `forced-ref 0005A6CA` (Mirmulnir persistente, flags 0x5).
- Papyrus (Champollion): a cena `SF_MQ104BFortAttackScene` termina com `SetStage(60)`; o fragmento do dragão faz `Alias_dragon.GetActorRef().Enable()` + `SetForcedLandingMarker(...)`; `DefaultAliasRespawnScript.OnDeath` respawna soldados mortos pela quest (`defaultquestrespawnscript`).
**Conclusão (provada):** duplicação = o convidado executa o preenchimento de alias e as cenas e cria soldados dinâmicos próprios. Dragão: o estágio 60 é emitido pela cena; o cliente que a conclui habilita o dragão e define o ponto de pouso. O `CharacterSpawnRequest` remoto só **reativa** o dragão (`Disabled actor is being re-enabled`) e **não** faz `SetForcedLandingMarker`.
**Desenho proposto (não implementado):** identidade canônica de ator dinâmico de quest = (quest, alias id, geração). O convidado registra o ator criado por alias com essa proveniência (consulta por Papyrus `Quest.GetAlias`, já usado como mecanismo no projeto), e o servidor devolve o ator canônico do protagonista; o convidado **adota** (replica) em vez de manter um conjunto próprio. Piloto: só MQ104 aliases 25/30/31/42/43/44, 36, 39, 59.

### STAB-029 / 030 / 031: instrumentação
- Novo log `[ActorState]` em cada reconciliação (spawn e troca de posse): morto local×servidor, arma sacada local×servidor, 3D pronto, célula, estágio de reconciliação, `WaitingFor3D`, entradas do inventário do servidor.
- **Mobília:** sem wrapper nem ID Ghidra validado; continua **bloqueado** (sem instrumentação nativa).
- **Morte/ragdoll:** apenas estado de morte (`IsDead`); ragdoll e variáveis do grafo sem instrumentação nova.

### Não feito nesta rodada
Revisão de snapshot, estado dormente, controlador de protagonista (diálogo/cena) e prova de mobília/ragdoll.
