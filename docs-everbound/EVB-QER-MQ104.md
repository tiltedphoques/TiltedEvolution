---
tipo: analise
projeto: Skyrim-EverBound
status: em-validacao
data: 2026-11-30
---
# QER MQ104: piloto, auditoria v3, snapshot, dormência e plano de teste em jogo

> Complementa `EVB-RODADA1-5-DEFEITOS.md`. **Nenhum defeito está resolvido em jogo.** Modo Protagonista segue ligado em toda a validação.

## 1. QER (implementado, só offline)
Ver ADR-0014. Arquivos: `Code/encoding/QuestEntityRegistry.h`, `Messages/AssignCharacterRequest.{h,cpp}` (seção final opcional), `Code/server/Components/QuestOriginComponent.h`, `Services/QuestService.{h,cpp}` (instância), `Services/CharacterService.{h,cpp}` (registro, respawn), `Code/client/Services/Generic/CharacterService.cpp` (provenance via `GetAliasedRef`).
Testes (`test_quest_entity_registry.py`, todos passam): mesmo alias em dois clientes → uma entidade (primeiro dono, segundo `Owner=0`); aliases diferentes com a mesma base A27CC (Soldier1/6) → entidades distintas; provenance forjada → ignorada; reuso do mesmo FormId local por outro alias → não adota; reinício da quest (start→stop) → nova instância; respawn após morte → nova geração; reconexão → dono novo. TPTests `[qer]` (tabela, ida e volta, ausência da seção).
**Defeito encontrado e corrigido pelo próprio teste:** a adoção por criador (STAB-033) reaproveitava a entidade da execução anterior depois de um `Stopped`; agora registros com provenance verificada não passam por ela.
**Mapa dos aliases MQ104** (`esm_quest_dump.py`): criados (ALCO): Messenger 36, Soldier1/6 (A27CC) 25/44, Soldier2/5 (A4A3B) 30/43, Soldier3 (101996) 31, Soldier4 (101997) 42, Survivor 39 (B799D), JarlWeapon 59 (item, fora). Persistentes: unique-actor Balgruuf 5, Hrongar 10, Irileth 34, Farengar 52, Delphine 53, Proventus 54, Frothar 55, Nelkir 56, Dagny 57, PlayerHousecarl 58; forced-ref: dragon 24 (Mirmulnir 5A6CA), marcadores 35/37-38/40, FortTarget 23, Player 41. Scripts: `defaultaliasrespawnscript` respawna soldados mortos; `SF_MQ104BFortAttackScene` termina em `SetStage(60)`; fragmento do dragão: `Enable` + `SetForcedLandingMarker(DragonLandingMarker)`.

## 2. Cena Dragon Rising (análise; sem implementação)
- **Estado compartilhado/autoritativo:** estágio da quest (já sincronizado), fase da cena (início/fim), dragão habilitado, identidade do marcador de pouso (propriedade `DragonLandingMarker` do script da quest), respawns dos soldados.
- **Local/apresentação:** avaliação de pacote de IA, animação de pouso, cena em si (execução local de fala e câmera), efeitos visuais.
- **Lacuna provada:** o spawn remoto só reativa o dragão (`CharacterService.cpp:623`) e não aplica `SetForcedLandingMarker`.
- **Proposta (não implementada):** a autoridade narrativa emite um evento idempotente por (instância da quest, fragmento) quando executa o fragmento do dragão; o convidado o aplica uma vez (Enable + marcador de pouso). Exige wrapper validado de `SetForcedLandingMarker`; hoje só existe `Quest.SetCurrentStageID` como função Papyrus no cliente.

## 3. Controlador de protagonista
Servidor: descarte de atualização de quest do convidado (existente). Cliente: só log `[DialogueLog]` com DIAL/INFO. **Próximo passo viável:** classificador offline de INFO/DIAL (fragmentos de quest no VMAD vs. símbolo `ShowBarterMenu` nos PEX extraídos), para só então bloquear escolhas de quest. Não implementado; o gancho 35269 continua só observando.

## 4. Auditoria do protocolo v3
- Para peer com `kCapOwnershipEpochEvents` negociada, a época é **obrigatória**: omitida, `0` (nunca é época válida) ou obsoleta são rejeitadas (`DrawWeaponRequest`, `RequestActionEvents`). `HasOwnershipEpoch`/`HasOwnershipEpochs` distinguem ausente de zero.
- **Política legada explícita:** peer sem a capability (versão 0, caps 0) é aceito pelo dono; uma época que ele envie é validada.
- Testes: `test_stale_epoch_weapon_and_action_events_are_rejected` (v3), `test_legacy_peer_epoch_policy_is_explicit`, TPTests `[protocol.epoch]` (ida e volta, ausente vs zero, duas épocas por ator, truncamento da época falha fechado).
- **N2 (truncamento genérico aceito):** causa raiz confirmada: `DeserializeRaw` das mensagens ignora o retorno de `ReadBits` e o leitor do TiltedCore (pacote externo, v0.2.9) não guarda flag de falha; a posição final de uma mensagem truncada é indistinguível da de uma íntegra. Não há correção fora da biblioteca (patch no TiltedCore ou um leitor com flag, com revisão de todas as mensagens). O teste `Truncated packet is rejected` continua `[!mayfail]`. Mitigado só nos campos novos (falham fechado).

## 5. Snapshot e equipamento adiado (auditoria)
- Ordem: deltas de inventário entram no snapshot pendente; equipamento é reaplicado após o snapshot na ordem de chegada, pelo tratador que revalida a época: mudanças de uma época antiga são descartadas ao reaplicar.
- Destruição: a fila vive em `WaitingFor3D`; ao destruir/substituir a entidade, o componente some junto (sem vazamento nem efeito em ator substituído).
- **Fila agora limitada a 64** (descarta a mais antiga com aviso).
- **Revisão de snapshot (número monotônico) não implementada:** o servidor reenvia o snapshot inteiro em cada transferência e o cliente só mantém o mais recente por época. Um snapshot atrasado de **mesma** época não é distinguível de um novo sem revisão. Fica como item de protocolo.
- Conclusão: o que foi feito trata a corrida snapshot×delta do STAB-032 sem criar itens (só reordena operações). Sem evidência em jogo, **não** se afirma que STAB-030 foi resolvido.

## 6. Dormência (avaliação, não implementada)
Regras propostas antes de qualquer código: (a) só atores com `QuestOriginComponent` ou FormId estático; (b) estado dormente quando não resta simulador elegível, em vez de destruir; (c) limite global (ex.: 256) e por quest; (d) expiração (ex.: 120 s sem jogador no alcance) e limpeza imediata em `Stopped` da quest e no encerramento de sessão; (e) recuperação: o próximo registro da mesma chave retoma a entidade com nova época; (f) morte confirmada nunca vira dormente (respawn = nova geração). Sem implementar até validar o piloto QER em jogo.

## 7. Motor (mobília, morte, ragdoll)
Sem endereços validados em Ghidra; `[ActorState]` registra morte, arma sacada, 3D, célula e estágio de reconciliação. Mobília e ragdoll seguem **bloqueados** (nenhum wrapper nem ID validado; o projeto só tem RTTI e a declaração `TESFurnitureEvent`).

## 8. Teste em jogo MQ104 (mínimo)
Servidor com `bProtagonistMode=true`, `bAutoPartyJoin=true`; mesmos mods (CC) nos dois PCs; saves equivalentes antes de Dragon Rising; host cria o grupo primeiro.
1. Dois clientes, cena até o estágio 46. Procure `[QER] local actor … is quest alias SoldierN` nos dois clientes e, no servidor, `Entity … is canonical for quest 0:2610c alias N` **uma vez por alias**, e `maps to entity …` para o segundo cliente.
2. Convidado sai da cidade antes do fim da cena e volta (log do servidor: sem novo `is canonical` para os mesmos aliases na mesma instância).
3. Host sai e volta; depois ordem de carga trocada (convidado carrega Whiterun primeiro).
4. Matar um soldado: esperar `respawned … generation 1` e um novo ator canônico.
5. Irileth e Farengar (persistentes): sem segundo ServerId vivo (ver `[ActorState]`).
6. Dragão: anotar se aparece, onde pousa e em qual cliente; procurar `Disabled actor is being re-enabled: 5A6CA`.
7. Reconexão do convidado no meio da cena; depois concluir a quest.
Coletar com `COLETAR-LOGS.ps1` e anotar hora de cada defeito. Critério: contagem visual de soldados/guardas igual nos dois PCs.


## 9. Controlador de protagonista: classificador de diálogo (INFO) — pesquisa offline
`testlab/scripts/info_classify.py` classifica cada fragmento `TIF__<INFO>` dos 5958 scripts de diálogo do jogo (decompilados localmente com Champollion; nada extraído entra no repositório).
- **Resultado:** 3525 mudam estado de quest (`SetStage`, objetivos, `Start/Stop`, `SendStoryEvent`…), 116 abrem comércio/serviço (`ShowBarterMenu`, treino, presente, reparo), 11 fazem as duas coisas, 2306 fazem outra coisa (itens, relação…).
- **Validação contra casos conhecidos da rodada 1:** os INFO de comércio `0008069D`, `000A9634`, `0006BC2E`, `00024849` saem como `service`; a fala de Helgen escolhida pelo convidado (`000D1981`, DIAL `000D1978`) sai como `quest`.
- **Limites:** INFO sem fragmento TIF não aparece (sem efeito de script); efeitos vindos de cenas (SCEN) e de scripts de quest/alias não passam por aqui; as 11 entradas `both` exigem política própria.
- **Uso previsto (não implementado):** o cliente já recebe `TopicInfoId` no `PlayerDialogueEvent` (1.7.104). Com a tabela local, um convidado em Modo Protagonista pode **registrar** (e depois conter) só escolhas `quest`, mantendo `service` e `other`. A tabela é metadado derivado da instalação do jogador e fica fora do repositório (gerada localmente).
- **Fronteira de commit do diálogo:** continua válida a restrição do relatório Ghidra: o chamador (VA 0x14092AB70) segue para 0x1405EFB90 e consome a seleção em `MenuTopicManager+0x18` sem examinar o retorno de `HookPlayDialogueOption`; **não** se pode apenas retornar falso. O ponto seguro a investigar é o **efeito** (a mudança de quest do convidado), não a seleção.
