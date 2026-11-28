# PROPOSTA — testes unitários na CI (`windows.yml`) — NÃO ATIVADA

Status: **proposta**. Nenhum arquivo em `.github/workflows` foi editado. Base: `windows.yml` da baseline `v1.8.4` (`54b3a858`, idêntico ao da árvore atual). Os trechos abaixo são diffs contra esse arquivo.
Pré-requisito: o script `Tools/Scripts/run-unit-tests.ps1` (hoje **não rastreado** pelo git; entra num commit separado, que o Luiz precisa autorizar).

## 0. O que já está verificado e o que não está

| Fato | Evidência |
| --- | --- |
| Os 5 executáveis de teste compilam no build `releasedbg` com `--vs_toolset=14.44` | `docs-everbound/EVB-002-build-baseline.md` (build local, exit 0) |
| `TPTests` 63 asserções/6 casos, `Console_Tests` 6/6, `Resources_Tests` 13/13 passam; `ESLoader_Tests` (0/8) e `TiltedReverse_Tests` (SIGSEGV) falham | EVB-002 + execução do script (seção 1) |
| A UI da baseline instala e compila com Node 20.20.2 + pnpm 9.15.9 e **não** com pnpm 12 (lockfile v6) | EVB-002 §6 |
| A imagem `windows-2022` (versão 20261123.376.1) tem VS 2022 `17.14.37906.3` e `VC.Tools.x86.x64` `17.14.36510.44`; Node pré-instalado 22.x/24.x (sem 20) | `images/windows/Windows2022-Readme.md` em `actions/runner-images` (leitura via API) |
| **Não verificado:** que o toolset `14.44` exista no runner com esse nome (a VS 2022 17.14 normalmente traz o 14.44, mas o README não lista a pasta do toolset); que `pwsh` e o passo de testes funcionem no runner; tempos | Só a primeira execução no fork confirma |

## 1. Evidência do script (execução local, 2026-11-28)

```text
PASS        TPTests (exit 0, 0s) ... All tests passed (63 assertions in 6 test cases)
PASS        Console_Tests (exit 0, 0s) ... [  PASSED  ] 6 tests.
PASS        Resources_Tests (exit 0, 0s) ... [  PASSED  ] 13 tests.
KNOWN-FAIL  ESLoader_Tests (exit 1, 0s) ... 8 FAILED TESTS
            reason: needs a Skyrim "Data\" dir plus loadorder.txt next to the binary (...ESLoaderTest.cpp:6-7)
KNOWN-FAIL  TiltedReverse_Tests (exit -1073741819, 0,3s) ... test cases: 1 | 1 failed
            reason: ...reverse.cpp loads DLL.dll/DLL_r.dll, which is not built, and calls GetProcAddress without a null check (SIGSEGV)
RESULT: OK (required tests passed; known failures unchanged)      -> exit code 0
```

Semântica validada com cópias dos executáveis em diretórios temporários (build real intocado): known-fail que passa → `STATE-CHANGE`, exit **2**; teste obrigatório ausente ou teste novo (`*Tests.exe` não listado) que falha → exit **1**. Qualquer exit ≠ 0 reprova o passo da CI. Códigos: 0 ok · 1 falha/ausência de teste obrigatório ou não listado · 2 known-fail mudou de estado.

## 2. Mudanças propostas em `.github/workflows/windows.yml`

### 2.1 Passo de testes (+ logs como artefato)

Colocar logo após "Build with xmake" (o `STR_BUILD_DIR` é gravado em `GITHUB_ENV` nesse passo):

```diff
       # Build the client
       - name: Build with xmake
         run: |
           xmake -y
           echo "STR_BUILD_DIR=build/windows/${{ matrix.arch }}/${BUILD_MODE}/" >> "$GITHUB_ENV"
 
+      # Skyrim-independent unit tests. Known failures are listed (and reported) in the script itself.
+      - name: Run unit tests
+        shell: pwsh
+        run: ./Tools/Scripts/run-unit-tests.ps1 -BuildDir "${{ env.STR_BUILD_DIR }}" -LogDir "$env:RUNNER_TEMP/unit-test-logs"
+
+      - name: Upload unit test logs
+        if: always()
+        uses: actions/upload-artifact@v7
+        with:
+          name: unit-test-logs-${{ env.SKYRIM_VERSION }}-${{ env.BUILD_MODE }}-${{ matrix.arch }}
+          path: ${{ runner.temp }}/unit-test-logs/
+          if-no-files-found: ignore
+          retention-days: 7
+
       # Create distrib
```

Notas: o job é chamado duas vezes pelo `windows-playable-build.yml` (`latest` e `1.6.1170`, modo `release`), por isso o nome do artefato inclui versão e modo. Os testes não dependem de `skyrim_version`; rodar nas duas pernas custa ~segundos. Os logs vão para `$RUNNER_TEMP` (parâmetro `-LogDir`) e **não** para o diretório de build: o passo "Package build and organize directories" faz `mv "$STR_BUILD_DIR"/* str-build/...`, o que levaria uma pasta `test-logs/` para dentro do zip de release. Por padrão (uso local) o script escreve em `<BuildDir>\test-logs`.

### 2.2 Toolset MSVC 14.44

```diff
 env:
   BUILD_MODE: ${{ inputs.build-mode || 'releasedbg' }}
   SKYRIM_VERSION: ${{ inputs.skyrim-version || 'latest' }}
+  # v143 toolset (VS 2022 17.14). v145/14.52 fails on Code/immersive_launcher/loader/MemoryLayout.cpp:35 (C2127), see EVB-002.
+  VS_TOOLSET: '14.44'
```

```diff
-          key: ${{ runner.os }}-xmake-${{ hashFiles('**/xmake.lua') }}
+          key: ${{ runner.os }}-xmake-vs${{ env.VS_TOOLSET }}-${{ hashFiles('**/xmake.lua') }}
```
(Motivo: o EVB-002 teve `LNK2019 __std_rotate` ao reutilizar pacotes compilados com outro toolset; o cache precisa variar com o toolset.)

```diff
-        run: xmake config --plat=windows --arch=${{ matrix.arch }} --mode="$BUILD_MODE" --skyrim_version="$SKYRIM_VERSION" --yes -vD
+        run: xmake config --plat=windows --arch=${{ matrix.arch }} --mode="$BUILD_MODE" --skyrim_version="$SKYRIM_VERSION" --vs_toolset="$VS_TOOLSET" --yes -vD
```
Risco: se o toolset `14.44` não existir no runner, o `xmake config` falha. Mitigação: validar primeiro por PR/`workflow_dispatch` (seção 3) e, se falhar, remover a flag (o default da `windows-2022` é o toolset da VS 2022, que não deve ser o 14.52).

### 2.3 Node 20 / pnpm 9 (fixar versões que o EVB-002 provou)

A baseline já usa pnpm 9 e `lts/iron` (Node 20). A proposta apenas **fixa** as versões testadas e usa lockfile congelado:

```diff
       - name: Setup pnpm
         uses: pnpm/action-setup@v6
         with:
-          version: 9
+          version: 9.15.9
 
       - name: Setup Node
         uses: actions/setup-node@v7
         with:
-          node-version: lts/iron
+          node-version: '20.20.2'
           cache-dependency-path: Code/skyrim_ui/pnpm-lock.yaml
           cache: pnpm
 
       - name: Build the UI
         run: |
-          pnpm --prefix Code/skyrim_ui/ install
+          pnpm --prefix Code/skyrim_ui/ install --frozen-lockfile
```
**Não** trazer para a linha da baseline a mudança da `dev` (`package_json_file` + `lts/lithium`/Node 26): ela acompanha Angular 22 e um `pnpm-lock.yaml` novo (+3412/−6887 linhas no delta); com pnpm 12, o lockfile v6 da baseline falha (`ERR_PNPM_BROKEN_LOCKFILE`). Essa troca entra junto com o upstream-sync do UI (#950), não antes.

### 2.4 Guard de owner

Problema (EVB-005 G6/G8): o passo "Checkout master on tag push" faz `test HEAD == origin/master`; num fork cujo branch de release não é `master`, qualquer build de tag falha. Proposta mínima, que **preserva o comportamento upstream**:

```diff
       - name: Checkout master on tag push
-        if: github.ref_type == 'tag'
+        if: github.ref_type == 'tag' && github.repository_owner == 'tiltedphoques'
```
No fork, a tag é construída no commit da própria tag. **Decisão do Luiz:** qual será o branch estável do Everbound (`main`?), para trocar a regra por `origin/main` em vez de simplesmente pular. Enquanto não houver essa decisão, a opção acima só evita falha espúria.

Também (fora do `windows.yml`, só para registro, EVB-005 G7/G8): proteger `release.yml` e `docker-server-image.yml` com `if: github.repository_owner == 'tiltedphoques'` em seus jobs, até o Everbound ter nome de release e registry próprios; sem isso, uma tag `vX.Y.Z` no fork dispara release e tentativa de push no Docker Hub.

### 2.5 Triggers, para poder validar

```diff
 on:
   pull_request:
   push:
     branches:
       - master
+      - everbound-dev
+  workflow_dispatch:
   workflow_call:
```
`workflow_dispatch` permite rodar manualmente sem abrir PR; `everbound-dev` faz a CI rodar a cada push da branch de integração (hoje só PRs e `master`).

## 3. Plano de ativação e verificação (a executar só com autorização)

1. Commitar `Tools/Scripts/run-unit-tests.ps1` e o `windows.yml` alterado numa branch do fork (não em `dev`/`master`) e abrir PR para `everbound-dev` (quando existir no remoto) ou rodar via `workflow_dispatch`.
2. Conferir na primeira execução: (a) toolset 14.44 aceito; (b) passo "Run unit tests" imprime os mesmos 3 `PASS` e 2 `KNOWN-FAIL`; (c) tempo total; (d) nomes reais dos checks, para configurar "required checks" (EVB-005 §5); (e) artefato `unit-test-logs-*`.
3. Teste negativo na própria CI: PR descartável em que um teste obrigatório é forçado a falhar → o check deve ficar vermelho.
4. Só depois: marcar o check de testes como obrigatório (proteção de branch, decisão do Luiz).

## 4. Fora do escopo desta proposta (pendente)

- Linux (`linux.yml`): os alvos de teste também são compilados lá, mas não foi verificado quais passam; o script é PowerShell/Windows. Proposta separada após rodar localmente em Linux/WSL.
- Corrigir os testes known-fail (fornecer dados do ESLoader ou excluir o teste do build; corrigir `reverse.cpp` no submódulo) muda código e fica para outra tarefa; o script está pronto para sinalizar a mudança de estado quando isso acontecer (`STATE-CHANGE`, exit 2).
- Pin de actions por SHA, `permissions`, `concurrency` e `timeout-minutes`: ver `EVB-005-ci-review.md` §6.
