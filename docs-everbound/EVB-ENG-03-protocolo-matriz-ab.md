# EVB-ENG-03 · Protocolo da matriz A/B (QA2-ENG-02)

Mesmo runtime (Skyrim SE 1.7.104.0), mesmo perfil descartável `EverboundQATest`, mesmo servidor local na porta 29080 sem senha, dois clientes por variante. Backup verificado antes e depois de cada variante (`saves_guard.py verify`).

## Variantes

| Id | Launcher (SHA-256) | Servidor | Seleção |
|---|---|---|---|
| V0 · baseline | `bin-v184/SkyrimTogether.exe` `989230be…b592` (tag v1.8.4) | `bin-v184` | n/a |
| V1 · legado | `bin-preflightlog/SkyrimTogether.exe` `bf989942…e5a8` (preflight, verificação pós-attach, log de proveniência e pilha de equip) | build atual | sem `TP_ENGINEBRIDGE_EQUIPMENT` |
| V2 · piloto | mesmo launcher de V1 | build atual | `TP_ENGINEBRIDGE_EQUIPMENT=1` (`-EquipmentPilot`) |

## Entrada no save de teste

Em cada cliente, abrir o console e usar `coc qasmoke` para entrar direto na sala de teste (save limpo). Todos os passos partem dali.

## Roteiro (idêntico nas três)

Cada passo é feito pelo dono nos dois clientes (A e B), com ator de jogador local. Marcar o horário de início de cada passo no chat para correlacionar com logs.

| Passo | Ação | Observável esperado |
|---|---|---|
| S1 equipamento | A equipa e desequipa 3 itens; depois B faz o mesmo. Reequipa tudo. | Equip/unequip aparece no ator remoto do outro cliente, nos dois sentidos |
| S2 inventário | A retira 7 itens distintos de um contêiner e depois solta-os; B observa | Deltas +1 e -1 aplicados no remoto, sem equip espúrio |
| S3 reconexão | B desconecta pelo overlay e reconecta | Novo ator remoto, equipamento atual replicado |
| S4 transição de célula | A atravessa uma porta (ou `coc` para outra célula) e volta | Ator remoto de A some e reaparece em B; sem crash |
| S5 mudança de posse | A deixa a área de um NPC que B ainda vê; B passa a ser dono | Sem eventos de equip/inventário aplicados com dono antigo |
| S6 despawn | Mata ou afasta um NPC que tem equipamento | Sem equip em ator destruído, sem crash |
| S7 shutdown | Com A e B conectados, o supervisor envia `/quit` ao servidor; depois fecho os clientes | Código 0 no servidor, sem dump, tempo até o cliente notar |
| Desempenho | `round.py` amostra CPU/RSS/threads de servidor e clientes durante toda a variante | Mesma janela de tempo e mesmo roteiro; comparar medianas, sem veredito de frame time |

Frame time e crashes por duração só são comparáveis com a mesma duração e o mesmo roteiro; registrar duração real de cada variante.

## Registro por variante

Pasta `testlab/reports/engine-qa-v02a/matriz/<V0|V1|V2>/` com `round.json`, `logscan.md`, saída do servidor e recortes de log dos passos. Resultado de cada passo: `PASS`, `FAIL`, `BLOCKED` ou `NOT_RUN`, com o que foi exercitado e o que foi observado.
