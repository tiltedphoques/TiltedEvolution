---
tipo: analise
projeto: Skyrim-EverBound
status: em-validacao
data: 2026-11-29
fonte: logs da rodada 1 com amigo (D:\projetos\skyrimeverbound\testeamigo) + comentarios dos dois jogadores
---
# Rodada 1 com amigo: análise dos logs (2026-11-29)

Logs: cliente do jogador 1 (19:44–21:13), cliente do jogador 2 (20:12–21:15) e servidor (19:45–21:13, nível debug). Conexão e servidor estáveis: 0 erros no servidor, aviso de encerramento recebido. **Tudo abaixo é leitura de log; as causas são hipóteses até haver teste.** Nada foi corrigido ainda.

## Relatos × evidência
| Relato | O que o log mostra | Hipótese (não confirmada) |
|---|---|---|
| Dragão da Dragon Rising não apareceu | Mirmulnir (form 5A6CA) foi carregado por cada cliente às 20:26 e 20:35 e **o servidor nunca o atribuiu**. Só às 21:12:07 o jogador 2 o capturou e o servidor o atribuiu (id 1000AE, dono jogador 2). No jogador 1 aparece `Disabled actor is being re-enabled: 5A6CA` às 21:12:09, seguido de pedido de posse | O dragão é criado/ativado por script de quest e começa desativado. A sincronização o reativa ou o cria em momentos diferentes nos dois clientes; o dono (quem rodou o script) e o outro divergem. Relacionado a quest misc e a protagonista |
| NPCs duplicados (soldados) ao sair e voltar da cidade | 21:08:33: o jogador 1 faz ~30 `Spawn Actor` de soldados no mesmo milissegundo (carga de célula). Em 21:08:35 o servidor transfere ~20 atores do jogador 1 para o 2 por `owner relinquished control`. Às 21:11:52 o servidor destrói 11 atores com `no eligible owner remains` e logo depois ambos clientes registram `already spawned` | Atores de cena de quest são recriados pelo jogo em cada cliente ao recarregar a célula, enquanto o servidor ainda guarda a cópia anterior (ou a destrói e recria). O ciclo destruir/recriar de atores sem dono elegível gera cópias. Precisa de teste dirigido |
| NPC sentado no ar depois que o jogador 2 saiu do interior (20:33) | Troca de dono em lote quando alguém sai da célula (muitos `Transferred ownership ... owner relinquished control`) | Pose/mobília do NPC é local do dono anterior; o novo dono não recebe o estado de "sentado" |
| Draugr sem arma / spawnam deitados-mortos / objetos na mão faltando | Spawns por solicitação (`CharacterSpawnRequest`) com muitos `Setting inventory for actor` e avisos de `Leveled pick ... without an original leveled base, keeping local base`; alguns `Failed to retrieve Actor ... possibly missing mod` (ex.: 105A2A, 105A22, 105985, 105981, 977F6, 1EBF6) | Equipamento chega depois do spawn e não é reaplicado; atores de DLC/CC com ids que um dos lados não resolve (listas de mods diferentes: um cliente sem os CC) |
| Jogador 2 correndo parado ao entrar em interior depois do 1 (20:30) | Ver abaixo: transferências de posse e spawns em rajada | Mesmo ciclo de posse; animação não corrigida |
| XP em grupo e dano do jogador 2 | Sem linha de log específica encontrada | Não investigado |

## Números úteis
- `Character with remote id X is already spawned`: 234+ vezes no jogador 1 e 750+ no jogador 2. O servidor reenvia o pedido de spawn de atores já existentes; o cliente ignora. Ruído, mas indica reenvio excessivo.
- `Failed to retrieve Actor`: ~11 vezes no jogador 1 e 8 no jogador 2, incluindo `Actor 0` (formulário vazio).
- `Declined ownership ... because the actor is not ready`: 18 no jogador 1.
- `wrong_password` 2 vezes no início (senha digitada errada).
- Lista de mods diferente entre os dois jogadores (o jogador 2 carrega os CC ccBGSSSE001/025/037, ccQDRSSE001 e _ResourcePack).

## Próximos passos propostos (nenhum feito)
1. Alinhar a lista de mods (mesmos CC nos dois) e repetir Golden Claw: separa falha de mod ausente de bug de sincronização.
2. Investigar o par `owner relinquished control` + `no eligible owner remains` (destruição/recriação) para os soldados duplicados.
3. Investigar a reativação de ator desativado (`Disabled actor is being re-enabled`) para o dragão.
4. Reaplicar equipamento após o spawn remoto (armas de draugr/NPC).

## Achados adicionais (2026-11-29, leitura de código + logs)
- **Dragão (Mirmulnir, form 5A6CA):** às 21:12:07 o jogador 2 registrou o dragão e o servidor o atribuiu a ele. 70 ms depois o servidor transferiu o dono para o jogador 1 (`party leader claim`, época 1→2). No jogador 1 o cliente reativou o dragão (`Disabled actor is being re-enabled`, `CharacterService.cpp:623`) e aplicou o 3D. Depois disso o jogador 2 só registra recargas (21:12:57, 21:13:02). O log prova que o dragão existiu e foi ativado no jogador 1; não prova por que ele não foi visto (posição? `MoveTo(PlayerCharacter::Get()->parentCell, Position)` usa a célula atual do jogador local, não a do dono).
- **Reativação forçada:** o spawn remoto reativa qualquer ator desativado, inclusive atores que o script da quest mantém desativados de propósito (como o dragão).
- **Ao morrer (20:44:25, jogador 1, actors 380B5/380B9/380B3):** o dono envia, para cada inimigo, `item F +N` (ouro), `equipment request` da arma e `item arma -1`. A arma sai do inventário do cadáver na hora da morte (queda da arma equipada). O jogador 2 não registra nada nessa janela; não há log para dizer onde a segunda arma surge.
- **Mods:** `Failed to retrieve Actor 0` confirma ator de plugin que um dos lados não tem (CC do jogador 2).
- **Disputa de dono:** o jogador 1 envia a reivindicação duas vezes (21:12:09.413), a segunda é rejeitada por época obsoleta. Inofensivo.

## Causa provável principal (log do servidor)
O modo protagonista estava **ligado** na rodada 1: 191 linhas `Protagonist mode: ignored quest update from guest player 2`. O servidor descartava o avanço do convidado, mas o cliente dele continuava rodando os scripts. Na Dragon Rising (quest 2610C) os estágios 50/48, 55 e 60 aparecem primeiro no jogador 2 (21:10:29, 21:11:55, 21:12:07) e só depois no jogador 1 (21:10:34, 21:11:59, 21:12:11), por script próprio. Dois clientes executando a mesma cena criam cada um seus soldados e seu dragão, o que explica soldados duplicados e o dragão fora de lugar; dois corpos do mesmo inimigo também explicariam "duas armas" no chão. **Correção aplicada:** protagonista e quests misc desligados no pacote (o padrão do servidor já é desligado). O bloqueio no cliente continua sendo pré-requisito para reativar o modo.


> **Correção (2026-11-29, mais tarde):** a "correção aplicada" acima (desligar protagonista e misc no pacote) foi **revertida** para protagonista: o Modo Protagonista é requisito e permanece ligado. A causa real e o plano estão em `EVB-RODADA1-5-DEFEITOS.md`.
