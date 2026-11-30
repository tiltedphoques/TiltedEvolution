# EVB-NET-01 · Achados de robustez do protocolo (2026-11-29)

Complementa o [catálogo gerado](EVB-NET-01-catalogo-protocolo.md). **Verificação offline**: testes automáticos sobre as fábricas reais de mensagens, sem jogo. Nada aqui foi exercitado em jogo.

## Método

`Code/tests/protocol_robustness.cpp` (TPTests) alimenta `ClientMessageFactory` e `ServerMessageFactory` com pacotes aleatórios de 0 a 192 bytes por opcode, com seed fixa (`EVB_FUZZ_SEED`, `EVB_FUZZ_ROUNDS`, `EVB_FUZZ_TRACE`). Um crash, travamento ou alocação sem limite derruba o processo de teste. Depuração da pilha com `cdb`.

## Defeitos encontrados e corrigidos

| Id | Defeito | Causa | Alcance | Correção |
|---|---|---|---|---|
| N5a | `RequestActionEvents` com tamanhos forjados derrubava o processo | `AnimationVariables::ApplyDiff` usava três VarInts do pacote em `assign()` e `vector<bool>(n)`. `bad_alloc` dentro de função `noexcept` chama `std::terminate`. Havia também leitura além do fim da string do bitmap. | **Servidor** (qualquer cliente autenticado), **confirmado em rede real no v1.8.4**, e cliente | Validar contagens contra os bits restantes e o tamanho do bitmap **antes** de alterar estado; pacote inválido é descartado |
| N5b | Mais de 511 facções derrubava o processo | `Factions::Deserialize` fazia `throw std::runtime_error` em caminho `noexcept` | Reproduzido só no decodificador isolado (fuzz); **não** testado em rede real | Contagem fora da faixa descarta as listas, sem lançar exceção |
| N5c | Tamanho de string forjado | `Serialization::ReadString` (biblioteca) faz `resize` para o tamanho do pacote antes de ler. 26 pontos de uso, incluindo `AuthenticationRequest`, **antes da autenticação**. | Servidor, sem autenticação | `ReadBoundedString` (em `ReadCount.h`) limita ao que resta do pacote. Aplicado em todos os 26 pontos. Formato idêntico, incluindo alinhamento ao byte, verificado em todos os deslocamentos de bit. |

Nota (corrigida): o N5c **não foi reproduzido como crash remoto** contra um servidor real. A falha existe no decodificador isolado (teste de unidade), mas 90 deslocamentos de campo forjado em um `AuthenticationRequest` real não derrubaram o servidor v1.8.4. Possível explicação não verificada: o transporte ou outro limite descarta o pacote antes. Mantida a correção como endurecimento, **sem** classificar como P0.

## Verificação contra servidor real (loopback, sem jogo)

`testlab/scripts/net_forge.py` sobe um servidor dedicado isolado e usa o cliente headless (`testlab/headless`, modos `forge-anim` e `forge-auth`) para enviar pacotes forjados. Resultados em `testlab/reports/net-forge/`:

| Servidor | Casos | Mortes | Detalhe |
|---|---:|---:|---|
| v1.8.4 (baseline, `bin-v184`) | 93 | **1** | `forge-anim`: um `RequestActionEvents` com 2^35 booleanos derrubou o servidor (`0xC0000005`) estando autenticado. Controles válidos antes e depois aceitos. |
| Build atual | 93 | 0 | mesmos casos; controles aceitos |

Cobertura: 1 caso `forge-anim` + 90 offsets de `forge-auth` (5 bytes forjados em cada posição do corpo do `AuthenticationRequest`) + 2 controles. **Limite:** o `forge-auth` só forja um tipo de valor (varint ~2^35) em um tipo de mensagem. Regressão automatizada: `testlab/tests/test_protocol_forge.py` (8 casos, passam).

## Verificação offline

- Antes: o fuzz terminava com `0xC0000409` no primeiro pacote do opcode 51 e depois em `Factions`.
- Depois: 5 seeds x 15.000 rodadas, nas duas fábricas (~8 milhões de pacotes), 0 falhas. Suíte TPTests: 9 casos passam; 1 falha **esperada** (N2). `xmake -y` OK. TestLab 23 passed, 2 skipped. Console_Tests e Resources_Tests passam.
- Round-trip de todas as mensagens existentes inalterado: **o formato de rede não mudou**; só o tratamento de dados inválidos.

## Aberto

| Id | Achado | Estado |
|---|---|---|
| N1 | Versão por igualdade de string (`BUILD_COMMIT`) | ADR-0012 proposto |
| N2 | Pacote truncado é aceito com campos zerados: 11 de 11 truncamentos aceitos em `ActivateRequest` | Teste `mayfail` registra; exige sinalizar leitura incompleta (ADR-0012). Ver análise abaixo. |
| N6 | Confiabilidade só por default | informativo |
| N7 | O fuzz usa dados aleatórios; não cobre mensagens estruturadas válidas com um campo forjado (por exemplo um `Map` com chaves repetidas). Feito offline em 2026-11-29: `MutateFactory` em `Code/tests/protocol_robustness.cpp` muta mensagens serializadas válidas (7,7 M decodificações, 0 falhas); campos semânticos forjados (ex.: chaves repetidas) seguem sem cobertura específica. | parcial |

## N2: por que o truncamento não é detectável por adaptador (2026-11-29)

Sonda em TPTests (removida depois): num `Buffer::Reader` sobre 2 bytes, `ReadBits(12)` retorna `true` (posição 12); `ReadBits(8)` e `ReadBits(16)` retornam `false` e a posição **permanece 12**. Uma leitura além do fim falha sem avançar e sem registrar estado. Como cada `DeserializeRaw` ignora o retorno, a posição final não distingue pacote truncado de pacote válido com bytes sobrando.

- Detecção externa por adaptador no `Extract`: **não é possível** sem alterar cada `DeserializeRaw` (mais de 100 mensagens) para checar os retornos.
- Reserializar a mensagem decodificada e comparar o tamanho com a posição do leitor foi **descartado**: custo extra de serialização no caminho quente de todo pacote, e rejeitaria pacotes legados sem os campos finais opcionais (ADR-0012 fase (a)), quebrando a tolerância.
- Caminho que sobra: introduzir um indicador de falha de leitura por mensagem (ou envoltório de `Reader` local) e migrar as mensagens gradualmente. Não implementado; o teste `mayfail` continua falhando de propósito.

## Pendente em jogo

Ver [PENDENTE-INGAME](PENDENTE-INGAME.md) P03-3 a P03-5: a correção altera o caminho de decodificação de todas as mensagens com string e das animações.

## Revisão independente do diff (Luna, Maestri, estática, 2026-11-29)

| Achado | Tratamento |
| --- | --- |
| `Factions.cpp`: a máscara `& 0x1FF` do `extraCount` tornava a checagem `> 0x1FF` inalcançável (preexistente); contagem forjada desalinhava o parser | **Corrigido** (máscara removida; contagem fora da faixa descarta as listas). Pendente: recompilar e rodar fuzz |
| `ReadBoundedString` devolve string vazia sem sinalizar erro; a mensagem parcial é entregue | **Aberto**, mesma causa do N2 (sem sinalização de leitura incompleta por mensagem). Mitigação é só de alocação |
| `AnimationVariables::ApplyDiff` não valida a disponibilidade dos payloads int/float antes de aplicar os booleanos; diff truncado pode deixar estado parcial | **Aberto**, depende do mesmo N2 |
| Teste "Truncated packet is rejected" é `[!mayfail]` e não reprova a suíte | Intencional, registra o N2 |
| Teste do aviso não cobre integração de envio/flush | Coberto separadamente pelo teste de TestLab com cliente headless (aviso recebido). Entrega real em jogo: P03-6 |
Não auditado pela revisão: EngineBridge (hooks, ABI, runtime).

Nota de autoria: a revisão da Luna foi estritamente somente leitura. A mudança em `Code/encoding/Structs/Factions.cpp` (remoção da máscara `& 0x1FF`) foi feita por Claude Code #2, não pela revisora, após ler o achado. Compilada e verificada depois: TPTests 13 passam + 1 falha esperada (N2), fuzz a 15.000 rodadas sem falhas novas, TestLab completo ao final. O dono pode reverter com `git diff`/`git checkout -p` nesse arquivo.
