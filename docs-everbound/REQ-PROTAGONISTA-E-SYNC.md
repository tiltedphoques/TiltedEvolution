---
tipo: requisitos
projeto: Skyrim-EverBound
status: em-validacao
data: 2026-11-29
fonte: pedido do dono (mensagem na sessão de 2026-11-29)
---
# Requisitos do dono: modo protagonista e sincronização (provisório)

Ideias e requisitos pedidos pelo dono. **Nenhum item foi verificado em jogo.** Não são decisões aprovadas de arquitetura além do que está marcado "feito offline".

| # | Requisito | Estado |
| --- | --- | --- |
| R1 | Host é o **protagonista**; convidados agem como **companions**: não conversam com NPCs de quest, só comprar/vender; não progridem a história sozinhos | **Parcial.** Servidor: `Gameplay:bProtagonistMode` (padrão desligado) descarta atualização de quest de convidado e repassa a do líder. Testado offline (loopback, 2 testes). **Falta o lado cliente**: bloquear diálogo com NPC de quest e permitir loja/comércio. Só verificável em jogo |
| R2 | Melhorar a sincronização de missões entre jogadores | Não iniciado além do R1. Baseline: dedupe de estágios por grupo já existe (`QuestService`) |
| R3 | Corrigir a sincronização de **baús** (pegar sem duplicar nem sumir) | **Parcial (servidor+cliente, offline).** `OperationId` em `RequestInventoryChanges`: o servidor descarta repetição do mesmo id por jogador (janela de 1024). Testado em loopback: o mesmo -10 enviado duas vezes dá 90 com id e 80 sem id (legado). Cliente passa a numerar cada troca (compilado, não testado em jogo). Falta: disputa de loot simultâneo e perda (sumiço). Histórico: Achado: o servidor aplica o mesmo delta duas vezes (sem idempotência). Ver `EVB-INV-transacao-inventario.md` e `EVB-INV-fixtures-resultados.md`. Exige mudança de protocolo versionada |
| R4 | **Animation fix**: clientes não bugarem animações | Não iniciado. Já mitigado só no servidor: `ApplyDiff` endurecido contra dados forjados (não é correção de animação em jogo) |
| R5 | Missões **misc** (entregar itens etc.) bugam entre jogadores | Não iniciado. `bEnableMiscQuestSync` continua experimental e desligado por padrão; tipos 0 e 6 são ignorados sem ele |

## O que foi feito (R1, servidor)

- `Code/server/Services/QuestService.cpp`: com `bProtagonistMode` ligado, `RequestQuestUpdate` de jogador que está em grupo e **não** é líder é descartado antes de tocar o log de quests ou o grupo (`Protagonist mode: ignored quest update from guest ...`). Jogador fora de grupo não é afetado. Padrão desligado: comportamento inalterado.
- Teste: `testlab/tests/test_protagonist_mode.py` (2 casos, passam): modo padrão sincroniza nos dois sentidos; modo protagonista ignora o convidado e mantém o líder. Cliente headless: modo `quest-sync` (líder cria o grupo; auto party join adiciona o convidado).

## Limites e riscos

- **Decisão do dono (2026-11-29): o líder é o host.** O código trata o líder do grupo como protagonista. O líder é quem cria o grupo; para o host ser o líder, ele precisa criar o grupo primeiro (ou a mudança de líder precisa ser usada). Não verificado em jogo.
- O gate só vale para quests que passam pelo servidor. Progressão por script local do convidado (Papyrus) pode divergir: não verificado.
- Descartar no servidor não impede o cliente do convidado de avançar localmente; **bloquear no cliente (diálogo e gatilhos) é o que falta**.
- Pendente em jogo: P04-1 (ver `PENDENTE-INGAME.md`).

## Proposta para o lado cliente do R1 (NÃO implementada; só verificável em jogo)

Objetivo: o convidado (não líder) não conversa com NPC de quest nem avança a história; compra e vende normalmente.

1. **Como o cliente sabe o modo.** Não acrescentar campo no meio de `ServerSettings` (fica no meio de `AuthenticationResponse` e desloca os campos seguintes). Usar um bit de capacidade informativo no campo final `Capabilities` da resposta (ex.: `kCapProtagonistMode = 1<<1`, ligado pelo servidor quando `bProtagonistMode` está ativo, fora da interseção). Alternativa: mensagem própria de configuração.
2. **Como sabe que é convidado.** Já existe `NotifyPartyJoined`/informação de grupo no cliente com `LeaderPlayerId`; convidado = está em grupo e o id local ≠ líder.
3. **Onde bloquear.** Candidato: `Code/client/Games/Misc/MenuTopicManager.cpp` (tópicos de diálogo), com permissão explícita para o menu de barter/serviços. Alternativa: na ativação de NPC. Risco: NPC de quest que também é mercador; tópicos compartilhados; scripts Papyrus que avançam quest sem diálogo.
4. **Camada de defesa.** O servidor já descarta a atualização do convidado (feito). O bloqueio no cliente evita o efeito local divergente (convidado vê a quest avançar só para ele).
5. **Teste.** P04-1 a P04-3. Exige jogo: sem teste automático do motor.

Decisão necessária do dono antes de implementar: o convidado pode **ouvir** o diálogo do host (cena compartilhada) ou fica totalmente fora de cutscenes de quest?

## Animation fix (R4) e quests misc (R5)

Sem causa identificada ainda; os dois dependem de reprodução em jogo (log de `RequestActionEvents`/`NotifyActionEvents` para animação; `bEnableMiscQuestSync` e tipos 0/6 para misc). Passo útil agora: na sessão com o amigo, anotar horário e o NPC/quest/animação específicos, para localizar o trecho no log.

## Decisão e análise do bloqueio de diálogo (2026-11-29)

- **Decisão do dono:** o convidado **pode ouvir** o diálogo do host (cena compartilhada). O bloqueio é sobre o convidado **iniciar/escolher** diálogo de quest, não sobre assistir.
- **Análise do gancho existente:** `HookPlayDialogueOption` (`Code/client/Games/Misc/MenuTopicManager.cpp`, ID 35269) roda quando o jogador escolhe uma opção. Bloquear ali **todas** as opções do convidado impediria também a opção de comércio ("trocar"), que é uma opção de diálogo comum. Distinguir opção de comércio de opção de quest exige ler o `TESTopicInfo`/ligação com quest da opção, o que não está validado.
- **Proposta, em duas etapas (não implementada):**
  1. **Só registro:** em modo protagonista, no convidado, logar cada opção escolhida (orador, texto, tópico, se há quest ligada). Sem bloquear. A sessão com o amigo gera os dados reais.
  2. **Bloqueio com exceção:** com os dados, bloquear só opções com quest ligada e liberar barter/serviços.
- Antes disso, o cliente precisa saber que o modo está ligado e quem é o líder (bit de capacidade, ver acima). Nenhum código disso foi escrito.


## Comércio e seleção de diálogo em Skyrim SE 1.7.104

O chamador de UI em VA 0x14092AB70 chama a seleção (ID 35269) e segue diretamente para 0x1405EFB90. Nesta segunda rotina, o jogo lê o nó selecionado em MenuTopicManager +0x18 e usa os dados desse nó. Se o detour apenas retornar falso, o chamador ainda pode consumir uma seleção anterior. O relatório está em testlab/reports/dialogue-commit.txt.

Para a sessão com dois jogadores, há referências offline para comparar a escolha registrada com a opção real. A tabela associa o script mencionado no VMAD do registro INFO ao tópico DIAL que contém esse registro no Skyrim.esm local. Os quatro arquivos PEX correspondentes em Skyrim - Misc.bsa contêm o símbolo ShowBarterMenu.

| Tópico DIAL | ID do tópico | IDs INFO de amostra |
| --- | --- | --- |
| OfferServicesTopic | 0007F6BB | 0008069D, 000A9634 |
| CWMerchantsVendorViewBranchTopic | 00024847 | 00024849 |
| DialogueWinterholdCollegeEnthirVendorFGResponse2 | 0006BC28 | 0006BC2E |

Conferir a abertura do comércio no convidado e comparar com uma opção de missão do mesmo NPC. Repetir depois de selecionar uma fala diferente para detectar reutilização da seleção anterior. A presença do símbolo no PEX identifica amostras para QA. A classificação das opções no cliente ainda precisa do vínculo entre a escolha em memória e os registros INFO/DIAL e da observação em jogo.


### Alteração de modo com cliente conectado

O servidor dedicado isolado aceitou `/set Gameplay:bProtagonistMode true` e depois `false`. Um cliente headless autenticado com modo 0 recebeu `NotifySettingsChange` com 1 e 0 na mesma conexão. O cenário entrou em `testlab/tests/test_protagonist_mode.py`; os três casos passaram em 38,75 s. A DLL do servidor em `bin-dialogue-a7b4937d64c9` foi atualizada e comparada por SHA-256 com o build. Evidência local: `testlab/reports/protagonist-toggle-1795980667045876900/client.log`. A interação com NPC de missão e comércio continua pendente no Skyrim.
