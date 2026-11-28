# EVB-003 — Resumo sanitizado de recorrências por subsistema

Fonte: issues e PRs públicos de `tiltedphoques/TiltedEvolution`, capturados em 2026-11-28 (428 issues, 521 PRs; contagens conferidas via GraphQL). Este resumo traz **só números de issue/PR, contagens e descrições genéricas**: sem nomes de usuários, e-mails, handles, caminhos locais, logs ou trechos de dumps. Os dados brutos e a tabela por item ficam fora do repositório (`D:\tmp\everbound-triage`).

## Como ler

- Classe e subsistema foram atribuídos por **palavras-chave no título e nos labels** (heurística). Cada contagem é uma **frequência de relatos**, não de defeitos distintos, nem de defeitos confirmados.
- **Nenhum relato foi reproduzido por nós.** Os "temas recorrentes" abaixo descrevem **o que os relatos dizem**, não a causa. Nenhuma causa raiz é afirmada.
- "Retestar" = issue fechada upstream que merece teste de regressão na baseline v1.8.4 (EVB-004/EVB-011); não é pendência confirmada.
- Baseline: `v1.8.4` = `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`. Delta para `dev` (`13ff0b5a`): 23 commits.

## Totais e distribuição temporal

| Item | Valor |
| --- | ---: |
| Issues (total / abertas / fechadas) | 428 / 73 / 355 |
| PRs (total / mergeados / fechados sem merge / abertos) | 521 / 419 / 86 / 16 |
| Issues criadas em 2021 / 2022 / 2023 / 2024 / 2025 / 2026 | 21 / 298 / 43 / 25 / 24 / 17 |
| Ainda abertas, por ano de criação (2021/22/23/24/25/26) | 5 / 44 / 5 / 4 / 9 / 6 |

Cerca de 70% dos relatos são de 2022 (298/428); 44 das 73 abertas são de 2022 e muitas descrevem versões antigas (1.1–1.5). Isso aumenta a chance de relatos obsoletos, mas **não é evidência de que foram corrigidos**.

## Recorrência por subsistema (issues)

| Subsistema (heurístico) | Total | Abertas | Crash/freeze | Desync | Quest | Candidatas abertas P0?/P1? | Fechadas p/ retestar (desde 2024-06) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Combate, magia, animação | 73 | 15 | 6 | 6 | 2 | 5 | 3 |
| Party, rede, conexão | 64 | 6 | 12 | 0 | 0 | 2 | 1 |
| Atores, células, ownership | 64 | 12 | 7 | 8 | 0 | 7 | 1 |
| UI, overlay, entrada | 51 | 8 | 5 | 0 | 2 | 1 | 2 |
| Inventário, itens, containers | 43 | 7 | 9 | 6 | 0 | 0 | 3 |
| Quests | 29 | 7 | 4 | 1 | 8 | 2 | 4 |
| Launcher, instalação, compatibilidade | 28 | 6 | 3 | 1 | 0 | 0 | 1 |
| Tempo e clima | 20 | 2 | 7 | 0 | 0 | 1 | 1 |
| Servidor, operação, Docker | 11 | 1 | 1 | 1 | 0 | 0 | 0 |
| Fallout 4 (fora de escopo) | 12 | 6 | — | — | — | — | — |
| Não classificado | 33 | 3 | 5 | 0 | 0 | 0 | 1 |

Classes (por título/labels): bug sem classe específica 192; feature/enhancement 112; crash/freeze 59; desync 25; quest 23; Fallout 4 12; corrupção/save 2.

## Temas recorrentes (descrição dos relatos, sem causa raiz)

| Tema | Issues/PRs de referência | Observação |
| --- | --- | --- |
| Atores ou objetos que não aparecem, aparecem duplicados ou para só alguns jogadores | #78, #81, #207 (fechada em favor de #610), #214, #215, #230, #239, #610 | Já há leads no backlog (EVB-015/016/017). PR #891 trata bindings obsoletos de portas/containers |
| Sincronização de equipamento e inventário | #6, #99, #100, #147, #394 (→ #435), #743, #520 | Parte tem PRs mergeados (ex.: #803 na v1.8.4); outros fechados sem vínculo. PRs abertos #913 (drops) e #918 (troca) são mudanças grandes |
| Crashes associados a quests, portas ou objetos específicos | #286, #440, #561, #568, #570, #619 | Relatos pontuais por quest/objeto; vários envolvem mods ou versões antigas; #440 foi fechada por não reproduzir |
| Início e progresso de quests em party | #179, #209, #238, #249, #333, #577, #622, #840; PRs abertos #839, #846 | Há correções reclamadas (#209→#820 e #238→#799, ambos na v1.8.4 segundo `merge-base`) e um commit pós-v1.8.4 no delta |
| Tempo, sleep/wait e data | #180, #305, #467 (PR #953), #587, #866 | #866 é de save offline com script de terceiro (fora de sessão online) |
| Combate, magia e animação de jogadores/NPCs remotos | #144, #225, #241, #548, #680, #689, #810 (PR #898) | Desync visual e de estado; #810 tem hipótese do autor sobre troca de ownership, **não verificada** |
| Launcher, compatibilidade e ambiente | #466, #536, #774, #836, #843, #870, #922 | Gerenciadores de mods, Linux/Proton, GPU e DLLs externas |
| Servidor, operação e Docker | #342 (PR #936), #468, #519, #826, #952 | #952 é crash do servidor Linux em 1.8.4 (aplicável à baseline; não reproduzido) |
| UI e entrada | #109, #182, #210 (corrigida no delta), #245 | Algumas correções existem só na `dev` (PR #939, #945) |

## Prioridade (candidata, sem reprodução)

- **P0? abertas:** #69, #286, #468, #843, #866, #952 (6). #952 está no backlog (EVB-007).
- **P1? abertas:** #70, #71, #180, #215, #230, #239, #548, #577, #610, #622, #741, #810 (12). #610 e #215 estão no backlog (EVB-015/016).
- **Segurança:** a varredura por palavras-chave não encontrou relato de vulnerabilidade explorável nas 428 issues (limitada por palavras-chave); #952 é crítico de disponibilidade, causa não investigada.
- **Corrupção de save:** 2 relatos, ambos fechados (#75, #370).

## Disposição das issues

| Disposição | Fechadas | Abertas |
| --- | ---: | ---: |
| duplicate | 14 | 0 |
| fixed upstream (PR/commit vinculado) | 22 | 0 |
| fixed upstream (claimed: só no comentário de fechamento) | 40 | 0 |
| stale/unverified | 210 | 30 |
| out of scope | 69 | 33 |
| planned | 0 | 10 |
| confirmed | 0 | 0 |

25 issues foram fechadas em lote em 2025-10 como limpeza de backlog ("stale"/"in favor of #N"); isso não prova correção.

## PRs abertos (16)

Planejados para revisão: #929, #891, #913 (rascunho, conflitos), #839 e #846 (quest em party; sobrepostos), #898, #895, #953, #936. Diferidos (features): #879, #918, #931, #942, #947, #948. Sem issue vinculada e precisa de repro: #861. Detalhes na triagem completa.

## Limites

Heurística por palavras-chave; sem reprodução; sem leitura completa de comentários de PRs; o histórico de issues fechadas descreve versões muitas vezes antigas. Nenhum label ou issue foi criado no GitHub.

## Correção (2026-11-28)

A verificação de SHAs (`EVB-FND-03-fix-sha-check.md`) reclassificou a issue #196: o PR vinculado (#227) foi fechado sem merge, então ela não é `fixed upstream`. Valores corrigidos na tabela de disposição: fixed upstream (PR/commit vinculado) 21, stale/unverified 211 (fechadas). Dessas 21, 19 já estão na baseline v1.8.4 e 2 (#210, #940) só no `dev`.
