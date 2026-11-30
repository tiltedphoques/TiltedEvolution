# Pendências de teste em jogo (acumulado)

Tudo que foi implementado ou analisado offline e **ainda não foi verificado em jogo**. Nenhum item abaixo está validado. Para qualquer teste: abrir o console em cada cliente e usar `coc qasmoke` (sala de teste, save limpo). Ordem: marcar o item, rodar, registrar PASS/FAIL/BLOCKED com o log. Ver [operação do QA](../../QA-OPERACAO-TESTES.md) no Obsidian e o [protocolo A/B](EVB-ENG-03-protocolo-matriz-ab.md).

## v0.2 Engine (gate aberto)

| Id | O que rodar | Esperado | Estado |
|---|---|---|---|
| P02-1 | V2 (piloto, `-EquipmentPilot`) com o roteiro S1–S6 do protocolo, 2 clientes, 10 min | equip/unequip nos dois sentidos, deltas de inventário, reconexão do B, célula, posse, despawn; `equip_stack` no log | NÃO RODADO (V2 abriu sem jogadores) |
| P02-2 | Attach negativo: launcher `bin-attachneg` (`TP_EVB_ATTACH_TEST_FAIL_ID=38934`) | log `attach verification failed` + saída com código 4, sem jogo | NÃO RODADO |
| P02-3 | Mesmo roteiro e mesma duração em V0, V1, V2 para desempenho comparável | CPU/RSS e frame time comparáveis | V0 ~10 min, V1 ~5 min: não equivalentes |
| P02-4 | Servidor `/quit` com jogadores: investigar código 0xC000013A visto na V2 | código 0 e cliente avisado | anomalia sem causa |
| P02-5 | Cadáver girando no mesmo lugar (STAB-026/027), visto também no baseline | corpo parado, loot no mesmo lugar | aberto |

## Itens por marco (preenchidos conforme a entrega offline)

Cada seção abaixo é acrescentada quando o marco tem código ou análise pronta. Estado inicial de todos: **implementado/analisado, não verificado em jogo**.

### v0.3 Network
| Id | O que rodar em jogo | Esperado | Estado |
|---|---|---|---|
| P03-1 | Cliente com `Version` diferente do servidor tenta conectar | mensagem de recusa clara, sem crash do cliente | analisado (N1), não rodado |
| P03-2 | Conectar um cliente real (launcher do build atual) ao servidor atual e ver `protocol 1 capabilities 0x0` no log do servidor | conexão normal; linha de protocolo presente | fase (a) implementada, só testada com o cliente headless |
| P03-3 | Sessão de 2 clientes de ~10 min com movimento, combate e animações | sincronização de animações igual à da V1; nenhum `Couldn't parse` ou queda do servidor | correção de `ApplyDiff`/`ReadBoundedString` não verificada em jogo |
| P03-4 | Login, chat, diálogo, legendas, lista de mods e jogadores | strings chegam íntegras (usam `ReadBoundedString`) | não rodado |
| P03-5 | Cliente com lista longa de mods (muitos plugins) conecta | autenticação aceita, nomes completos | não rodado |
| P03-6 | Dois clientes reais conectados; dar `/quit` no servidor | cada cliente mostra "The server is shutting down." no chat e registra o aviso, sem esperar o timeout de ~10 s | implementado (ADR-0012 fase a2), não rodado em jogo |
| P03-7 | Conectar um cliente real e ler o log do servidor | linha `capabilities 0x1 negotiated 0x1` | implementado, só testado com o cliente headless |

### v0.4/0.5 Modo protagonista (R1)
| Id | O que rodar em jogo | Esperado | Estado |
| --- | --- | --- | --- |
| P04-1 | Servidor com `Gameplay:bProtagonistMode=true`; host cria o grupo, convidado entra. O convidado avança uma quest (fala com NPC de quest) | servidor loga `Protagonist mode: ignored quest update from guest`; a quest do host não muda | servidor testado offline; **cliente ainda sem bloqueio de diálogo** |
| P04-2 | O host avança a mesma quest | o convidado recebe a atualização | não rodado |
| P04-3 | O convidado compra e vende com mercador | funciona normalmente | não rodado |

### Baús / inventário (R3)
| Id | O que rodar em jogo | Esperado | Estado |
| --- | --- | --- | --- |
| P-INV-1 | Dois jogadores no mesmo baú: um pega itens; conferir a tela do outro | itens somem nos dois, sem duplicar | não rodado |
| P-INV-2 | Dois pegam o mesmo item ao mesmo tempo | só um fica com ele | não rodado |
| P-INV-3 | Pegar e soltar rápido, várias vezes; depois desconectar e reconectar | contagem igual nos dois lados | não rodado |
| P-INV-4 | Log do servidor | sem `Ignored duplicate inventory operation` em uso normal (aparece só se houver reenvio) | não rodado |
