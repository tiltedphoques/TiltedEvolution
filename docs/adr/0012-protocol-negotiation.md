# ADR-0012: Negociação de protocolo e validação de mensagens

Status: Proposto. **Fase (a) implementada offline em 2026-11-29, não verificada em jogo.** Fases (b) e (c) não implementadas. Relacionado: ADR-0002, EVB-NET-01.

## Contexto

O servidor aceita um cliente somente se `Version == BUILD_COMMIT` (igualdade de string). Qualquer mudança de opcode ou campo exige que cliente e servidor sejam atualizados juntos, sem rollback conjunto definido. Além disso, leituras truncadas não são rejeitadas (EVB-NET-01, N2).

## Opções

1. Manter a igualdade exata. Simples, mas impede mudança de protocolo versionada e rollback.
2. Número de protocolo inteiro, mais bitmask de capacidades no `AuthenticationRequest`/`AuthenticationResponse`, com a regra: o servidor aceita `[minProtocol, protocol]` e responde o conjunto negociado. Mantém o `BUILD_COMMIT` apenas como diagnóstico.
3. Negociação por mensagem (tabela de versões por opcode). Mais flexível e mais cara.

## Proposta

Opção 2, por fases: (a) enviar `ProtocolVersion` e `Capabilities` junto com `Version`, sem mudar a regra de aceitação; (b) passar a aceitar faixa depois de testes de compatibilidade entre duas versões; (c) só então introduzir mensagens novas atrás de capacidades. Rollback: o servidor volta a exigir igualdade ao desligar a flag.

Validação: toda `DeserializeRaw` deve sinalizar leitura incompleta e o dispatch deve descartar e registrar a mensagem. Como `Buffer::Reader` pertence ao pacote externo TiltedCore, a mudança deve ser um adaptador local, não uma alteração do pacote.

## Validação necessária antes de aceitar

Fuzzing de truncamento sobre o `ClientMessageFactory`; teste de compatibilidade entre dois binários com protocolos diferentes; teste em jogo de que um cliente antigo recebe recusa clara. Nenhum foi executado.

## Implementação da fase (a)

`Code/encoding/Protocol.h` define `kProtocolVersion = 1` e `kProtocolCapabilities = 0`. `AuthenticationRequest` e `AuthenticationResponse` ganham `ProtocolVersion` e `Capabilities` como dois VarInts **no fim** da mensagem. A decodificação só os lê se ainda houver bits no pacote; sem eles o valor é 0 (cliente/servidor legado). O servidor registra `protocol N capabilities 0x0` ao autenticar. **A regra de aceitação não mudou** (`Version == BUILD_COMMIT`): um cliente legado continua recusado, então a tolerância serve a fase (b), não a conexão cruzada de hoje.

Testes (offline): round-trip dos campos e decodificação de pacote legado como protocolo 0 (`[protocol.version]` em TPTests, 13 asserções), e `testlab/tests/test_protocol_version.py` contra um servidor real em loopback. Pendente em jogo: P03-2.

## Fase (a2): aviso de encerramento (2026-11-29, offline, não verificada em jogo)

- Novo opcode `kNotifyServerShutdown` **no fim** do enum de servidor (opcodes existentes mantêm seus valores). Mensagem `NotifyServerShutdown` com `GraceMs`.
- Capacidade bit 0, `kCapServerShutdownNotice` (`Protocol.h`). O cliente a anuncia em `kProtocolCapabilities`.
- Capacidades efetivas da sessão = interseção (`request & kProtocolCapabilities`), guardadas no `Player` e devolvidas em `AuthenticationResponse.Capabilities`.
- O servidor só envia a mensagem a pares com o bit. Em `Kill()`, notifica esses pares e espera o período de graça de 500 ms antes de `Close()`, para o pacote ser entregue; sem pares capazes fecha de imediato.
- Cliente: registra o aviso e mostra "The server is shutting down." no chat como mensagem de sistema.
- Testes offline: round-trip e capacidade em TPTests (`[protocol.shutdown]`); teste de TestLab com o cliente headless. Pendente em jogo: P03-6 e P03-7.
