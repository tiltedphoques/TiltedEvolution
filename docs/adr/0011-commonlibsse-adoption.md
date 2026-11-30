# ADR-0011: CommonLibSSE como camada de engine

Status: Aceito pelo dono em 2026-11-29 (não adotar; comparação em jogo entre bibliotecas dispensada por decisão do dono). Data: 2026-11-29. Relacionado: ADR-0001, ADR-0010.

## Contexto

O Everbound resolve endereços pelo `VersionDb` próprio e declara 252 `POINTER_SKYRIMSE` em 67 arquivos, 239 IDs distintos, 73 pontos `TP_HOOK`, sobre cerca de 27 mil linhas em `Code/client/Games`. O ADR-0001 mandou avaliar o CommonLibSSE em ADR próprio depois de um piloto. O runtime de certificação é Skyrim SE 1.7.104.0.

## Evidência medida

- Leitura offline do Address Library V5 (formato do `versionlib-1-7-104-0.bin`) com o leitor do candidato (fork 1001Bits, commit `73041d57…`, MIT): 565.759 posições, 435.162 IDs, **0 divergências** contra o `VersionDb` legado. Mediana de carga 9,41 ms contra 111,48 ms (nove pares). O candidato não constrói mapa reverso, então a diferença não estima custo de troca (EVB-ENG-05).
- Preflight de assinaturas do piloto em jogo: 7 de 7 prefixos auditados conferem no runtime 1.7.104.0, e a recusa por assinatura divergente funciona (EVB-ENG-04). Isso independe da biblioteca usada para resolver endereços.
- Os tipos e layouts de engine do Everbound (Actor, EquipManager, ExActor/ActorExtension por tamanho de alocação) são próprios. Os contratos de ABI do piloto foram auditados contra o binário, não contra a biblioteca.

## Não medido

Nenhuma variante do cliente foi compilada ou executada com CommonLibSSE: nem custo de build e de binário, nem compatibilidade com o launcher que injeta via SKSE, nem comportamento em jogo, nem assinatura de crash. Layouts de CommonLibSSE para 1.7.104.0 não foram verificados neste repositório.

## Opções

1. **Migrar a camada de engine para CommonLibSSE.** Rejeitada para a v0.2/v0.3. Substitui 239 IDs e 73 hooks que só agora têm contrato verificado, sem evidência em jogo, e fere "incremental em vez de reescrita" e "estabilidade antes de recursos".
2. **Adotar só o leitor V5 atrás de uma interface (`IAddressResolver`).** Candidata. Ganho medido apenas offline. Só vale com ABI/licença revisadas e comparação em jogo.
3. **Manter o `VersionDb` legado.** Escolhida por ora.

## Decisão

Manter o `VersionDb` e os tipos próprios. **Não adotar o CommonLibSSE** como backend do EngineBridge na v0.2. Reabrir a opção 2 na v0.3 como tarefa isolada, com estes critérios de aceite: o mesmo cenário em jogo nas variantes legado e candidata, custo de build/binário registrado, erro limpo em runtime não suportado, zero divergências de resolução (já obtido) e revisão de licença (GPL-3.0-or-later do Everbound com MIT do candidato).

## Consequências

- A condição do gate "comparar em jogo as variantes de biblioteca" fica **NOT_RUN e dispensada pelo dono** em 2026-11-29. A dispensa não é evidência de paridade: o risco de trocar de biblioteca continua sem medição e só será reaberto na v0.3 (opção 2).
- Risco residual aceito: continuar com o leitor próprio, mais lento no carregamento (mediana medida offline de 111 ms), sem impacto observado em jogo.
