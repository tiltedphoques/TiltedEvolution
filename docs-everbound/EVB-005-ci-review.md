# EVB-005 — Revisão de CI/build (baseline v1.8.4)

Data: 2026-11-28 · Árvore: `everbound-dev` = `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (= `v1.8.4`) · Somente leitura: nenhum workflow foi editado nem executado.
Método: leitura dos 5 arquivos de `.github/workflows` na baseline (`git show v1.8.4:` / working tree), `git diff v1.8.4 13ff0b5a -- .github`, leitura de `xmake.lua`/`Code/**/xmake.lua`/`Dockerfile`, e consultas somente leitura ao GitHub (`gh api`). Itens marcados **[não verificado]** dependem de execução que não ocorreu.

## 1. Matriz de workflows (v1.8.4)

| Workflow | Triggers | Jobs / runners | Alvos construídos | Saídas |
| --- | --- | --- | --- | --- |
| `windows.yml` "Build windows" | `pull_request` (qualquer base); `push` em `master`; `workflow_call` (inputs: `build-mode` padrão `releasedbg`, `skyrim-version` padrão `latest`, `upload-build-for-next-job`) | `build`: `windows-2022`, x64, shell bash | `xmake config --plat=windows --arch=x64 --mode=$BUILD_MODE --skyrim_version=...`, `xmake -y` (**todos** os alvos, inclui testes), `xmake install -o distrib`; `SkyrimTogetherServer.exe --generate-config`; UI: `pnpm install` + `pnpm deploy:production` | Se `upload-build-for-next-job`: zip jogável + zip de `.pdb` (`SkyrimTogether.pdb`, `SkyrimTogetherServer.pdb`), `upload-artifact@v7`, retenção 7 dias |
| `windows-playable-build.yml` | `workflow_dispatch`; `schedule` sex 13:00 UTC; `push` em `master`; `workflow_call` | `build-windows`: reutiliza `windows.yml`, matriz `skyrim-version` = `latest`, `1.6.1170`, `build-mode: release`, `upload: true`. Guard: `repository_owner == 'tiltedphoques' \|\| event != schedule` (cron desligado em forks) | idem | 4 artefatos (2 versões × zip + símbolos) |
| `linux.yml` "Build linux" | `pull_request`; `push` em `master`; `workflow_call` (`build-mode`, `upload-build-for-next-job`) | `build`: matriz `amd64`/`ubuntu-24.04` e `arm64`/`ubuntu-24.04-arm` | `xmake config --mode=$BUILD_MODE`, `xmake -y` (todos os alvos da plataforma, inclui `TPTests` e `*_Tests`), `xmake install -o packaged`; confere arquitetura com `file`; `--generate-config` | Se `upload`: `SkyrimTogetherServer-<ver>-linux-<arch>.tar.gz`, retenção 1 dia |
| `release.yml` | `push` de tag `v[0-9]+.[0-9]+.[0-9]+` | `build-windows` (→ playable-build), `build-linux` (release, upload), `publish` (`ubuntu-24.04`, `permissions: contents: write` só neste job) | — | `gh release create --verify-tag --generate-notes`, título "Skyrim Together <ver>"; confere a existência de 6 assets esperados |
| `docker-server-image.yml` | `workflow_dispatch`; `schedule` sex 13:00 UTC (com guard de owner); `push` de tag `v*.*.*` (**sem** guard) | `build`: `ubuntu-latest` amd64 e `ubuntu-24.04-arm` arm64, `timeout 45min`; `merge-and-push`: `ubuntu-latest`, `timeout 5min` | `Dockerfile` (debian:12; `xmake config -m release`, `xmake -y`, `xmake install`) | Push por digest + manifesto multi-arch em `tiltedphoques/st-reborn-server` (Docker Hub; exige `DOCKERHUB_USERNAME/TOKEN`) |

Delta v1.8.4 → dev (`13ff0b5a`) em `.github`: só `windows.yml` (pnpm `version: 9` → `package_json_file: Code/skyrim_ui/package.json`; Node `lts/iron` → `lts/lithium`). **Na baseline v1.8.4 a CI usa pnpm 9 e Node `lts/iron`** (Node 20, confirmado em `nodejs.org/dist/index.json`: Iron = v20, Lithium = v26). Os outros 4 workflows são idênticos nas duas revisões.

## 2. Pins e versões (verificados)

| Item | Valor na CI | Observação |
| --- | --- | --- |
| xmake | `3.1.0` (setup-xmake `@v1`) | `xmake.lua`: `set_xmakever("3.0.0")`. O `Dockerfile` instala xmake via `curl … shget.text \| bash` **sem versão** → diverge da CI |
| Runners | `windows-2022`, `ubuntu-24.04`, `ubuntu-24.04-arm`, `ubuntu-latest` | `ubuntu-latest` (docker) é móvel |
| UI na baseline | Angular `^16.1.2`, TypeScript `~5.1.3`, `pnpm-lock.yaml` lockfileVersion `6.0`; CI com pnpm 9 / Node 20 | Ambiente local do plano tem Node 24 e pnpm 12.16.1: **[não verificado]** se instala a UI da baseline |
| Scripts da UI | existem `lint`, `e2e`, `format`; **não há script `test`** | `lint` não é chamado na CI |
| Versões de actions (tags usadas × último release) | checkout `@v7` (v7.0.1), cache `@v6` (v6.1.0), upload-artifact `@v7` (v7.0.2), download-artifact `@v8` (v8.0.2), setup-node `@v7` (v7.1.0), pnpm/action-setup `@v6` (v6.1.1), docker setup-buildx `@v4`, login `@v4`, build-push `@v7`, metadata `@v6`, setup-xmake `@v1` | Todas as tags existem (consulta `releases/latest`). **Nenhuma action está fixada por SHA**; `sha_pinning_required: false` no fork |
| Toolchain MSVC | a imagem `windows-2022` traz VS 2022 | O autor do PR upstream #891 relata falha de `constinit` em `MemoryLayout.cpp:35` com MSVC 14.51 (VS 2026) — **relato de terceiro, não verificado**; a CI atual não usa essa toolchain |

## 3. Gaps verificados

| # | Achado | Evidência |
| --- | --- | --- |
| G1 | **Testes unitários não são executados em nenhum workflow.** Construção: o `xmake -y` compila todos os alvos (os alvos de teste estão no build: `Code/xmake.lua` inclui `tests` e `components`; o passo "Remove unnecessary build files" faz `rm -f …/*Tests.exe`, ou seja, os executáveis de teste são gerados no diretório de build). Execução: `grep -rniE "xmake (run\|test)\|TPTests\|_Tests\|ng test" .github` → **sem resultados** | `.github/workflows/*.yml` |
| G2 | Alvos de teste existentes: `TPTests` (Catch2, `Code/tests`) e `Console_Tests`, `ESLoader_Tests`, `Resources_Tests` (gtest, `Code/components/*`). `Code/base/tests/*.cpp` (IniSettingTests) é compilado dentro do `BaseLib` estático por `add_files("**.cpp")`, sem executável de teste dedicado nos arquivos lidos | `Code/tests/xmake.lua`, `Code/components/xmake.lua`, `Code/base/xmake.lua` |
| G3 | **`catch2` não é declarado em `add_requires` no `xmake.lua` raiz** (o `TPTests` usa `add_packages("catch2")` e `#include <catch2/catch.hpp>`; a busca por `catch2` só retorna o próprio `Code/tests`). Se o pacote vem de forma transitiva ou não, **[não verificado]**; o EVB-002 mostrará | `git grep catch2` |
| G4 | Smoke de runtime limitado: só `--generate-config` do servidor (Windows e Linux). Não há teste de handshake/conexão, nem lint/teste da UI | `windows.yml`, `linux.yml` |
| G5 | **Triggers presos a `master`**: `push` em `master` apenas. Pushes em `dev`/`everbound-dev` só têm CI via PR. `pull_request` sem filtro de base cobre PRs para qualquer branch | `windows.yml:7`, `linux.yml:7`, `windows-playable-build.yml:10` |
| G6 | **Release exige tag no tip de `master`**: passo "Checkout master on tag push" faz `test HEAD == origin/master`; falha se a tag não estiver em `master`. No fork, o branch padrão é `dev` e `everbound-dev` não existe no remoto → tags de release da linha Everbound falhariam | `windows.yml:51-55`, `linux.yml:46-50` |
| G7 | **`docker-server-image.yml` dispara em tag e em `workflow_dispatch` sem guard de owner**; a imagem é fixa em `tiltedphoques/st-reborn-server` e usa secrets Docker Hub. O fork tem 0 secrets (`gh api …/actions/secrets` → `total_count: 0`), então falharia ao logar, mas **qualquer tag `vX.Y.Z` no fork aciona o workflow** | `docker-server-image.yml:13,17,22` |
| G8 | `release.yml` e `windows-playable-build.yml` não têm guard de owner (só o `schedule`); tag `vX.Y.Z` no fork cria release real com `GITHUB_TOKEN`; nome do release/artefatos usa "Skyrim Together"/`SkyrimTogetherReborn` (não renomeado) | `release.yml:44`, `windows.yml` |
| G9 | **Duplicação de execuções em push para `master`**: `windows.yml` (push) e `windows-playable-build.yml` (push, que chama `windows.yml` 2×) rodam em paralelo (3 builds Windows) | triggers dos dois arquivos |
| G10 | **Proveniência de artefatos fraca**: sem `attest`/checksums no workflow (`grep attest\|sha256` só retorna digests de imagem Docker), tags de actions mutáveis, sem `permissions:` de nível raiz em `windows.yml`/`linux.yml`/`docker` (usam o padrão do repositório/organização), retenção de artefato 7 d (windows) e 1 d (linux). O passo "Verify release assets" só checa a existência dos arquivos | grep nos workflows |
| G11 | Cache do xmake sem `restore-keys` (chave `hashFiles('**/xmake.lua')`; qualquer mudança de `xmake.lua`, inclusive de submódulo, invalida tudo) | `windows.yml:63-67`, `linux.yml:53-57` |
| G12 | `Dockerfile` usa `debian:12` + xmake sem versão; `docker-multiarch-build.sh` referencia `Dockerfile.builder`, que **não existe** no repositório | `ls Dockerfile.builder` → erro |
| G13 | Sem `concurrency` (PRs repetidos não cancelam execuções antigas) e `windows.yml`/`linux.yml` sem `timeout-minutes` (padrão do GitHub: 360 min) | grep |
| G14 | O repositório `.github` tem só `workflows/` e `ISSUE_TEMPLATE/`: **sem** `CODEOWNERS`, dependabot ou PR template | `git ls-files .github` |

## 4. Estado do fork no GitHub (somente leitura)

- `Luudzy/SkyrimEverbound`: público, `fork: true`, branch padrão `dev`; branches remotos incluem `dev`, `master` e outros herdados; **`everbound-dev` não existe no remoto**.
- Actions habilitadas (`allowed_actions: all`), **0 workflows registrados e 0 execuções** (`total_count` = 0 nos dois). Portanto **nenhum check jamais rodou no fork**; nomes de checks e comportamento do runner são **[não verificados]**.
- Proteção de branch: `dev` e `master` → "Branch not protected" (HTTP 404). Nenhum check obrigatório configurado.
- Secrets de Actions: 0.

## 5. Checks obrigatórios recomendados por PR (propostos, ainda não implementados)

Nomes de status devem ser confirmados após a primeira execução (provavelmente `Build windows / build (windows-2022, x64)`, `Build linux / build (amd64, ubuntu-24.04)`, `Build linux / build (arm64, ubuntu-24.04-arm)` — **[não verificado]**).

| Check | Hoje | Recomendação |
| --- | --- | --- |
| Build Windows x64 (`releasedbg`, `latest` + `1.6.1170`) | existe só para `latest` no PR | **Obrigatório**; incluir a variante `1.6.1170` no PR ou ao menos em `push` da branch de integração |
| Build Linux amd64 e arm64 | existe | **Obrigatório** |
| Testes unitários (`xmake build TPTests && xmake run TPTests`; `Console_Tests`, `ESLoader_Tests`, `Resources_Tests`) em Windows e Linux | **não existe (G1)** | **Obrigatório**, após o EVB-002 confirmar quais alvos passam hoje na baseline (resolver G3 antes) |
| Geração de config do servidor | existe | manter |
| Build da UI + `ng lint` | build existe; lint não | build obrigatório; lint recomendado se passar na baseline |
| Geração de artefato com SHA-256 e `.pdb` pareado ao SHA do build | parcial | gerar `SHA256SUMS` e anexar; (re)avaliar `attest-build-provenance` |

## 6. Checklist de ajustes propostos (nenhum aplicado)

1. Adicionar `everbound-dev` (e `main` quando existir) aos `push.branches` de `windows.yml`/`linux.yml`; trocar a checagem "tag == `origin/master`" por uma regra para a linha de release Everbound (decisão do Luiz sobre o nome do branch estável).
2. Incluir passo de testes unitários (G1) e, se necessário, declarar `catch2` no `xmake.lua` (G3) — só depois do EVB-002.
3. Proteger o fork contra disparos acidentais: guard `github.repository_owner` em `release.yml`, `docker-server-image.yml` (tag e dispatch) até haver registry/nome próprios; trocar `REGISTRY_IMAGE`.
4. `permissions: contents: read` no topo de cada workflow; `concurrency` com cancelamento em PR; `timeout-minutes`.
5. Fixar actions por SHA (G10) e documentar versão de xmake/Node/pnpm **por branch** (baseline: pnpm 9, Node 20/Iron).
6. Eliminar a duplicação de builds em push para `master` (G9).
7. Fixar xmake no `Dockerfile` e remover/corrigir a referência a `Dockerfile.builder` (G12).
8. Habilitar proteção de branch com os checks da seção 5 somente quando o Luiz aprovar (GOVERNANCE.md: "defaults e proteção após aprovação do dono do fork").

## 7. Limites

Nenhum workflow foi executado, e o fork nunca rodou Actions: tempos, cache e nomes de checks são desconhecidos. Não verifiquei imagens de runner (versão do MSVC em `windows-2022`) nem a compilabilidade de `TPTests`. As "recomendações" são propostas, não decisões.
