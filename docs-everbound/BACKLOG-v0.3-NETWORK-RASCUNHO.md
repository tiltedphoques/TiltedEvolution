# Backlog priorizado v0.3 Network Reliability

**Rascunho de planejamento, 2026-11-28.** O início depende da aprovação explícita do marco v0.3 e da validação da v0.2. A priorização ordena as iniciativas propostas no plano do marco. Os limites e o protocolo devem ser revistos antes da implementação.

| Ordem | Trabalho | Dependência | Aceite |
|---:|---|---|---|
| 1 | **EVB-NET-01 · Mapa e contrato do protocolo.** Catalogar mensagens, direção, confiabilidade, escopo de entrega, limites, semântica de replay e compatibilidade. Fixar os controles atuais antes de projetar negociação. | Gate Engine, EVB-014/016/022 conforme rastreabilidade | QA2-NET-01. Negociação rejeita incompatíveis e a validação rejeita dados inválidos sem mutação ou alocação descontrolada. |
| 2 | **EVB-NET-06 · TestLab de rede determinístico.** Preparar cenários reproduzíveis de latência, jitter, perda, duplicação, reordenação e desconexão em rajada. Rodar a referência e registrar sementes, limites e carga. | Mapa do NET-01 | Mesma seed e fixture reproduzem a sequência. Filas saturadas têm limites observáveis. Matriz registra o estado de cada cenário e execução em jogo. |
| 3 | **EVB-NET-02 · Cerca de autoridade.** Inventariar geração e época já usadas pela Stability. Pilotar transferência com confirmação, timeout e rejeição de eventos obsoletos em um fluxo delimitado. | NET-01 e cenário de referência NET-06 | QA2-NET-02. Eventos aceitos respeitam dono e época, com timeout limitado e identidade única. |
| 4 | **EVB-NET-03 · Snapshot e delta.** Definir watermark, staging limitado, tombstones e política de deltas mais recentes. Ativar entidades após uma visão coerente. | NET-02 e NET-06 | QA2-NET-03. Snapshot parcial não ativa o mundo. Tombstones e deltas convergem sem rollback ou duplicação. |
| 5 | **EVB-NET-04 · Reconexão.** Definir identidade da sessão/campanha, autorização de resume, confirmação do snapshot e tratamento de resultado desconhecido. | NET-01, NET-02, NET-03 e NET-06 | QA2-NET-04/05. Repetição e interrupção em cada etapa preservam membership e rejeitam replay ou retomada inelegível. |
| 6 | **EVB-NET-05 · Performance de rede.** Medir relevância, correção de movimento, idade e tamanho de filas, tráfego e tick do servidor na mesma carga. Ajustar o transporte em uso conforme medição. | Linha base NET-06 e semântica estabilizada pelos demais itens | QA2-NET-06. Comparação bruta e denominadores. Investigar regressão material antes de fechar o gate. |

## Restrições para integração

- Preservar o comportamento de clientes e servidores com protocolo compatível. Mudança de opcodes ou estado depende de versionamento, regra explícita de negociação e rollback conjunto.
- Vincular cada pacote ao backlog original EVB-014/016/022, ao caso QA2 correspondente e aos ADRs de identidade, idempotência e perfil. Dono, revisor e estimativa ficam para a abertura autorizada.
- Trazer evidências de STAB-026/027/028 quando uma reprodução distinguir falha de entrega, época ou célula de um problema do engine. Manter pendências de spawn, thread e debugging no registro técnico.
## Herdado da v0.2 (2026-11-29, ainda não aprovado para início)

| Prioridade | Item | Origem |
|---|---|---|
| Alta | **Aviso de encerramento do servidor.** Com 2 jogadores, o `/quit` não notificou os clientes: a queda foi percebida ~10,6 s depois por timeout. Definir mensagem de shutdown e comportamento do cliente. **Estado (2026-11-29): implementado offline** (`NotifyServerShutdown`, capacidade bit 0, graça de 500 ms; ADR-0012 fase a2), **não verificado em jogo** (P03-6, P03-7). | S7 da sessão 29080 |
| Alta | **Cadáver girando no mesmo lugar** (jogador e às vezes inimigo), reproduzido também no baseline v1.8.4. Tratar com STAB-026/027, separando falha de entrega de problema de engine. | Observação do dono em V0 |
| Média | **Destruição de `ActorExtension`** (hoje nenhuma, vazamento até o fim do processo): ativar 37175 só com proveniência por alocação e destruição única. | EVB-ENG-04 |
| Média | **Resultado de attach por hook** no gerenciador de hooks (submódulo TiltedReverse): reportar falhas em vez de ignorá-las, e decidir se o legado também aborta. | EVB-ENG-04 |
| Baixa | **Leitor Address Library V5 atrás de interface** (ADR-0011, opção 2), com comparação em jogo. | EVB-ENG-05 |
| Baixa | Segundo consumidor do EngineBridge: inventário de atores. | ADR-0010 |

[Roadmap](../ROADMAP.md) · [Gate Engine](GATE-ENGINE-0.2-REVISAO.md) · [Status Stability](STAB-STATUS.md)
