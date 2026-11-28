# EVB-FND-03 — Confirmação dos SHAs de correção contra a tag v1.8.4

Data: 2026-11-28 · Somente leitura: nada foi commitado, nenhum código foi alterado, nada foi baixado além de metadados públicos.
Baseline: `v1.8.4` = `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`. `dev` = `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0` (23 commits à frente).

## 1. Resumo

- **22 issues "fixed upstream" (PR/commit vinculado)** na EVB-003, por issue: **19 já estão na baseline** (17 com a correção no repositório principal, mais #257 e #473, corrigidas por PRs dos submódulos pinados), **2 só no `dev`** (#210 e #940) e **1 não é correção** (#196: o PR #227 foi **fechado sem merge**). Isso corrige a triagem anterior (seção 6).
- **Leads do backlog:** #952, #610 e #817 não têm PR nem commit de correção em lugar nenhum; #929, #891 e #913 são PRs **abertos e não mergeados** (nem v1.8.4 nem `dev`).
- **Delta v1.8.4..dev:** 9 PRs mergeados só no `dev`, todos com `merge-base --is-ancestor <sha> v1.8.4` = **1** (não é ancestral) e contra o `dev` = **0**. Há 2 correções de crash/freeze (#934, #937) e 1 correção de bloqueio de quest (`83d8080f`) que a baseline **não** tem.

## 2. Método

1. Fechador de cada issue: GraphQL (`closedByPullRequestsReferences(includeClosedPrs: true)` + evento de fechamento). `gh api graphql`.
2. SHA de merge de cada PR: `gh api repos/tiltedphoques/TiltedEvolution/pulls/<N> --jq '[.state,.merged,.merged_at,.merge_commit_sha,.base.ref]|@tsv'` (só metadados; nenhum nome/e-mail foi lido ou gravado).
3. Teste de ancestralidade (clone local, com o remoto `upstream` buscado):
   `git merge-base --is-ancestor <sha> v1.8.4; echo $?` e `git merge-base --is-ancestor <sha> 13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0; echo $?`
   **exit 0 = é ancestral** (a correção está contida) · **exit 1 = não é ancestral**. Antes de cada teste, `git cat-file -e <sha>^{commit}` confirma que o commit existe no clone.
4. Para os 18 commits do delta que são candidatos, `git merge-tree --write-tree --merge-base=<sha>^ v1.8.4 <sha>` (somente leitura: não toca árvore de trabalho, índice nem refs) indica se o commit **aplicaria sem conflito de texto, isolado**, sobre a baseline. Não compila nada.

Limite: PRs mergeados por *squash* têm o `merge_commit_sha` do commit resultante em `dev`; PRs mergeados com commit de merge têm o commit de merge. Em ambos os casos, ancestralidade do SHA implica que a mudança está contida.

## 3. Issues "fixed upstream (PR/commit vinculado)": a correção já está na baseline?

| Issue | Título | Fechada por | Merge/commit SHA | `--is-ancestor` (exit) | Veredito |
| --- | --- | --- | --- | --- | --- |
| #63 | Objects and actors sliding towards a certain direction | PR #901 | `fbf72883015dba9e26bd1539d3af9d33fa794116` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #92 | NPC with wrong face color; not matching to body color. | PR #764 | `7e09f8b410e6fc8e3ce1388d92b64ca4ef4569e2` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #196 | Add passwordProtected flag to master server list | PR #227 (fechado **sem merge**) | `—` | — | **não é correção** (PR não mergeado) |
| #210 | Disable player controls on open menu | PR #939 | `e5e8cafe2bd132933f522ec4837da45332c9d27b` | v1.8.4=1 dev=0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #257 | UI not always showing when pressing F2/RCTRL | tiltedphoques/TiltedHooks#5 (outro repo) | `854cec4a515461df55d64d8f3bc89480536f2962` | submódulo: exit 0 contra o SHA pinado | **JÁ NA BASELINE** (via `Libraries/TiltedHooks` @ `d7c175b`) |
| #281 | Use PopupNotificationService for notifying about a Party invite | PR #318 | `397e3e33024a13ff4db0fa634f84814bd8edb12e` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #321 | UI Doesn't Scale Correctly for Ultrawide Resolution (7680x1440p) | commit | `bf6042a3e5510533de79e746214d9e6809ea597c` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #338 | Implement recycleactor to recreate persistent randomised NPCs to ensur | PR #892 | `abefcb08583aee8a19b99215633f4d18d6eadafd` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #384 | Max player count in server list UI | PR #318 | `397e3e33024a13ff4db0fa634f84814bd8edb12e` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #399 | Network Stats orientation  | PR #924 | `34cb0254fcbc31ee4d3747e2e61a74af543df638` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #407 | Support multiple localization files | PR #318 | `397e3e33024a13ff4db0fa634f84814bd8edb12e` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #448 | Argonian NPCs with mismatched heads | PR #764 | `7e09f8b410e6fc8e3ce1388d92b64ca4ef4569e2` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #473 | [Gameserver Config] Add option to force ipv4 usage | tiltedphoques/TiltedConnect#8 (outro repo) | `b8467bafc120dccb1e8bd075f7fc607cee6f5c8a` | submódulo: exit 0 contra o SHA pinado | **JÁ NA BASELINE** (via `Libraries/TiltedConnect` @ `e6f5759`) |
| #598 | Vilkas's training - never ends combat. | commit | `53b58231f3cee55d9252f471bc0cf56f276a8283` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #639 | Leveled Actor baseref sync | PR #882 (fechado **sem merge**) | `—` | — | **não é correção** (PR não mergeado) |
| #639 | Leveled Actor baseref sync | PR #892 | `abefcb08583aee8a19b99215633f4d18d6eadafd` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #700 | Inventory glitch when thrown in jail | PR #893 | `59669245742eec942fc1d480d6d45c3d617f895b` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #791 | Sanguine Rose sync issue | PR #894 | `5aec34878938994edcb8d292b3eea8661e680040` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #838 | Woodcutting can get stuck bug with vanilla ResourceFurnitureScript | PR #841 | `bdcdb7b387a0b0aac7e67e6c050edf8e8a5d2f54` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #863 | hkb (havok behavior) crash - 0x140B04CF2 (1.6.1170) | PR #917 | `115b5019609b96eb9d63bbd03962043c30437dc8` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #871 | [UI] Obfuscate password field in connection menu | PR #873 | `a54c4010d522458a73c263391d3986791d6a6071` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #878 | Some exterior spawns don't knock player unstuck and freezes temporaril | PR #875 | `97dc28ad369943ec906bbd527fedd2cd2406cdb1` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #878 | Some exterior spawns don't knock player unstuck and freezes temporaril | commit | `2e52a704354a953276ff0b707890fb9a640376cb` | v1.8.4=0 dev=0 | **JÁ NA BASELINE** |
| #940 | Persistent stuttering every 1000ms potentially caused by STR's custom  | PR #945 | `ed46728c44b10844b64948b2b6bf9150b0a02cb2` | v1.8.4=1 dev=0 | **SÓ NO `dev`** (depois de v1.8.4) |

Leitura: **issues #257 e #473** foram fechadas por PRs dos submódulos `TiltedHooks#5` e `TiltedConnect#8`; os SHAs de merge (`854cec4a…`, `b8467baf…`) são ancestrais dos commits pinados pela v1.8.4 (`d7c175b…`, `e6f5759…`; `git -C Libraries/<sub> merge-base --is-ancestor`, exit 0 nos dois). **Issue #196:** o PR vinculado (#227) está `state=closed, merged=false`; não há SHA de correção. **Issue #639:** o PR #882 também foi fechado sem merge; a correção vem do #892.

## 4. Leads do backlog

| Item | Estado (2026-11-28) | SHA de correção | Veredito |
| --- | --- | --- | --- |
| Issue #952 (crash openssl, servidor Linux) | aberta; 0 PRs vinculados (GraphQL `closedByPullRequestsReferences` = 0); 0 commits do histórico citam `#952` | nenhum | **sem correção em lugar nenhum** (nem v1.8.4 nem `dev`). `xmake.lua` e o submódulo `Libraries/TiltedConnect` são idênticos em v1.8.4 e `dev` |
| Issue #610 (jogadores invisíveis) | aberta; 0 PRs vinculados; 0 commits citam `#610` | nenhum | **sem correção declarada.** O PR #932 (ownership, só no `dev`) mexe em temas vizinhos, mas **nenhuma ligação com #610 foi verificada** |
| Issue #817 (CommonLibSSE) | aberta; proposta, não defeito | nenhum | n/a |
| PR #929 (null-check de magia/encantamento) | **aberto, não mergeado**; `merge_commit_sha` da API = `c4fa997d7f3dd5da6f3bd82da21a63789e941009` (referência de teste de merge do GitHub, existe no clone: False) | nenhum | **não está na baseline nem no `dev`** |
| PR #891 (bindings de portas/containers) | **aberto, não mergeado**; `merge_commit_sha` = `73d571b531dd7634407efadea20fc53c7c4cee3e` (existe no clone: False) | nenhum | **não está na baseline nem no `dev`** |
| PR #913 (drops de itens) | **aberto (rascunho), não mergeado**; `merge_commit_sha` vazio | nenhum | **não está na baseline nem no `dev`** |

## 5. Delta v1.8.4..dev

### 5.1 PRs mergeados após a tag

| PR | Tema | Tipo | Merge SHA (`gh api`) | Mergeado em | exit v1.8.4 | exit dev | Veredito |
| --- | --- | --- | --- | --- | ---: | ---: | --- |
| #932 | Fechamento de lacunas de ownership/inventário | fix (ownership/sync) | `8b2b1b0cd9fc53ab7518a2c980486d07e5edea97` | 2026-11-06 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #934 | Crash com waypoint sem worldspace | fix de crash | `cc4a108ad41828663df0d8a382ad38f03a17efa1` | 2026-10-24 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #935 | Invocações não dão itens de morte | fix (gameplay) | `4ffec0a742c6ad1a4956d85677e8b70fdd27968a` | 2026-11-12 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #937 | Freeze por lock de `ExtraDataList` vazado | fix de crash/freeze | `25a0049a00900b8714e105f795380caf33678012` | 2026-10-27 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #939 | Cliques/scroll em menus sem pause chegam ao jogador | fix (UI/entrada) | `e5e8cafe2bd132933f522ec4837da45332c9d27b` | 2026-10-31 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #941 | Config de servidor que desliga comandos de console | feature (servidor) | `0698f159693efd0f5bba4d6c4969b66eb3b7936e` | 2026-11-05 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #945 | F2 UI em ultrawide + bump `TiltedUI` | UI | `ed46728c44b10844b64948b2b6bf9150b0a02cb2` | 2026-11-05 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #946 | Detect Life mostra outros jogadores | feature/fix pequeno | `9f9ee187dd049567d0af69abc22572bc76aa5972` | 2026-11-05 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |
| #950 | Angular 22 + Node 26 | build/UI | `35ea49bff0be19921e3d1b21bb73d3919f350828` | 2026-11-13 | 1 | 0 | **SÓ NO `dev`** (depois de v1.8.4) |

### 5.2 Saída literal dos testes (exit codes)

O formato é `git merge-base --is-ancestor <sha> <ref>; echo $?`; `v1.8.4` = `54b3a858…`, `13ff0b5a` = `dev`:

```text
PR #318  397e3e33024a13ff4db0fa634f84814bd8edb12e  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #764  7e09f8b410e6fc8e3ce1388d92b64ca4ef4569e2  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #841  bdcdb7b387a0b0aac7e67e6c050edf8e8a5d2f54  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #873  a54c4010d522458a73c263391d3986791d6a6071  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #875  97dc28ad369943ec906bbd527fedd2cd2406cdb1  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #892  abefcb08583aee8a19b99215633f4d18d6eadafd  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #893  59669245742eec942fc1d480d6d45c3d617f895b  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #894  5aec34878938994edcb8d292b3eea8661e680040  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #901  fbf72883015dba9e26bd1539d3af9d33fa794116  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #917  115b5019609b96eb9d63bbd03962043c30437dc8  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #924  34cb0254fcbc31ee4d3747e2e61a74af543df638  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0
PR #932  8b2b1b0cd9fc53ab7518a2c980486d07e5edea97  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #934  cc4a108ad41828663df0d8a382ad38f03a17efa1  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #935  4ffec0a742c6ad1a4956d85677e8b70fdd27968a  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #937  25a0049a00900b8714e105f795380caf33678012  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #939  e5e8cafe2bd132933f522ec4837da45332c9d27b  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #941  0698f159693efd0f5bba4d6c4969b66eb3b7936e  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #945  ed46728c44b10844b64948b2b6bf9150b0a02cb2  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #946  9f9ee187dd049567d0af69abc22572bc76aa5972  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
PR #950  35ea49bff0be19921e3d1b21bb73d3919f350828  --is-ancestor v1.8.4 -> 1   --is-ancestor 13ff0b5a -> 0
commit    bf6042a3e5510533de79e746214d9e6809ea597c  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0   (fecha #321)
commit    53b58231f3cee55d9252f471bc0cf56f276a8283  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0   (fecha #598)
commit    2e52a704354a953276ff0b707890fb9a640376cb  --is-ancestor v1.8.4 -> 0   --is-ancestor 13ff0b5a -> 0   (fecha #878)
```

Reprodução: `git merge-base --is-ancestor 25a0049a00900b8714e105f795380caf33678012 v1.8.4; echo $?` imprime `1`; com `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0` imprime `0`.

### 5.3 Os 23 commits (`git log --oneline v1.8.4..13ff0b5a`) e candidatos a backport

Classificação por assunto e arquivos tocados (`git show --stat`). "merge-tree isolado" = o commit sozinho sobre `v1.8.4` (0 = sem conflito de texto; 1 = conflito porque depende de commit anterior; `—` = não testado: docs/feature descartada). **Nenhum backport foi feito.** Nenhuma compilação foi feita com esses commits.

| Commit | Data | Assunto | Classe | PR | exit v1.8.4 | merge-tree isolado (exit) | Backport avaliado no 0.1? |
| --- | --- | --- | --- | --- | ---: | ---: | --- |
| `13ff0b5a` | 2026-11-13 | sv.json: update `PLAYER_MANAGER` | i18n/UI (sv.json) | - | 1 | — | não |
| `452a3d88` | 2026-11-13 | ConsoleCommandGuard.cpp: `fov`, `help`, `clear` | fix pequeno (console `fov/help/clear`); depende de `0698f159` | - | 1 | 1 | não (depende de feature) |
| `35ea49bf` | 2026-11-13 | Upgrade the UI to Angular 22 and Node 26 (#950) | build/UI (Angular 22, Node 26, lockfile, `windows.yml`) | #950 | 1 | — | NÃO (lockfile v9 incompatível com a baseline; traz mudança de CI) |
| `4ffec0a7` | 2026-11-12 | Don't give summons death items (matching vanilla behavior) (#935) | fix (gameplay: invocações sem itens de morte) | #935 | 1 | 0 | avaliar (5 linhas, baixo risco) |
| `8b2b1b0c` | 2026-11-06 | Merge pull request #932 from miredirex/fix/ownership-epoch-gaps | merge do PR #932 (ownership/inventário) | #932 | 1 | — | ver as 6 commits abaixo (avaliar como bloco) |
| `9f9ee187` | 2026-11-06 | Show other players with Detect Life and keep it to the caster (#946) | feature/fix (Detect Life) | #946 | 1 | 0 | não prioritário |
| `ed46728c` | 2026-11-05 | Make the F2 UI usable on ultrawide screens (#945) | UI (ultrawide) + bump do submódulo `TiltedUI` | #945 | 1 | 0 | avaliar depois (muda submódulo; liga-se a #940, fechada por vínculo) |
| `0698f159` | 2026-11-05 | Add a server setting that turns off typed console commands (#941) | feature de servidor (desliga comandos digitados) | #941 | 1 | 0 | não (feature; muda `ServerSettings`) |
| `711ca1b8` | 2026-11-02 | Fix other players' heads staying stuck after leaving third person | fix visual (cabeça presa ao sair da 3ª pessoa) | - | 1 | 1 | não prioritário |
| `d0c21cb8` | 2026-11-02 | Sync where other players are looking (look-at direction) | feature (sync do olhar) | - | 1 | 1 | não |
| `462cd654` | 2026-11-02 | Show other players' aim pitch when drawing a bow | feature/polish (pitch ao puxar arco) | - | 1 | 0 | não |
| `baef2683` | 2026-11-01 | Update AGENTS.md | docs (AGENTS.md) | - | 1 | — | não |
| `83d8080f` | 2026-10-31 | Fix a failed quest start ending the quest for the whole party | fix de quest blocker (início falho de quest encerrava a quest para o grupo) | - | 1 | 0 | SIM, avaliar (2 arquivos; sobrepõe PRs abertos #839/#846) |
| `e5e8cafe` | 2026-10-31 | Stop clicks and scrolling in unpaused menus reaching the player (#939) | fix UI/entrada (cliques/scroll em menus sem pause) | #939 | 1 | 0 | SIM, avaliar (3 arquivos; fecha #210 por vínculo) |
| `25a0049a` | 2026-10-27 | Fix freezes caused by a leaked `ExtraDataList` lock (#937) | fix de crash/freeze (lock vazado de `ExtraDataList`; troca primitives por `BSAtomic`) | #937 | 1 | 0 | SIM, avaliar (14 arquivos; revisar ABI/threads) |
| `5a870f03` | 2026-10-27 | Fix README badges | docs (badges do README) | - | 1 | — | não |
| `cc4a108a` | 2026-10-24 | Fix a crash when a party member's waypoint has no worldspace (#934) | fix de CRASH (waypoint de membro da party sem worldspace) | #934 | 1 | 0 | SIM, prioridade (2 arquivos) |
| `ea11e634` | 2026-10-21 | Move client ownership epoch checks into `OwnershipSystem` | refactor/fix (ownership epoch em `OwnershipSystem`) | #932 | 1 | 1 | SIM, como bloco #932 |
| `21d85fa6` | 2026-10-21 | Resolve inventory hook ownership on the main thread | fix (ownership de hook de inventário na main thread) | #932 | 1 | 1 | SIM, como bloco #932 (liga com EVB-011) |
| `b1f70409` | 2026-10-21 | Prevent duplicate owners after the server removes an actor | fix (donos duplicados após o servidor remover ator) | #932 | 1 | 0 | SIM, como bloco #932 (liga com EVB-016/#214) |
| `121c25b5` | 2026-10-21 | Keep equipment changes received before an actor's 3D loads | fix (equipamento recebido antes do 3D carregar) | #932 | 1 | 1 | SIM, como bloco #932 |
| `e44ab60c` | 2026-10-21 | Fix NPCs losing outfits equipped during their assignment | fix (NPCs perdendo roupas; **novas mensagens** `Request/NotifyInventorySnapshot`) | #932 | 1 | 1 | SIM, como bloco #932 (muda protocolo) |
| `2e74896c` | 2026-10-21 | Stop remote actors ignoring updates after a missed transfer | fix (atores remotos ignorando updates após transferência perdida) | #932 | 1 | 0 | SIM, como bloco #932 |

### 5.4 Recomendação: o que avaliar para backport no 0.1 (sem executar nada agora)

Critério: reduz crash/freeze/desync/bloqueio de quest, é pequeno e não muda o protocolo, ou é um bloco coerente. Cada item exige compilação, `run-unit-tests.ps1` e teste em jogo (EVB-004/QA) **antes** de qualquer decisão; a ordem abaixo é de avaliação, não de aplicação.

| Ordem | Candidato | Por quê | Riscos / observações |
| ---: | --- | --- | --- |
| 1 | `cc4a108a` (#934), crash de waypoint sem worldspace | Crash confirmado por commit do próprio upstream; 2 arquivos; merge-tree limpo | Não verificado em jogo |
| 2 | `25a0049a` (#937), freeze por lock de `ExtraDataList` | Freeze; merge-tree limpo | 14 arquivos; remove `Primitives.*` e adiciona `BSAtomic.*`; revisar ABI/threads (EVB-011) |
| 3 | `83d8080f`, falha ao iniciar quest encerra a quest do grupo | Quest blocker; 2 arquivos | Sobrepõe os PRs abertos #839/#846; escolher uma só abordagem |
| 4 | Bloco #932 (`2e74896c`, `b1f70409`, `121c25b5`, `e44ab60c`, `21d85fa6`, `ea11e634`) | Ownership/duplicatas/equipamento; **o branch inteiro (`8b2b1b0c^2`) faz merge limpo sobre v1.8.4** (`git merge-tree --write-tree v1.8.4 8b2b1b0c^2`, exit 0); commits isolados conflitam porque dependem uns dos outros | 31 arquivos, +564/−244 (diff do branch); `e44ab60c` adiciona mensagens de rede (muda o protocolo); só no `dev` desde 2026-11-06. Maior valor para EVB-015/016/017, mas exige testes de ownership |
| 5 | `e5e8cafe` (#939), cliques/scroll em menus sem pause | Entrada vazando; 3 arquivos | Fecha #210 só por vínculo |
| 6 | `4ffec0a7` (#935), invocações sem itens de morte | Comportamento vanilla; 5 linhas | Baixa prioridade |

Não backportar no 0.1: `35ea49bf` (Angular 22/Node 26: troca lockfile para v9 e `windows.yml`; incompatível com a baseline pnpm 9), features (`0698f159`, `452a3d88`, `d0c21cb8`, `462cd654`, `9f9ee187`), polimento visual (`711ca1b8`, conflita), docs/i18n (`baef2683`, `5a870f03`, `13ff0b5a`). `ed46728c` (ultrawide, bump de `TiltedUI`) fica para depois por mexer em submódulo.

Alternativa ao backport pontual: tratar #932 e os demais como um **upstream-sync** revisado (docs/UPSTREAM.md) em vez de cherry-picks, caso o 0.1 queira absorver o `dev` inteiro; decisão do Luiz.

## 6. Correções à triagem EVB-003

- "22 `fixed upstream`" = 17 (repositório principal, já na baseline) + 2 (#257 e #473, PRs de submódulos pinados, já na baseline) + 2 (#210 e #940, só no `dev`) + 1 (**#196, falso positivo**: PR fechado sem merge; passa a `stale/unverified`).
- Os demais campos da EVB-003 não mudam. O relatório da triagem e o resumo sanitizado receberam uma nota de correção.

## 7. Limites

- Ancestralidade prova que o commit está contido na árvore da tag, **não** que o defeito deixou de ocorrer; nada foi reproduzido nem testado em jogo.
- `closedByPullRequestsReferences` reflete o vínculo declarado no GitHub (palavra-chave de fechamento), não validação humana da correção.
- `merge-tree` testa só conflito textual; não testa compilação nem comportamento.
- Os `merge_commit_sha` de PRs abertos são referências temporárias do GitHub e não representam correção aplicada.
