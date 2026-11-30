# EVB-NET-06 · TestLab de rede determinístico (offline)

**Offline, Python puro. Nada aqui foi verificado em jogo nem exercita o código C++.** O modelo de autoridade é um protótipo da regra pretendida (EVB-NET-02), não a implementação do jogo.

## Método

- `testlab/lab/netsim.py`: `Channel` unidirecional com relógio virtual e um único RNG com seed. Parâmetros: latência, jitter, perda, duplicação, reordenação (atraso extra), fila limitada (`queue_limit`) e `disconnect()`/`reconnect()` em rajada. Os sorteios são feitos sempre, na mesma ordem, para que o fluxo aleatório não dependa do desfecho anterior. `Counters` expõe enviados, entregues, descartes por perda/fila/desconexão, duplicados, reordenados e profundidade máxima da fila.
- `AuthorityFence` (MODELO): aceita um evento só do dono atual na época atual; rejeita época antiga (obsoleto), dono errado e id repetido (idempotência).
- `run_scenario`: entidade 1 do cliente 7 envia N atualizações a cada 10 ms; opcionalmente a posse passa ao cliente 8 em `handoff_at` enquanto o dono antigo continua enviando com a época antiga.

## Resultados reais

`testlab/.venv/Scripts/python.exe -m pytest testlab/tests/test_netsim.py`: **7 passed** (0,10 s). Cobrem mesma seed ⇒ mesma sequência, seeds diferentes divergem, perda/duplicação/reordenação observadas, fila saturada (10 na fila, 90 descartes contados), desconexão em rajada, regras da cerca e ausência de evento do dono antigo aceito após a transferência.

Cenário com perda 10 %, duplicação 10 %, reordenação 20 %, latência 50 ± 30 ms, 600 eventos, handoff em 300 (700 envios no total, incluindo os do dono antigo):

| Seed | Entregues | Perdidos | Duplicados | Reordenados | Fila máx. | Aceitos | Obsoletos | Id repetido |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 690 | 75 | 65 | 126 | 16 | 535 | 100 | 55 |
| 7 | 677 | 82 | 59 | 138 | 15 | 519 | 107 | 51 |
| 12345 | 687 | 79 | 66 | 128 | 16 | 523 | 111 | 53 |

Em todas, nenhum id foi aplicado duas vezes e nenhum evento do dono antigo foi aceito após a transferência.

## Limites

- O canal modela atraso, perda, duplicação e reordenação simples; não modela largura de banda, MTU, fragmentação, confiabilidade do GameNetworkingSockets nem ordem por canal.
- A cerca é um modelo; a correspondência com época/geração do código da Stability e a transferência com confirmação e timeout (NET-02) continuam por fazer no C++.
- Sem snapshot, tombstone ou reconexão (NET-03/04) e sem baseline de desempenho (NET-05).
- Execução em jogo: NÃO RODADO.


## Revisão independente (2026-11-29) e ajustes

- Corrigido: o limite da fila agora vale também para a cópia duplicada (teste `test_queue_limit_holds_under_duplication`).
- Prova de handoff reforçada: `test_epoch_discipline_explicit_stale_and_new` exige que (a) todo evento aceito tenha a época vigente na entrega, (b) existam eventos da época antiga entregues depois da troca e todos rejeitados, (c) eventos da nova época sejam aplicados. 9 testes passam.
- A coluna "reordenados" mede **atraso extra injetado**, não ultrapassagem observada. Semântica de `disconnect(drop_in_flight=False)`: o que já está na fila continua sendo entregue por `advance`; não testada.
- `AuthorityFence`: `seen` é global e vitalício (unicidade global de `event_id` é precondição do modelo, sem retenção); o dono é um campo do evento, e o piloto em C++ deve vinculá-lo ao remetente real da conexão. Na contagem, duplicata tem precedência sobre época expirada, e época futura entra em "dono incorreto". Fixtures com n > 100000 podem colidir IDs regulares com os extras do dono antigo.
