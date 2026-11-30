# Plano offline até a 1.0 (rascunho, 2026-11-29)

Classes: **A** = implementável e verificável offline (TPTests, fuzz, TestLab com servidor + cliente headless em loopback, docs, empacotamento, CI). **B** = implementável offline, só verificável em jogo. **C** = só em jogo. Nada abaixo está verificado; fontes: ROADMAP, docs/TESTING.md (release gates), BACKLOG, PENDENTE-INGAME.

## O que NÃO se conclui offline (honesto)

Nenhum marco 0.4–1.0 fecha o gate sem jogo: os gates exigem sessões de 2/4/8 jogadores, campanha principal, 12 h de sessão e comparação de desempenho contra o baseline em runtime real. Offline entrega código, testes de protocolo/servidor e documentação; **não** prova comportamento de ator, quest, combate ou inventário no motor. Cliente headless não executa scripts de quest nem física. O gate 1.0 "Windows/Linux server build" exige CI/Linux real (não há resultado de CI hospedado).

## Classificação por marco

| Marco | A (offline) | B (impl. offline, verifica em jogo) | C (só em jogo) |
|---|---|---|---|
| 0.3 Network (resto) | NET-06 simulador determinístico de rede (seed, latência/perda/dup/reordem) sobre servidor+headless; NET-02 cerca de autoridade no servidor (época/dono, rejeição de obsoletos); NET-03 snapshot/watermark/tombstone no servidor; NET-04 sessão/resume e replay rejeitado; faixa de protocolo ADR-0012 (b); N7 mutação já feita | lado cliente de snapshot/resume | QA-002/003/005, reconexão real |
| 0.4 World | invariantes de IDs de entidade e dono no servidor (`CharacterService`, `PlayerManager`, `Player.h`); testes de handoff com headless de 2 clientes; limites de filas | despawn/duplicata de ator, transição de célula, portas/contêineres/seguidores no cliente | QA-002/003/009, EVB-015 (jogadores invisíveis) |
| 0.5 Quests | detecção de divergência por revisão de evento no servidor (`QuestService`); catálogo de quests (EVB-019) como doc/dados | adaptadores de quest específicos no cliente | QA-006/007, campanha principal e questlines |
| 0.6 Combate/inventário | transações de inventário idempotentes no servidor (`InventoryService`, ack/retry/duplicata, EVB-021) com testes de unidade e headless; conservação de itens | aplicação de dano/efeitos/morte no cliente; cadáver girando (STAB-026/027) | QA-004/005/008 |
| 0.7 Persistência | formato de checkpoint/journal no servidor, backup/restore, "nunca sobrescrever save original" (`saves_guard.py`), drill de reinício QA-010 | — | restauração com mundo real |
| 0.9 Beta | pacote/instalador, hashes, notas de versão, rollback, compatibilidade (EVB-024 verificador de mods), CI Linux/Windows, docs, `Tools/Scripts/run-unit-tests.ps1` em CI | UI | matriz de candidato, teste com comunidade |
| 1.0 | soak de servidor 24 h com headless (QA-013 do lado servidor), licença/fonte/hashes, release notes | — | 12 h de 2 jogadores, 4/8 jogadores, campanha, desempenho vs baseline |

## Itens A: ordem, arquivos, aceite, risco

Ordem sugerida: 1 → 2 → 3 → (4, 5 em paralelo, após NET-02 e NET-06) → 6 → 7 → 8. O item 3 mexe em `CharacterService.cpp`/`GameServer.cpp` e não roda em paralelo com 5; o item 6 depende explicitamente de NET-02 (item 3) e NET-06 (item 1).

| # | Item | Arquivos prováveis | Aceite | Risco |
|---|---|---|---|---|
| 1 | NET-06 simulador de rede | `testlab/lab/netem.py` (novo), `testlab/tests/test_netem.py`, `testlab/headless/main.cpp` | mesma seed reproduz a sequência; fila saturada observável; matriz registrada | médio: sem driver de rede, usar proxy UDP em Python |
| 2 | ADR-0012 fase (b) faixa de protocolo | `Code/encoding/Protocol.h`, `Code/server/GameServer.cpp`, `docs/adr/0012-*.md`, `testlab/tests/test_protocol_version.py` | cliente protocolo N-1 aceito, incompatível recusado com mensagem; flag volta à igualdade | alto: muda aceitação; versionar |
| 3 | NET-02 autoridade/época | `Code/server/Game/OwnerView.h`, `Services/CharacterService.cpp`, `Components.h`, `Code/tests/` | evento com época antiga rejeitado; timeout limitado; testes de unidade | alto: mexe em dono; não alterar formato sem versão |
| 4 | EVB-021 transação de inventário | `Services/InventoryService.cpp/.h`, `Code/encoding/Messages/*Inventory*`, `Code/tests/` | retry/duplicata/ack perdido conservam itens (testes de invariante) | alto: protocolo; atrás de capacidade |
| 5 | Persistência (checkpoint, backup/restore) | novo `Code/server/Services/` de persistência, `testlab/scripts/saves_guard.py`, `testlab/tests/` | reinício restaura estado confirmado; original nunca sobrescrito | médio: formato novo exige ADR aprovado (ROADMAP proíbe sem necessidade medida) |
| 6 | NET-03 snapshot/tombstone | `Services/CharacterService.cpp`, `StringCacheService.cpp`, mensagens novas atrás de capacidade | snapshot parcial não ativa; convergência sem duplicata | alto |
| 7 | Release/CI/empacotamento | `.github/workflows/*.yml`, `Tools/Scripts/run-unit-tests.ps1`, docs de rollback/notas | build + TPTests em CI; hashes do pacote | baixo; resultado de CI só existe após push (precisa autorização) |
| 8 | Soak de servidor com headless | `testlab/scripts/`, `testlab/lab/monitor.py` | 24 h sem crescimento de memória/fila (relatório com denominadores) | baixo; só prova servidor |

## Paralelismo (arquivos disjuntos)

- Worker X: item 1 + 8 (somente `testlab/`).
- Worker Y: item 2 (`Protocol.h`, `GameServer.cpp` trecho de auth, ADR).
- Worker Z: item 4 (`InventoryService`, mensagens de inventário).
- Worker W: item 7 (`.github/`, `Tools/`, docs).
- **Não paralelizar**: 3, 5 e 6 (todos tocam `CharacterService.cpp`/`GameServer.cpp`); fazer em sequência após 2. `GameServer.cpp` e `Opcodes.h` são pontos de colisão: serializar edições nesses dois arquivos.

## Gates que o dono fecha em jogo (ordem)

Em cada cliente, abrir o console e rodar `coc qasmoke` (sala limpa) quando o passo exigir sala limpa (não antes de cada passo: altera a célula e pode invalidar checkpoint ou rota de campanha); encerrar `TPProcess` órfãos entre rodadas.

1. Pendências v0.2 (PENDENTE-INGAME P02-1 a P02-5): V2 do piloto, attach negativo, desempenho V0/V1/V2, `/quit` com jogadores, cadáver girando.
2. Pendências v0.3 (P03-1 a P03-5) e aviso de encerramento do servidor (cliente real recebe a mensagem em vez de esperar ~10 s).
3. QA-001 (20 repetições), QA-011 (versão/mod incompatível), QA-012 (pacotes malformados com jogo).
4. QA-002/003/009 (células, dono sai, portas/contêineres/seguidores) e EVB-015.
5. QA-004/005 (loot simultâneo, desconexão antes/depois do ack) e QA-008 (combate, morte, respawn).
6. QA-006/007 e campanha principal com 2 jogadores; depois questlines individuais.
7. QA-010 (reiniciar servidor/restaurar checkpoint).
8. 4 e 8 jogadores; matriz de rede 20/80/150/250 ms com perda 0–5%.
9. Sessão de 12 h com 2 jogadores e soak de 24 h do servidor; comparação de desempenho com baseline v1.8.4 (SHA 54b3a858…).
10. Revisão independente, notas de versão, hashes e rollback; só então declarar estável. Sem commit/tag/release sem autorização do dono.


## Correções após revisão independente (Sol, Maestri, 2026-11-29)

- **NET-06 exercitado x planejado:** só o canal Python e o modelo `AuthorityFence` existem (`testlab/lab/netsim.py`). Proxy/headless contra servidor real, handshake e matriz de cenários continuam **planejados**; cobertura em jogo é C.
- **NET-02/03/04 em A** cobrem apenas invariantes verificáveis no servidor ou no headless. Confirmação e timeout da transferência real, coerência de ativação e reconexão do cliente real são B/C. Ordem: NET-02 e NET-06 antes de NET-03/04 (como no backlog v0.3). NET-05: métricas de tick, tráfego e fila do servidor podem ser A com carga representativa; correção visual e comparação no runtime exigem jogo.
- **Gates por marco:** 0.4–0.9 têm gates próprios no ROADMAP; os gates completos de release só valem na 1.0. Build Windows/Linux é gate de plataforma, e CI hospedado não é exigido por `docs/TESTING.md`: falta de execução é status, não aprovação.
- **Soak de 24 h:** deve usar churn representativo (inclui churn de NPCs e IDs, QA-013) e exigir ausência de crescimento descontrolado e de crash confirmado. O soak atual (`server_soak.py`) só repete handshake e **não** cobre QA-013.
- **QA-010/011/012:** os critérios de servidor, fixture, negociação e rejeição de entradas são A; restauração do mundo real e efeito no cliente real são C. A matriz de rede deve registrar RTT, jitter e rajadas (`docs/TESTING.md`).
- "N7 mutação já feita": evidência em `EVB-NET-01-achados.md` (N7, atualizado) e `Code/tests/protocol_robustness.cpp`. Offline executado; validação em jogo pendente.
