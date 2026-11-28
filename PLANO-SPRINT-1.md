# Plano de Execucao — Sprint 1 (Foundation / Milestone 0.0.1)

**Projeto:** Skyrim Everbound (fork de `tiltedphoques/TiltedEvolution`)  
**Repo:** `D:\projetos\skyrimeverbound` (`origin`: `Luudzy/SkyrimEverbound`, `upstream`: `tiltedphoques/TiltedEvolution`)  
**Documentacao base:** `<vault do dono>\06-Projetos\Skyrim-EverBound` (`README.md`, `ROADMAP.md`, `docs/BACKLOG.md`, `docs/DEVELOPMENT.md`, `docs/TESTING.md`, `docs/ARCHITECTURE.md`, `docs/NETWORK.md`, `docs/UPSTREAM.md`, `docs/qa/REPORT_TEMPLATE.md`)  
**Regra da Sprint:** `EVB-001 -> EVB-002 -> EVB-003/004/005 -> EVB-006`. Nenhuma reescrita invasiva de engine/rede antes da baseline medida. Nenhum commit/push sem autorizacao explicita do Luiz.

---

## 1. Diagnostico Verificado do Ambiente Local (2026-11-27)

| Item | Estado verificado na maquina | Impacto / Acao necessaria |
| --- | --- | --- |
| **Git / Branch atual** | Branch `dev` em `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0` (a frente de `v1.8.4`). `everbound-dev` ainda nao existe. | EVB-001 deve criar `everbound-dev` a partir da tag `v1.8.4`, sem perder `dev`. |
| **Tag `v1.8.4`** | Presente localmente: `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (bate com `54b3a85` de `docs/UPSTREAM.md`). | Confirmar `git fetch upstream --tags` e validar SHA antes de ramificar. |
| **Submodulos (em `dev`)** | Inicializados: `TiltedConnect` (`e6f5759`), `TiltedHooks` (`d7c175b`), `TiltedReverse` (`55ee3f2`), `TiltedUI` (`c7789de`). | Ao mudar para `v1.8.4`, rodar `git submodule update --init --recursive` e registrar os SHAs exatos de `v1.8.4`. |
| **Visual Studio** | **VS 2022 NAO encontrado.** Instalado: **Visual Studio Community 2026** (`18.7.3+11925.98`, Dev18, `F:\VISUAL STUDIO\fds`). | **Risco para EVB-002:** `docs/DEVELOPMENT.md` e `windows.yml` miram VS 2022 (`windows-2022`). Testar xmake com VS 2026; se houver quebra de toolchain/pacotes, instalar VS 2022 Build Tools (v143). |
| **xmake** | **NAO instalado / ausente do PATH** (`C:\Program Files\xmake` e `%LOCALAPPDATA%\xmake` inexistentes). `xmake.lua` exige `>= 3.0.0` (CI usa `3.1.0`). | **Bloqueador de EVB-002:** instalar `xmake` 3.1.0 (ou >= 3.0.0) antes do build baseline. |
| **Node.js / pnpm** | `node v24.18.0`, `pnpm 12.16.1`. (`Code/skyrim_ui/package.json` declara `pnpm@12.18.0`, Angular 22). | Pronto para build da UI; validar se `pnpm install` roda limpo com `12.16.1` ou via corepack (`12.18.0`). |
| **GitHub CLI (`gh`)** | `gh 2.106.0` instalado e autenticado como `Luudzy` (HTTPS). | Pronto para EVB-003 imediatamente. |
| **Python** | `Python 3.10.11` instalado. | Disponivel para scripts auxiliares (`Tools/Scripts/`). |

---

## 2. Ordem de Execucao e Dependencias

```text
[Onda 1 - Imediata]
  Neon 2      : EVB-001 (pin v1.8.4, branch everbound-dev, SHAs)
  Sonnet #2   : EVB-003 (export/triagem issues+PRs upstream via gh, fora do repo)
  Sol 6.2 #2  : EVB-004 (parte A: roteiro de QA/cenarios) + EVB-006 (parte A: auditoria CrashHandler/PDB)

[Onda 2 - Apos EVB-001]
  Neon 2      : EVB-002 (instalar xmake, build C++ releasedbg + UI + testes unitarios)
  Sonnet #2   : EVB-005 (revisao de .github/workflows na arvore v1.8.4 vs dev)

[Onda 3 - Apos EVB-002 (binarios + PDBs prontos)]
  Sol 6.2 #2  : EVB-004 (parte B: smoke 2 clientes + coleta de baseline quantitativa)
  Sol 6.2 #2  : EVB-006 (parte B: validacao de simbolizacao com PDBs reais + fluxo de redacao)
```

**Justificativa da distribuicao:** A divisao sugerida e otima e evita conflito de arquivos/git:
- **Neon 2** controla o estado do working tree (`everbound-dev`) e o build local (`EVB-001`, `EVB-002`).
- **Sonnet #2** trabalha sem tocar no codigo-fonte: `EVB-003` grava dados brutos **fora** do repo e `EVB-005` audita `.github/workflows`.
- **Sol 6.2 #2** foca em qualidade e diagnostico (`EVB-004`, `EVB-006`), preparando roteiros durante a Onda 1 e executando medicoes/validacao de simbolos assim que `EVB-002` entregar binarios e `.pdb`.

---

## 3. Plano Detalhado por Worker e Tarefa

### Neon 2 — `EVB-001` + `EVB-002`

#### EVB-001: Pin v1.8.4, branch `everbound-dev`, registro de SHAs
- **Escopo:**
  1. Verificar `git status` limpo em `D:\projetos\skyrimeverbound`.
  2. Rodar `git fetch upstream --tags` e confirmar `git rev-parse v1.8.4^{commit}` == `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`. Parar se divergir.
  3. Criar branch local `git switch -c everbound-dev v1.8.4` (nao deletar/alterar `dev` ou `master`).
  4. Alinhar submodulos da `v1.8.4`: `git submodule sync --recursive && git submodule update --init --recursive`.
  5. Registrar SHA completo de `HEAD` e `git submodule status --recursive`, alem das versoes reais de toolchain.
  6. **Nao dar push** de `everbound-dev` sem autorizacao explicita do Luiz.
- **Criterios de aceite verificaveis:**
  - `git rev-parse everbound-dev` == `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`.
  - `git submodule status --recursive` sem prefixo `+`, `-` ou `U` (todos limpos e alinhados a `v1.8.4`).
  - Registro escrito com: SHA do commit, 4 SHAs de submodulos, versoes de OS/VS/xmake/Node/pnpm/Python.

#### EVB-002: Reproduzir build baseline (Client, Server, UI, Testes)
- **Dependencias:** `EVB-001` concluido; `xmake` (>= 3.0.0, idealmente `3.1.0`) instalado e disponivel no shell.
- **Escopo:**
  1. Instalar `xmake 3.1.0` (ou `>= 3.0.0`) sem alterar codigo do repo.
  2. Em shell com ambiente MSVC do VS instalado (ou testar deteccao automatica do xmake), executar na raiz em `everbound-dev`:
     - `xmake config --plat=windows --arch=x64 --mode=releasedbg --skyrim_version=1.6.1170 --yes -vD` (tambem checar comportamento com `latest` se necessario, documentando qual target de runtime foi compilado, pois `README.md` mira `1.6.1170`).
     - `xmake -y`
     - `xmake install -o distrib`
  3. Compilar e rodar targets de teste automatizados existentes (sem Skyrim):
     - `TPTests` (`xmake build TPTests && xmake run TPTests`)
     - Verificar e rodar `Console_Tests`, `ESLoader_Tests`, `Resources_Tests` (definidos em `Code/components/xmake.lua`).
  4. Build da UI (`Code/skyrim_ui`):
     - `pnpm --prefix Code/skyrim_ui install --frozen-lockfile` (ou `pnpm install` registrando se o lockfile bate)
     - `pnpm --prefix Code/skyrim_ui deploy:production` (e verificar `dist/UI`).
  5. Verificar `SkyrimTogetherServer.exe --generate-config` e empacotamento local em `build/windows/x64/releasedbg` (sem distribuir arquivos do jogo).
- **Criterios de aceite verificaveis:**
  - Log completo do `xmake config` e `xmake -y` com exit code `0`.
  - Presenca verificada dos binarios e `.pdb` em `distrib/` e `build/windows/x64/releasedbg/` (`SkyrimTogether.exe`, `SkyrimTogether.pdb`, `SkyrimTogetherServer.exe`, `SkyrimTogetherServer.pdb`, `EarlyLoad.dll`, `TPProcess.exe`, `dist/UI`).
  - Saida literal dos testes `TPTests` e `*_Tests` (total passed/failed/skipped).
  - Nota: se a execucao do smoke test com 2 clientes depender de instalacao Steam/Address Library do Luiz, entregar o pacote pronto + checklist para o `EVB-004` (Sol 6.2 #2) ou execucao assistida.

---

### Sonnet #2 — `EVB-003` + `EVB-005`

#### EVB-003: Exportacao e triagem de issues/PRs upstream
- **Dependencias:** Nenhuma (pode iniciar na Onda 1). `gh` autenticado ja confirmado.
- **Restricao critica:** Dados brutos (`upstream-issues.json`, `upstream-prs.json`) **DEVEM ficar fora do repositorio** (ex.: diretorio privado local como `D:\tmp\everbound-triage\` ou pasta temporaria fora de `D:\projetos\skyrimeverbound`), pois podem conter PII. Compartilhar apenas resumos sanitizados.
- **Escopo:**
  1. Executar exportacao completa via `gh`:
     - `gh issue list --repo tiltedphoques/TiltedEvolution --state all --limit 10000 --json number,title,body,state,labels,comments,createdAt,updatedAt,closedAt,url > upstream-issues.json`
     - `gh pr list --repo tiltedphoques/TiltedEvolution --state all --limit 10000 --json number,title,body,state,labels,comments,files,url > upstream-prs.json`
  2. Validar exit code `0` e comparar contagem retornada contra o total da API/repo (paginar via `gh api` se bater limite ou truncar). Registrar data/hora exata da captura.
  3. Produzir mapa de deduplicacao e triagem inicial (priorizando P0/P1 e os leads ja citados no backlog: `#952`, `#929`, `#891`, `#913`, `#817`, `#610`, alem do delta entre `v1.8.4` e `dev` `13ff0b5a`), registrando para os itens triados: numero, estado atual, SHA de fix upstream (se houver), aplicabilidade na baseline `v1.8.4`, subsistema, severidade, dependencia e disposicao (`duplicate`, `fixed upstream`, `stale/unverified`, `confirmed`, `planned`, `out of scope`).
  4. **Nao abrir issues publicas** no GitHub nem dar merge cego de PRs.
- **Criterios de aceite verificaveis:**
  - Arquivos brutos salvos **fora** de `D:\projetos\skyrimeverbound`, com contagem total conferida com a API do GitHub.
  - Relatorio sanitizado (sem emails/tokens/PII) contendo data da captura, contagens totais, delta `v1.8.4..dev`, mapa de deduplicacao e tabela de triagem P0/P1.

#### EVB-005: Revisao de CI e build jobs
- **Dependencias:** Leitura inicial imediata; conferencia final na branch `everbound-dev` (`v1.8.4`) apos `EVB-001`.
- **Escopo:**
  1. Auditar os 5 workflows em `.github/workflows/`:
     - `windows.yml`, `windows-playable-build.yml`, `linux.yml`, `release.yml`, `docker-server-image.yml`.
  2. Comparar o que existe em `v1.8.4` vs `dev` (`13ff0b5a`), verificando:
     - Triggers (`pull_request`, `push` em `master` vs `everbound-dev`, `schedule` desabilitado em forks via `github.repository_owner == 'tiltedphoques'`).
     - Targets compilados vs targets de teste (`TPTests`, `Console_Tests`, `ESLoader_Tests`, `Resources_Tests` — verificar se a CI atual realmente roda os testes!).
     - Versoes pinadas na CI (`windows-2022`, `ubuntu-24.04`, `ubuntu-24.04-arm`, `xmake 3.1.0`, `lts/lithium`, `pnpm`).
     - Proveniencia de artefatos (zips, `.pdb` debug symbols, `release.yml` tags, permissoes `contents: write`).
  3. Propor checklist objetivo de ajustes necessarios para o fork Everbound (branch `everbound-dev`, rodar testes unitarios no PR, evitar triggers acidentais de release/docker no fork) — **sem editar arquivos ainda** se fora do escopo autorizado.
- **Criterios de aceite verificaveis:**
  - Matriz documentada de todos os workflows/jobs/runners/targets/triggers reais encontrados em `.github/workflows/`.
  - Lista de gaps verificados (ex.: se testes unitarios nao estao sendo executados no `windows.yml`/`linux.yml`, referencias hardcoded a `master` ou `tiltedphoques`).
  - Recomendacao de checks obrigatorios por PR.

---

### Sol 6.2 #2 — `EVB-004` + `EVB-006`

#### EVB-004: Baseline de performance e plano de QA
- **Dependencias:** Parte A (planejamento/protocolo) imediata; Parte B (medicao) apos `EVB-002` + ambiente com Skyrim SE 1.6.1170 + Address Library.
- **Escopo:**
  1. Definir o protocolo exato de medicao da baseline `v1.8.4` seguindo `docs/TESTING.md` e `docs/qa/REPORT_TEMPLATE.md`:
     - Cenarios iniciais da Sprint 1: smoke test de 2 clientes (`join`, `party`, `movement`, `cell transition`, `combat`, `inventory`, `clean disconnect`) + subconjunto priorizado da matriz (`QA-001` startup/connect/disconnect, `QA-002` cell transition, `QA-008` combat basico).
     - Denominadores obrigatorios: `client-hours`, `server-hours`, `crashes por causa (mod/game/3rd-party/unknown)`, `bytes/s/client (in/out)`, custo incremental de CPU/frame e server tick (`p95/p99`), hardware/OS/runtime/modlist (vanilla + dependencias).
  2. Quando `EVB-002` concluir, coordenar execucao do smoke test de 2 clientes (ou registrar explicitamente `BLOCKED` caso falte copia local do jogo/Address Library na maquina de build) e preencher o relatorio de baseline sem descartar falhas.
- **Criterios de aceite verificaveis:**
  - Documento de protocolo de QA preenchido com passos reproduziveis, save checkpoint de teste, metricas e denominadores definidos.
  - Relatorio no formato `REPORT_TEMPLATE.md` com status honesto (`PASS`/`FAIL`/`BLOCKED`/`NOT RUN`), dados brutos e zero extrapolacoes.

#### EVB-006: Infraestrutura de diagnostico de crash
- **Dependencias:** Parte A (auditoria) imediata; Parte B (validacao com `.pdb`) apos `EVB-002`.
- **Escopo:**
  1. Auditar o mecanismo atual em `Code/client/CrashHandler.cpp` e `Code/client/CrashHandler.h` (`SetUnhandledExceptionFilter`, `MiniDumpWriteDump`, `RemovePreviousDump`, `TiltedOnlineApp.h`) e verificar como o servidor (`Code/server` / `Code/server_runner`) trata crashes/sinais no Windows e Linux.
  2. Mapear o ciclo de simbolos: `windows.yml` ja gera `SkyrimTogether.pdb` e `SkyrimTogetherServer.pdb` (em `releasedbg`/`release`). Definir procedimento reproduzivel de simbolizacao local (WinDbg / `cdb` / `llvm-symbolizer` / Visual Studio) usando o `.pdb` exato do mesmo build SHA.
  3. Definir checklist/script de **redacao (sanitizacao)** antes de compartilhar logs ou assinaturas de crash (remover usernames Windows, caminhos locais pessoais, IPs, tokens, dados de sessao/save).
  4. Validar com os `.pdb` gerados em `EVB-002` que a resolucao de simbolos funciona para o build `v1.8.4`.
- **Criterios de aceite verificaveis:**
  - Auditoria tecnica precisa de `CrashHandler.cpp`/`.h` e comportamento no server.
  - Playbook passo a passo de: (a) coleta de dump + log (`build/windows/x64/releasedbg/logs`), (b) simbolizacao com `.pdb` pareado por SHA/GUID, (c) redacao de PII antes de compartilhamento.
  - Teste comprovado de simbolizacao contra um `.pdb` gerado pelo `EVB-002` (ou registro claro de `BLOCKED` ate `EVB-002`).

---

## 4. Riscos da Sprint 1 e Mitigacoes

1. **Ausencia de VS 2022 e xmake na maquina (CONFIRMADO):**
   - *Risco:* `xmake` nao esta instalado; apenas VS 2026 (`18.7.3`) esta presente, podendo gerar incompatibilidade de toolset (MSVC v145 vs v143) ou falha em pacotes antigos pinados no `xmake.lua` (`cryptopp 8.9.0`, `openssl 1.1.1-w`, `mimalloc 2.2.4`, `entt v3.10.0`).
   - *Mitigacao:* Instalar `xmake 3.1.0`; testar build com VS 2026 primeiro; se falhar em ABI/compilador, instalar **VS 2022 Build Tools (v143)** sem alterar `xmake.lua`.
2. **Delta `dev` (`13ff0b5a`) vs `v1.8.4` (`54b3a858`):**
   - *Risco:* O repo atual esta em `dev` (inclui Angular 22 / Node 26 `#950`, commits pos-1.8.4). Na tag `v1.8.4`, versoes de Node/Angular/CI podem diferir de `dev`.
   - *Mitigacao:* `EVB-001`, `EVB-002` e `EVB-005` devem sempre verificar os arquivos **apos** o checkout de `everbound-dev` em `v1.8.4`, nunca assumindo que `dev` == `v1.8.4`.
3. **Execucao do smoke test de 2 clientes (`EVB-002` / `EVB-004`):**
   - *Risco:* Testes in-game exigem Skyrim SE `1.6.1170` Steam + Address Library + 2 instancias/contas de teste. Se nao estiverem configurados nesta maquina, o smoke test nao pode ser marcado como `PASS`.
   - *Mitigacao:* Separar claramente build+testes unitarios (automatizaveis) do smoke test in-game, reportando `BLOCKED` / `NOT RUN` com requisito exato se faltar ambiente de jogo.
4. **Vazamento de PII na triagem (`EVB-003`) ou dumps (`EVB-006`):**
   - *Risco:* JSONs do `gh` e minidumps/logs contem dados pessoais/caminhos locais.
   - *Mitigacao:* Manter JSONs brutos fora do repo e aplicar checklist de redacao obrigatorio antes de qualquer resumo.
