# STAB-019 / STAB-009 / STAB-020 — trabalho e validação

Data: 2026-11-28. Branch solicitada: `everbound-dev`.

## Resultado

- STAB-020: criados `testlab/ui/stab-020-small-resolution.cjs` e `testlab/tests/stab-020-ui-small-resolution.cjs`. O teste segue o fluxo de `responsive-check.cjs`, abre a conexão local, navega até Party e verifica visibilidade, texto `Launch party` e ação Playwright `click({trial:true})` em 800x450 e 640x480.
- STAB-009: não entregue como patch validado. A tentativa de derivar a edição do arquivo atual não encontrou o contexto exato, então nenhum patch novo foi emitido nem foi alegado `git apply --check`.
- STAB-019: não entregue como patch validado. O patch antigo segue inválido por apontar para `ActorValueService.cpp`; nenhum patch novo foi emitido nem foi alegado `git apply --check`.

## Evidência lida

- `Code/client/Services/Generic/CharacterService.cpp:2039-2064`: `RunSpawnUpdates` só entra no ramo quando `GetWorldSpace()` não é nulo; chama `MoveTo` a cada passagem da entidade elegível.
- `Code/client/Services/Generic/CharacterService.cpp:502-520`: spawn e log de spawn atual.
- `Code/client/Services/Generic/CharacterService.cpp:756-873`: transferência de posse, reconciliação e logs atuais.
- `Code/client/Services/Generic/CharacterService.cpp:875-892`: caminho de remoção remota.
- `Code/client/Services/Generic/ActorValueService.cpp:252-270`: envio da mudança de morte com `OwnershipEpoch`.
- `Code/client/Services/Generic/ActorValueService.cpp:383-416`: aplicação de morte remota; o log atual é `info`.
- `testlab/ui/responsive-check.cjs`: fluxo de interface e seletores reaproveitados.

## Não confirmado

O teste Playwright não foi executado contra o servidor Angular/CDP; os patches STAB-009/019 não foram gerados ou validados. Nenhum build/xmake foi executado. Os dois arquivos STAB-020 foram criados no disco.