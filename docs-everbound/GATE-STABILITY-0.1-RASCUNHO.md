# Revisão formal do gate · Stability 0.1

**RASCUNHO NÃO APROVADO · 2026-11-28.** Recomendação técnica: **manter o gate aberto**. Base `everbound-dev`, HEAD observado `d3f9c4615b014134eab9d1a5295e3a744879faa7` com alterações locais, candidato Windows 1.7.104. A identidade final do candidato e a decisão do mantenedor ainda precisam de registro.

## Critérios e resultado

| Critério | Evidência disponível | Avaliação |
| --- | --- | --- |
| Dependência de Foundation 0.0.1 | Encerrada por decisão do dono registrada na revisão daquele gate. Smoke incompleto foi carregado para STAB-024. | **ENCERRADA por decisão anterior**, com pendências técnicas vigentes. [Decisão e ressalvas](GATE-FOUNDATION-0.0.1-REVISAO.md) |
| P0 reproduzíveis tratados ou explicitamente excluídos (`ROADMAP.md:8`) | Correções testadas de parte de STAB-002. STAB-001 permanece bloqueado externamente. STAB-003/005 têm lacunas ligadas ao engine. Nenhuma exclusão de escopo assinada para estes casos aparece na evidência consultada. | **INCOMPLETO.** Fechar a disposição por achado. [Status STAB](STAB-STATUS.md) · [STAB-001](STAB-001-gate-v02-relatorio.md) |
| Evidência de regressão (`ROADMAP.md:8`) | `STAB-STATUS.md` última atualização consultada registra build Windows, três suites PASS, duas falhas conhecidas e TestLab 17 passed/2 skipped. Há correções com teste antes/depois e outras apenas compiladas. O A/B integrado com dois clientes em 1.7.104 está pendente. | **PARCIAL.** Build e headless cobrem servidor/local, e artefatos PDB apoiam diagnóstico. [Status STAB](STAB-STATUS.md) · [Smoke de dois clientes](EVB-004-smoke-2-clientes.md) |
| Risco aceito e ausência de regressão material (plano 0.1 proposto no vault) | Comparação reportada com 4 clientes headless ociosos por 20 s, 3 repetições por variante, ambas vivas em 3/3. Medianas de CPU de 0,739% e 0,369% de um núcleo, com faixa sobreposta reportada. RSS máximos de 18,45/18,56 MiB e memória privada de 71,13/71,15 MiB. | **PARCIAL.** Carga tem pouca atividade e variância alta. Faltam profiling em jogo e risco formalmente aceito. [Comparação registrada](STAB-STATUS.md) |

Os requisitos da release 1.0 e as metas quantitativas de longo prazo do roadmap permanecem referências para outros marcos. O gate 0.1 usa os critérios da sua própria linha e os controles previstos no plano 0.1.

## P0 e lacunas de evidência

| Área | Evidência aproveitável | Pendência para disposição |
| --- | --- | --- |
| STAB-001 · Linux / #952 | Assert upstream localizado no GNS v1.4.1. WSL local indisponível. | Trazer pacote e evidência no host afetado e no controle. Se houver proposta de excluir o perfil, definir limites, responsável e condição de reabertura. Nenhuma exclusão aprovada. |
| STAB-002 · parser e servidor | A-13/A-14/A-16 têm regressão diferencial reportada. A-15 tem teste que também passa na baseline, A-17 tem leitura e compilação, A-23 passou a rejeitar falha de opcode conforme atualização 3. | Classificar payload após opcode por gravidade e casos verificados. Propagação integral de erro é pendente. Registrar cobertura e disposição dos subcasos. |
| STAB-003/004/005 · hooks e lifetime | STAB-003 tem patch preparado. STAB-004 e STAB-005 incluindo 005b estão aplicados e compilados conforme status. | Confirmar Address Library/ABI e comportamento em jogo. STAB-003 só pode migrar à 0.2 se a disposição do possível P0 for registrada no gate. |
| Diagnósticos / STAB-014 | Captura fatal controlada do runner Windows com PDBs pareados. Patch do cliente compilado conforme atualização 3. | Validar diagnóstico/rotação e overhead. Captura fatal espontânea no jogo, Linux e WER seguem sem teste. [Auditoria STAB-014](STAB-014-013-A23-relatorio.md) |
| Startup, desconexão e regressão de gameplay | Rodadas anteriores registram join, troca de célula, party por evidência indireta e desconexão no servidor. Combate e inventário parciais. | STAB-024 em A/B com mesmo save descartável. Movimentação explícita, propagação de morte, entrega de item, drop com a opção habilitada, saída e profiling. Cobrir também carga/saída repetida e descarte de referências ao desconectar. |

Na evidência de QA, o startup medido no dedicado vazio foi **53,641 ms** até a mensagem de prontidão, conforme a fonte primária. Trechos secundários de `docs/PROGRESS.md` registram 53,6 s e usam outras condições/marcadores. A diferença de unidade não comprova atraso frio ou regressão. Antes de usar startup como evidência de gate, repetir com os mesmos pontos de início e fim, registrar prontidão UDP separadamente e anexar resultados brutos. [Medição primária EVB-004](EVB-004-medicoes-parciais.md)

## Riscos para decisão

| Risco | Disposição proposta | Evidência para liberar |
| --- | --- | --- |
| Impossibilidade atual de validar Linux | Delegar validação a runner ou host Linux aprovado. Manter plataforma Linux como pendência técnica até decisão explícita. | Build e QA2-STB-04 em ambiente identificado ou exclusão formal com condição de reabertura. |
| Alterações no engine aprovadas só por compilação | Comparar pacotes Windows e manter testes de lifecycle, startup e desconexão no gate. | Teste A/B, resultados dos dois clientes, logs redigidos, hashes e regressões avaliadas. |
| Mudança de protocolo STAB-007 e integração de patches heterogêneos | Abrir como trabalho dependente da 0.2, com coordenação do 0.3 se houver mudança no wire. Verificar integridade do diff antes de aplicar. | Contrato de opcode, cliente/servidor pareados, testes de compatibilidade e rollback. |
| Falta de SHA exato para estado local e possíveis regressões mascaradas | Fixar revisionamento e hashes do candidato; registrar suites conhecidas e skips à parte. | Manifesto de artefatos, paridade de cenário e registros reproduzíveis. |

## Recomendação e assinatura

1. Completar STAB-024 e os casos pertinentes de startup/exit e lifetime (QA2-STB-01/02/03), usando pacotes baseline/candidato identificados por SHA e hash, saves copiados e mesmo roteiro. Registrar também cenários não executados e causas.
2. Resolver STAB-001 ou aprovar uma exclusão explícita e estreita de suporte. Para todo P0 em aberto, documentar a evidência, impacto, responsável, aprovação e gatilho de reabertura. Revisar STAB-002 payload completo e o risco de STAB-003 antes de propor fechamento.
3. Anexar resultados, registrar o risco aceito e pedir decisão sobre um candidato identificado. Preparação de inventário e ADR da 0.2 pode seguir em paralelo; ativar o piloto depende da decisão do gate.

| Registro | Valor neste rascunho |
| --- | --- |
| Candidato final / referências dos pacotes | PENDENTE |
| Dono do gate / revisor | A designar |
| Disposição formal de P0 / exceções | PENDENTE |
| Aprovação e data | PENDENTE |

Fontes de escopo e evidência. [Roadmap](../ROADMAP.md) · [Progress](../docs/PROGRESS.md) · [Status atual](STAB-STATUS.md) · [Plano 0.1 no vault](<F:/OBISIDIAN/Ludy/06-Projetos/Skyrim-EverBound/docs/milestones/01-stability.md>) · [Catálogo QA2](<F:/OBISIDIAN/Ludy/06-Projetos/Skyrim-EverBound/docs/qa/TEST-CATALOG.md>)
