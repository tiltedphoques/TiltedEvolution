---
tipo: adr
projeto: Skyrim-EverBound
status: proposto-em-piloto
data: 2026-11-30
---
# ADR-0014: Quest Entity Registry (QER) — identidade canônica de atores criados por quest

## Contexto (provado)
Na quest MQ104 (2610C), os aliases Soldier1–6, Messenger e Survivor são "Create Reference to Object" (ALCO, dump do `Skyrim.esm` local). Cada cliente que preenche o alias cria o seu **próprio ator dinâmico `FF…`**. O servidor só tinha identidade estável para atores com FormId estático; os dinâmicos viravam uma entidade nova a cada registro, e as cópias antigas sobreviviam em outros clientes (soldados duplicados na rodada 1, 21:09).

## Decisão (piloto)
Separar **identidade canônica**, FormId local, id de entidade do servidor, **posse de simulação** e **autoridade narrativa**.
- Chave canônica: **(quest, alias, instância de execução da quest)** + **geração de criação**. Nunca só base de NPC, nome, FormId local, jogador ou estágio.
- Tabela verificada (`Code/encoding/QuestEntityRegistry.h`): só aliases de **ator** com ALCO do MQ104. Persistentes (`unique-actor`, `forced-ref`, o dragão) e não-atores (JarlWeapon) ficam de fora: já têm identidade estável ou não são atores.
- Cliente (`CharacterService::RequestServerAssignment`): para ator dinâmico, resolve o alias com `TESQuest::GetAliasedRef` (ID 25066, já usado em cenas) e envia `QuestId` + `QuestAliasId` (seção final opcional de `AssignCharacterRequest`). **Não liga nem apaga alias.**
- Servidor: valida contra a tabela (provenance desconhecida é ignorada com aviso) e usa `QuestOriginComponent`. Registro repetido da mesma chave:
  - mesmo dono → atualiza e devolve a mesma entidade;
  - **autoridade narrativa** (líder do grupo com Modo Protagonista) → assume a posse (`Reclaim`), a descrição dele é a verdadeira;
  - outro jogador → recebe `Owner=0` e **adota** a entidade como réplica (o cliente já suporta esse caminho para atores já gerenciados);
  - o ator canônico está morto e chega um vivo → **nova geração** (respawn legítimo do alias), não réplica.
- **Instância da quest** (`QuestService::GetQuestInstance`): abre-se uma nova execução só num `Started` com a quest parada; `Stopped` a encerra. Antes do primeiro start usa-se a instância pendente (atual+1), porque o registro dos atores pode chegar antes do start.
- A adoção por criador (STAB-033) **não** se aplica a registros com provenance verificada, para nunca cruzar a fronteira de instância.

## Consequências
- Testado em loopback (`testlab/tests/test_quest_entity_registry.py`, 7 casos) e em unidade (`[qer]`). **Nada validado em jogo.**
- Fora do piloto: outras quests, estado dormente, sincronização de cena, bloqueio de diálogo.
- Risco: o cliente replica o ator canônico sobre o ator local (via `Received remote actor`); o efeito sobre scripts da cena do convidado só se verifica em jogo.
