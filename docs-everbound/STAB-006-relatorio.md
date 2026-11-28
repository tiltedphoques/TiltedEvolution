# STAB-006 · Auditoria defensiva do servidor

**Estado.** Seis defeitos confirmados por leitura do código atual em `everbound-dev`, HEAD `d3f9c4615b014134eab9d1a5295e3a744879faa7`, com `v1.8.4` como baseline do projeto e Skyrim 1.7.104 como alvo. Onde indicado, a observação de runtime ou um efeito mais amplo da auditoria continua **NÃO CONFIRMADO**. Os cinco patches são propostas e passaram na checagem de aplicação. Build e execução dos testes estão **NOT RUN**.

## A-18 · CONFIRMADO · Worker do ServerListService

- **Código.** `Code/server/Services/ServerListService.cpp:21–37,55–72,94–104` inicia um worker destacado no tick. O worker lê `World`, `PlayerManager::Count()`, o singleton e os campos de listagem; também acumula flags em `m_flags`. `Code/server/Game/PlayerManager.cpp:27–44,117` modifica e consulta o mesmo mapa. `Code/server/GameServer.cpp:194–201,226–230,538–551` limpa o singleton na destruição, grava `m_requestStop` em `Kill()` e lê o flag no tick.
- **Ordem da falha.** A thread do runner pode retirar um jogador enquanto a thread HTTP lê o mapa. Se o encerramento se sobrepõe ao worker, o worker pode acessar estado já destruído ou consultar um singleton nulo. A resposta HTTP 403 executa `Kill()` pela thread HTTP, concorrendo com a leitura no loop do runner. Dois workers também podem gravar `m_flags` se a execução do primeiro for suspensa durante o snapshot e retomada junto a outro agendamento. Os métodos de join/leave existem, mas o construtor atual conecta somente `UpdateEvent`. Frequência, ocorrência de UAF e tempo total de shutdown **NÃO CONFIRMADOS em runtime**. Os 30 s configurados são timeout de leitura HTTP, sem prova de limite total da operação.
- **Patch.** Copiar no loop principal todos os dados do anúncio, calcular flags a partir do snapshot e manter um único `std::future<bool>` de `std::async(std::launch::async, ...)`. O worker recebe dados por valor e devolve se houve 403. O tick processa o resultado com sondagem de zero segundos e chama `Kill()` na própria thread. A destruição pode esperar o HTTP em andamento; validar a duração de saída. Isso também retira o acesso concorrente a `m_requestStop` deste caminho. A política de listagem e TLS permanece no mesmo local e fora deste patch. [Patch A-18](patches/STAB-006-A18-server-list.patch) · [std::async no MSVC](https://learn.microsoft.com/en-us/cpp/standard-library/future-functions?view=msvc-170)

## A-19 · CONFIRMADO · Expiração e identidade dos convites

- **Código.** `Code/server/Game/Player.h:18–19,54` guarda a party no `Player`. `Code/server/Services/PartyService.cpp:73–98` percorre uma view ECS. A busca por `PartyComponent` em `Code/server` encontrou essa view e os acessos pelo jogador, sem inserção do componente em entidade. `Code/server/Components/PartyComponent.h:11–12` e `Code/server/Services/PartyService.cpp:272–278,289–302,327–344` mostram chave por ponteiro, prazo gravado e aceite que só verifica a existência da chave. `Code/server/GameServer.cpp:595,626` publica a saída antes de destruir o jogador.
- **Ordem da falha.** No mesmo loop, vence o prazo de um convite e a varredura deixa a entrada no objeto do destinatário. A leitura no aceite não compara com o relógio. Se o remetente sai enquanto o destinatário permanece, o mapa mantém um endereço expirado. O aceite busca um `Player` vivo pelo ID e compara chaves, então uma desreferência do ponteiro morto **NÃO foi confirmada**. A reutilização do endereço como identidade depende do alocador e **NÃO foi observada**.
- **Patch.** Varrer as parties pelo `PlayerManager`, chavear por `uint32_t PlayerId`, verificar prazo também no aceite, consumir convite aceito e limpar convites emitidos pelo jogador que desconecta. O campo de prazo e o formato de rede permanecem os mesmos. [Patch A-19/A-21](patches/STAB-006-A19-A21-party.patch)

## A-20 · CONFIRMADO · Identidade em InvalidOwners

- **Código.** `Code/server/Components/OwnerComponent.h:25–27` armazena `Vector<const Player*>`. `Code/server/Services/CharacterService.cpp:309–326,854–858,885–901` mostra gravação, limpeza para cadeias específicas e comparação por endereço. `Code/server/GameServer.cpp:607–626` agenda a transferência de entidades que ainda pertencem ao jogador desconectado. `Code/server/Game/PlayerManager.cpp:42–44` elimina seu objeto.
- **Ordem da falha.** Em um handoff, um jogador entra no histórico de candidatos recusados e a entidade passa a ter outro dono. A saída do jogador registrado no histórico não limpa a lista dessa entidade. Em uma avaliação posterior da mesma cadeia, um jogador novo com endereço reutilizado pode ser excluído indevidamente. A pesquisa encontrou comparação do endereço, sem desreferência de `InvalidOwners`. UAF por desreferência e reutilização de endereço em execução **NÃO CONFIRMADOS**.
- **Patch.** Armazenar e comparar o `PlayerId` dos candidatos. O gerador incrementa um contador de 32 bits e não devolve IDs quando um jogador sai (`Code/server/Game/Player.cpp:4–13`). Preservar as regras de limpeza, a seleção de dono e as mensagens. O eventual wrap do contador não é tratado neste patch. [Patch A-20](patches/STAB-006-A20-invalid-owner-ids.patch)

## A-21 · CONFIRMADO · Fronteira da party e remoção com iterador inválido

- **Código.** `Code/server/Services/PartyService.cpp:171–195` busca o alvo globalmente e verifica se o remetente lidera sua própria party. `347–380` resolve a party pelo `JoinedPartyId` do alvo e usa `erase(std::find(...))` sem verificar o fim.
- **Ordem da falha.** Com remetente e alvo em parties distintas, o teste de liderança pode aprovar uma operação e a remoção é feita no grupo do alvo. É um erro de autorização no loop do servidor. O `erase(end())` exige uma inconsistência adicional: o `JoinedPartyId` aponta para uma party ausente ou o jogador falta no vetor de membros. O primeiro erro, por si só, não estabelece essa inconsistência. A origem de um estado inconsistente por meio de uma sessão normal e o UB em runtime permanecem **NÃO CONFIRMADOS**.
- **Patch.** Exigir IDs de party iguais e que o remetente lidere a party existente. Na remoção, localizar a party via `find`, localizar o membro e limpar um `JoinedPartyId` órfão em vez de criar entrada vazia ou apagar `end()`. A remoção válida conserva a sucessão e as notificações atuais. [Patch A-19/A-21](patches/STAB-006-A19-A21-party.patch)

## A-22 · CONFIRMADO no iterador · Impacto nos chamadores atuais NÃO CONFIRMADO

- **Código.** `Code/server/Game/OwnerView.h:9–24,66–86` retorna o primeiro elemento bruto em `begin()` e só filtra depois do primeiro incremento. `find()` valida o dono. A busca por `OwnerView` encontrou três instâncias em `Code/server/Services/CharacterService.cpp:373,424,458`. Todas consultam por `find()` (`385,432,464`).
- **Ordem da falha.** Em uma iteração por intervalo, o primeiro elemento bruto pode pertencer a outro jogador e ser consumido antes de `operator++`. Se não houver nenhum dono correspondente, uma view bruta não vazia ainda pode render um primeiro item. Esse erro é sequencial. Um caminho em produção que itere a view dessa forma **NÃO foi encontrado**.
- **Patch.** Aplicar a mesma busca do próximo dono válido na construção e após incremento, com verificação de fim antes da leitura. [Patch A-22](patches/STAB-006-A22-owner-view.patch)

## A-30 · CONFIRMADO · Handle em EOF do console

- **Código.** `Code/server_runner/DediRunner.cpp:96–104,138–165` recebe um ponteiro do stream e, no ramo EOF, passa `&apStream` a `uv_close`. Esse endereço pertence à variável local do callback, enquanto o handle usado em `uv_read_start` é `m_tty`. O loop libuv é conduzido pelo próprio runner.
- **Ordem da falha.** Ao processar um EOF de stdin, libuv recebe o endereço da variável que contém o ponteiro e pode interpretar ou modificar memória que não integra o objeto `uv_tty_t`. Comportamento indefinido confirmado pelo tipo e pelo contrato do handle. Entrega do EOF por plataforma e crash em execução **NÃO CONFIRMADOS**. O retorno de `uv_loop_close` no destrutor (`49–54`) também é ignorado; drenar handles no teardown geral é uma questão separada.
- **Patch.** Converter `apStream` diretamente para `uv_handle_t*`. [Patch A-30](patches/STAB-006-A30-stdin-eof.patch) · [Contrato de handle do libuv](https://docs.libuv.org/en/v1.x/handle.html#c.uv_close) · [Fechamento do loop](https://docs.libuv.org/en/v1.x/loop.html#c.uv_loop_close)

## Validação pendente

O `testlab/headless/main.cpp` atual tem autenticação, processamento de respostas e restrição ao loopback (`121,134–138,236–258,284`), sem comandos de party/ownership ou acesso ao stdin do runner. A tabela descreve testes de invariantes para as correções. Nenhum modo de teste foi implementado ou executado nesta etapa.

| Achado | Teste de regressão sugerido |
| --- | --- |
| A-18 | Teste de serviço com transporte HTTP substituído por fixture. Verificar snapshot por valor, uma operação em andamento, entrega de resultado à thread do loop e saída sem acesso ao World em teardown. O headless atual só pode fazer um smoke normal de conectividade. |
| A-19 / A-21 | Headless precisa de um modo de fluxo normal de party e observação de `NotifyPartyInvite`, `NotifyPartyJoined`, `NotifyPartyInfo` e `NotifyPartyLeft`. Verificar convites válidos e operações autorizadas. Em fixture local de serviço com relógio controlado, verificar expiração no limite e remoção na desconexão. Validar a autorização entre grupos e a consistência do vetor diretamente na fixture de estado. |
| A-20 | Fixture local de ownership com duas sessões distintas, histórico de candidatos, handoff e um jogador posterior com ID diferente. Confirmar que a exclusão acompanha o ID e preserva as regras da cadeia. O headless atual não cria o estado de atores exigido. |
| A-22 | Teste unitário com registry vazio, nenhum dono correspondente, dono correspondente após o primeiro item e múltiplos donos intercalados. Verificar que `find()` continua exato. Não há chamador headless para o iterador. |
| A-30 | Teste unitário do callback com um stream de fixture e verificação de que o fechamento recebe o mesmo handle. A exposição é local ao console, fora do transporte de jogo. |

## Evidência executada

- Leitura de `CLAUDE.md`, `docs/PROGRESS.md`, backlog, auditoria atual e notas originais no vault. A triagem local `EVB-FND-03-fix-sha-check.md` registra o PR #932 para ownership e inventário. Esse bloco tem mudanças além do A-20 e seu possível backport fica separado em STAB-017.
- Criei diffs de contexto unificado a partir do texto atual. `git --no-optional-locks apply --check -- <patch>` retornou **0** para cada patch. A checagem dos cinco patches no mesmo comando também retornou **0**. Esse comando verifica o contexto no working tree sem aplicar.
- Build, link, execução do dedicado, headless, fixtures runtime e jogo **NOT RUN**. Somente os artefatos de revisão foram gravados no repo.
