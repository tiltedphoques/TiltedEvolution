# ADR-0010 · Pilotar o despacho de equipamento no EngineBridge

**Selecionado para o piloto. Aprovação do gate pendente.** Runtime Skyrim SE 1.7.104.0. Decisão de engenharia do EVB-ENG-02 com evidência de 2026-11-28. Relacionado ao ADR-0003.

## Evidência

Na rodada isolada v02a, o caminho de equipamento executou no thread 31684 quando a última entrada registrada no Runner era do thread 27068. O caminho de inventário de atores mostrou a mesma divergência. Os dois também foram observados com IDs iguais em outro momento da mesma rodada (14316). O teste do jogador adicionou/equipou/desequipou/removeu um item e deixou marcador de unequip e remoção no log. Os avisos de divergência ocorreram durante carregamento, antes desse teste. Nenhuma dependência da validade de um save pessoal.

CDB não invasivo confirmou os saltos instalados em 38929, 38934, 19708 e 19689 e no alvo derivado 40412. O destrutor-base 37175 manteve o prólogo original. Isso verifica o attach observado e não estabelece a assinatura integral, a ordem de destruição de ActorExtension ou a simultaneidade de dois World::Update.

## Decisão

Primeiro piloto: transferência do **valor de um evento de equipamento de ator** para um contexto verificado do EngineBridge. O inventário de atores é o segundo consumidor, por compartilhar a consulta de posse e exigir uma política adicional de posse remota em transferência. Manter os detours nativos e a chamada ao original, seus argumentos e o guard de reentrada existentes durante a primeira comparação.

- O produtor copia os campos do evento enquanto a referência e os argumentos emprestados ainda são válidos. A fronteira atravessa apenas dados próprios, sem Actor, TESForm, EquipData, referência ao componente ou ponteiros do engine.
- O contrato de contexto deve distinguir migração sequencial do executor, execução simultânea e reentrada. A última thread observada no Runner serve de diagnóstico e não concede acesso ao registry.
- Resolver identidade e posse em contexto serializado. Preservar a época do evento ou revalidar contra uma revisão publicada. Uma mudança de dono, remoção ou substituição de ator entre captura e despacho nunca deve reetiquetar um evento antigo com época nova.
- O modo de comparação conserva o backend legado. A seleção ocorre antes da instalação. Em produção, o piloto só deve ser promovido depois de provar rejeição de dados obsoletos, compatibilidade do caminho atual com o original e custo aceitável.

## Alternativas

- **STAB-003 primeiro.** Adiado. O destrutor-base é chamado por unwind e por atores derivados. A proveniência da extensão e o contexto de teardown seguem em aberto.
- **Mover a consulta para o Runner sem cerca.** Rejeitado. Uma nova posse poderia validar incorretamente um evento de uma época anterior.
- **Migrar tudo para CommonLibSSE.** Adiado. O piloto offline V5 prova paridade de resolução, mas a biblioteca candidata ainda precisa da comparação direcionada de build, ABI e gameplay.

## Aceite e rollback

Rodar o mesmo cenário de dois clientes no controle legado e no adaptador. Reproduzir atividade em thread diferente, troca de dono ou despawn antes do consumo, reentrada, desconexão, falha de attach e saída. Para o EngineBridge, exigir zero leituras de posse pelo produtor fora do contexto validado, zero eventos reetiquetados com época nova, paridade dos eventos válidos e frame/CPU sem regressão material inexplicada. Validar o caso de sobreposição do World::Update antes de afirmar serialização. Preservar seleção do legado antes do attach enquanto o candidato estiver em QA. Revisor técnico e aprovação de release ainda pendentes.


## Implementação inicial e validação

O piloto está disponível com TP_ENGINEBRIDGE_EQUIPMENT=1 e o smoke MO2 expõe a opção EquipmentPilot. A posse publicada acompanha o ciclo de vida dos componentes locais. A fila existente do Runner recebe somente o evento e um stamp imutável. No consumo, uma revisão divergente descarta a tarefa. A checagem de posse da InventoryService continua antes do envio. O candidato serializa entradas de World::Update sem bloquear o chamador que encontrar uma atualização em curso. O legado permanece padrão.

CTest da cerca e launch/exit nos dois modos passaram. A sessão curta observou migração de thread. O teste A/B com equipamento conectado, o impacto dos updates ocupados e o desempenho em carga ainda precisam ser medidos.
