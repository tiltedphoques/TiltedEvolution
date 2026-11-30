# ADR-0013: Persistência, checkpoints e recuperação de campanha

**Status: PROPOSTO — NÃO APROVADO.** Este documento registra opções e um desenho candidato para avaliação; não autoriza implementação nem promete durabilidade. O ROADMAP exige necessidade medida e ADR aprovado antes de introduzir um novo formato de persistência. A decisão de aprovar, alterar ou rejeitar a proposta pertence ao dono do projeto.

- Data: 2026-11-29
- Escopo: estado lógico compartilhado mantido pelo servidor dedicado e sua relação com os saves locais dos clientes.
- Não é objetivo: substituir, editar, interpretar ou sincronizar arbitrariamente saves Skyrim `.ess`.
- Pré-requisitos de marco: semântica de quests (0.5) e de combate/inventário (0.6), conforme `ROADMAP.md`.
- Relações: `docs-everbound/PLANO-OFFLINE-ATE-1.0.md` item 5; proposta de especificação de persistência no vault; futura implementação, se aprovada, no servidor.

## Contexto observado no código

A inspeção de `Code/server/` encontrou estado mantido em memória por `World`/ECS, serviços e componentes durante a execução. Não encontrei um serviço de persistência de campanha, escrita de checkpoint/journal nem restauração do estado lógico após reinício. `World` cria os serviços e o `PlayerManager` em memória (`Code/server/World.h`, `World.cpp`). `CharacterComponent::SaveBuffer` guarda dados de aparência recebidos dos clientes e usados na serialização de spawn; isso não é armazenamento durável (`Code/server/Components/CharacterComponent.h`, `Code/server/Services/CharacterService.cpp`). Logs, recursos/scripts e cache não constituem um mecanismo de recuperação de campanha.

A necessidade ainda precisa ser medida: quais operações confirmadas se perdem em uma falha, qual frequência aceitável de perda, quais campos o servidor pode afirmar como autoridade e qual estado exige saves correspondentes nos clientes. O servidor não simula Skyrim e não pode reconstruir estado arbitrário de Papyrus, aliases ou mods. Assim, “recuperar a campanha” só pode significar restaurar um subconjunto lógico explicitamente definido e emparelhado com os saves dos clientes.

## Problema

Se o processo dedicado termina, o estado volátil do servidor desaparece. Ainda não há contrato que defina o que é confirmado, o que pode ser refeito, como relacionar o estado do servidor aos saves locais ou como evitar uma restauração de linhas temporais incompatíveis. Persistir antes de definir essas fronteiras pode registrar estado inconsistente e dar ao operador uma falsa garantia de recuperação.

## Opções

1. **Sem persistência durável (estado atual).** O servidor anuncia claramente que reiniciar começa uma sessão sem recuperação automática. Não introduz formato nem risco de replay. Não atende uma necessidade de retomada, se ela for demonstrada.
2. **Snapshots/checkpoints periódicos, sem journal.** Grava uma cópia consistente do subconjunto lógico em pontos definidos. Implementação e recuperação simples; operações confirmadas depois do último checkpoint podem se perder. Um checkpoint interrompido precisa ser detectável e nunca substituir o último válido.
3. **Journal ordenado + checkpoints compactados.** Registra operações tipadas e commits duráveis; checkpoints limitam o replay e o custo de inicialização. Permite limitar a perda a operações não confirmadas, mas exige semântica transacional, deduplicação, recuperação de cauda parcial, retenção e ordenação corretas.
4. **SQLite transacional + snapshots lógicos.** Usa transações e índices de uma biblioteca estabelecida, reduzindo código próprio de armazenamento. Acrescenta dependência, migrações, configuração de sincronização/backup e decisões sobre concorrência e durabilidade por plataforma. Não resolve a consistência entre servidor e saves de clientes.

**Desenho candidato para prototipar, não decisão:** opção 3, com um escritor serializado e fila limitada, apenas se a medição justificar recuperação mais fina do que snapshots. Comparar sua complexidade e comportamento de falha com SQLite (opção 4) e snapshots isolados (opção 2). A opção 1 permanece válida se não houver necessidade mensurável.

## Escopo de dados candidato

Persistir somente campos lógicos autorizados e necessários à recuperação, após revisão por serviço. Possíveis grupos a avaliar: identidade/época da campanha; revisões e tombstones de entidades compartilhadas; resultado de transações de inventário; eventos/estado de quests com identidade canônica; watermark de operações; manifesto de checkpoint e emparelhamento de membros. Cada campo requer origem de autoridade, regra de atualização e política para divergência.

Não persistir ponteiros, IDs de entidades de runtime como identidade estável, segredos de sessão, senhas, conteúdo ilimitado de mods/scripts, nem comandos de engine para execução posterior. Dados de clientes (`.ess`) não serão escritos pelo servidor. Um hash ou marcador de save será apenas evidência de emparelhamento, não uma forma de modificar o save.

## Formato candidato (a decidir)

Se a opção de journal for aprovada, cada arquivo deve ter envelope versionado e autocheckável:

- Cabeçalho: magic constante `EVBPER`, versão do formato, versão do schema, tamanho máximo declarado e identificador aleatório da campanha.
- Checkpoint: identificador, época, watermark de journal incluído, instante UTC, identificador/hash do perfil e dos plugins suportados, lista de membros/markers dos saves pareados, tamanho e SHA-256 do payload. Escrita em arquivo temporário na mesma pasta, flush conforme garantia aprovada, validação e promoção atômica para novo checkpoint; manter o checkpoint anterior até o novo validar.
- Journal: registros append-only com comprimento limitado, sequência monotônica, tipo/schema do evento, operation ID idempotente, revisão/época, payload tipado e checksum. Um registro só é commit após marcador de commit íntegro; ACK durável só pode ser enviado após o commit e a garantia de flush escolhida. Registros incompletos no fim são cauda interrompida, nunca commit implícito.
- Codificação canônica, limites de tamanho, validação de enumerações e rejeição explícita de versão/schema desconhecido. Não usar serialização de estruturas C++ por layout ou dados brutos de memória.
- Definir retenção/compactação apenas após medir taxa de eventos, tamanho máximo e horizonte de deduplicação. Nunca descartar resultados necessários para reconhecer retry dentro do horizonte suportado.

Extensão, representação dos payloads (binário ou formato textual), checksum versus autenticação, tamanho máximo, estratégia de flush, política de rotação e compatibilidade futura são decisões pendentes do dono e da revisão técnica. SHA-256 detecta corrupção acidental, mas não autentica quem escreveu o arquivo.

## Contrato de commit, checkpoint e journal (candidato)

1. O servidor atribui operation ID e sequência/revisão a uma mutação lógica validada. Operações concorrentes entram em uma ordem única; filas têm limite e backpressure explícito.
2. Separar estados `recebido`, `aplicado em memória` e `commit durável`. Nunca responder como durável antes da garantia de armazenamento escolhida. Se o armazenamento falhar ou encher, não fingir sucesso nem continuar anunciando durabilidade.
3. O escritor de disco não bloqueia thread de engine/rede. A mutação, registro de deduplicação e resultado precisam compartilhar a mesma fronteira de commit; caso contrário definir precisamente como reconciliar o estado após crash.
4. Checkpoint inicia num ponto consistente: pausar/admitir política para novas mutações, drenar operações conhecidas, marcar side effects ambíguos, capturar watermark e estado coerente. Clientes criam cópias de saves pelo fluxo suportado pelo jogo; registrar marcadores e hashes sem editar `.ess`.
5. Checkpoint pareado é válido somente quando manifesto, payload e saves de todos os membros exigidos pela política estão presentes e validados. Não existe commit atômico entre máquinas; checkpoint parcial é inválido para retomada automática. A política de mínimo de membros é decisão do dono.
6. Ao terminar, retomar mutações e registrar o novo checkpoint. Se houver falha no meio, preservar o último checkpoint válido e registrar/mostrar que o candidato parcial não pode ser usado.

## Inicialização e recuperação (candidato)

- Antes de aceitar conexões/mutações, adquirir exclusividade de escritor para impedir dois processos sobre a mesma campanha e validar magic, limites, schema, checksums, perfil/modlist, campanha e sequência.
- Escolher o checkpoint válido mais recente; replay apenas de registros committed posteriores ao seu watermark, em ordem e com deduplicação. Não repetir ações de engine, scripts ou comandos externos automaticamente; reconstruir apenas estado lógico aprovado.
- Cauda sem commit pode ser ignorada somente se os commits anteriores validarem. Corrupção anterior, buraco de sequência, checksum inválido, migração desconhecida ou divergência de perfil levam a quarentena e parada segura, sem criar campanha vazia nem fazer downgrade silencioso.
- Comparar época, watermark e markers dos saves locais apresentados pelos membros. Em divergência, recusar retomada automática e orientar restauração pareada. Nenhuma promessa de “retomar exatamente” sem validação em jogo com clientes reais.
- Restauração destrutiva cria nova época da campanha, invalida operações/sessões da linha do tempo descartada e preserva os arquivos de origem. Operador valida em diretório isolado antes de apontar o servidor ativo para a cópia.

## Backup e restore (candidato)

- Backup deve ser consistente: pausar commits e criar checkpoint/backup pelo mecanismo escolhido; não copiar banco ativo de modo não coordenado. Incluir metadados de versão/binário, schema, campanha/época, watermark, perfil e inventário de arquivos/saves pareados.
- Produzir manifesto com tamanho e SHA-256 por arquivo; verificar o manifesto após criação e antes do restore. Proteger o acesso e definir retenção/local seguro sem incluir segredos.
- Restore sempre primeiro em diretório separado, com binário/schema compatível e cópias de saves correspondentes. Executar validação/replay, comparar watermark e invariantes, então pedir decisão explícita do operador para ativar.
- Nunca sobrescrever saves originais nem substituir in-place uma base incompatível. Preservar a origem e o log de recuperação; se não houver par compatível validado, declarar recuperação bloqueada.
- Definir frequência, rotação, política off-site, criptografia, retenção e responsável operacional com base em requisitos medidos; não há valores assumidos neste ADR.

## Falhas e riscos

- **Falsa durabilidade / ACK antes do flush:** perda de progresso confirmado. Mitigar definindo e testando a garantia real de flush por plataforma.
- **Semântica ambígua ou replay de side effects:** duplicar itens, quests ou ações de engine. Persistir apenas operações tipadas, idempotentes e autorizadas; proibir replay cego.
- **Checkpoint não alinhado aos clientes:** servidor e `.ess` divergem. Exigir manifesto pareado e recusar retomada automática quando incompleto.
- **Corrupção, disco cheio, escrita parcial ou queda durante rotação:** não truncar o último válido; falhar fechado, preservar evidências e reportar estado não durável.
- **Dois servidores, rollback ou migração parcial:** split-brain/perda. Exclusividade de writer, backup anterior e migrações com versão, dry run e verificação; nunca downgrade in-place.
- **Bloqueio de thread, fila ilimitada, journal crescendo ou disco lento:** degradação/crash. Escritor serializado assíncrono, fila limitada, métricas, backpressure, compaction/retention medidas.
- **Privacidade e adulteração:** limitar dados pessoais, permissões e acesso; checksum não é assinatura nem controle de acesso.
- **Compatibilidade com mods e Papyrus:** estado não observado pelo servidor não poderá ser restaurado por este mecanismo; declarar limites de suporte.
- **Complexidade sem necessidade:** opção 2 ou estado atual pode ser suficiente. Medir perdas e exigência de recuperação antes de selecionar armazenamento.

## Testes offline previstos (não executados por este ADR)

A fixture de saves deve ser sintética/descartável, criada em diretório isolado pelo TestLab; nunca apontar para saves reais do dono. `saves_guard.py` deve verificar inventário, tamanho e SHA-256 antes/depois. Não automatizar junction ou redirecionamento de Documents sem aprovação separada e isolamento demonstrado.

1. **Formato e fixtures:** round-trip do checkpoint/journal; limites e versão desconhecida; payload truncado, checksum inválido, sequência duplicada/com lacuna, registro parcial e corrupção; provar que o último checkpoint válido sobrevive a candidato incompleto.
2. **Ponto de crash:** processo dedicado de teste encerrado à força antes do commit, entre payload e marcador de commit, depois do commit antes do ACK e após ACK. Reiniciar o mesmo servidor em diretório de fixture e comparar watermark, operações duráveis e deduplicação; apenas pós-ACK deve satisfazer o contrato de durabilidade escolhido.
3. **Crash/restart dedicado:** iniciar servidor com fixture e cliente(s) headless em loopback; registrar operações identificadas, encerrar abruptamente e reiniciar. Conferir replay idempotente, reconexão, estado/época e rejeição de versão incompatível. Repetir para desligamento limpo e confirmar que não depende de limpeza normal.
4. **Checkpoint pareado:** fixture completa, membro ausente, hash divergente, marcador incompatível, checkpoint interrompido e troca de perfil. Casos divergentes devem recusar retomada automática e conservar arquivos de origem.
5. **Backup/restore:** backup consistente enquanto há carga controlada; restaurar para diretório novo, validar manifesto e watermark; testar arquivo ausente/alterado, cópia truncada e binário/schema incompatível. Nunca substituir fixture fonte.
6. **Falhas operacionais:** disco cheio/erro de I/O simulado, fila saturada, corrupção anterior ao último registro, lock de writer concorrente e migração interrompida. Esperado: erro visível, sem ACK falso, sem sobrescrever backup válido.
7. **Limites da prova:** os testes offline provam contrato do armazenamento do servidor e harness, não quests/scripts/engine nem que saves Skyrim reais sejam pareados corretamente. Gate posterior em jogo com dois clientes precisa validar itens, progresso de quest e restauração real antes de declarar persistência suportada.

Os cenários precisam de critérios numéricos definidos após medir carga e requisitos (RPO/perda máxima, RTO, volume, latência de commit, frequência/tamanho de checkpoint e retenção). Este ADR não inventa esses limites.

## Decisões requeridas do dono — bloqueiam aprovação/implementação

- [ ] Qual necessidade observada justifica persistência? Incluir evidência de perda e frequência em sessões/restarts.
- [ ] Que estado será autoritativo e elegível para recuperação? Quais operações ficam explicitamente fora?
- [ ] Qual RPO (perda máxima), RTO e semântica de “confirmado/durável” são aceitáveis?
- [ ] Qual opção de armazenamento (1–4) será escolhida após protótipos e medições? Aprovar ou rejeitar o desenho candidato de journal + checkpoints.
- [ ] Checkpoint exige saves de todos os membros, maioria, líder ou outra política? Quem cria/verifica os saves e quais marcadores são permitidos?
- [ ] Onde ficam dados/backups, qual retenção, criptografia, acesso e procedimento operacional?
- [ ] Quais sistemas/plataformas/filesystems entram no suporte e quais migrações/rollback são exigidos?
- [ ] Aprovar orçamento e ambiente para testes de crash/restart dedicados e posterior teste em jogo com saves descartáveis?

Até essas decisões e a aprovação formal, não adicionar formato, dependência, protocolo, persistência ativa ou alegação de recuperação. O estado atual continua sendo tratado como volátil entre reinícios.

## Fontes e evidência

- `ROADMAP.md`: marco 0.7 depende de 0.5/0.6; proíbe novo formato de persistência sem necessidade medida e ADR aprovado.
- `docs-everbound/PLANO-OFFLINE-ATE-1.0.md`: item 5, aceite de restauração de estado confirmado e proteção contra sobrescrita de originais; risco de formato novo.
- Inspeção estática de `Code/server/World.h`, `World.cpp`, `Components/CharacterComponent.h` e `Services/CharacterService.cpp`: estado de campanha em runtime; `SaveBuffer` é payload de aparência em memória, não checkpoint.
- Especificação de recuperação existente no vault `06-Projetos/Skyrim-EverBound/docs/specs/persistence.md` e plano `docs/milestones/07-persistence.md`: referência de requisitos proposta, não decisão aprovada nem implementação do repositório.

Sem build, testes ou validação em jogo nesta tarefa.