# EVB-002 — Relatorio de Reproducao do Build Baseline (`v1.8.4`)

**Data de execucao:** 2026-11-27 / 2026-11-28  
**Worker:** Neon 2  
**Repositorio:** `D:\projetos\skyrimeverbound`  
**Branch / Commit:** `everbound-dev` @ `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (`v1.8.4`, sem alteracoes no codigo-fonte nem em `xmake.lua`)

---

## 1. Resumo de Status por Item

| Item | Status | Resumo objetivo |
| --- | --- | --- |
| Instalacao de `xmake` | **PASS** | `xmake v3.1.2+HEAD.5d21e9daf` instalado via `winget` (`Xmake-io.Xmake`, exit code `0`). |
| `xmake config` + `xmake -y` (VS 2026 default `14.52`) | **FAIL** | Config passou (`0`), mas build falhou (`-1`) em `MemoryLayout.cpp(35)` com `error C2127` (`constinit` + `reinterpret_cast` no MSVC `14.52` / v145). |
| `xmake config -c` + `xmake -y` (VS 2026 + `--vs_toolset=14.44` / v143) | **PASS** | Apos limpar cache de pacotes compilados em `14.52`, config (`0`) e build completo (`0`, `125.25s`) passaram sem instalar VS 2022 Build Tools e sem alterar codigo. |
| `xmake install -o distrib` + empacotamento local | **PASS** | Exit code `0`; todos os binarios, DLLs CEF/Discord e `.pdb` gerados em `distrib\bin\` e copiados para `build\windows\x64\releasedbg\`. |
| `SkyrimTogetherServer.exe --generate-config` | **PASS** | Exit code `0`; gerou `build\windows\x64\releasedbg\config\STServer.ini` (`2361` bytes). |
| `TPTests` (Catch2) | **PASS** | Exit code `0` — `63 assertions in 6 test cases` passaram. |
| `Console_Tests` (GTest) | **PASS** | Exit code `0` — `6/6` testes passaram (`3` suites). |
| `Resources_Tests` (GTest) | **PASS** | Exit code `0` — `13/13` testes passaram (`1` suite). |
| `ESLoader_Tests` (GTest) | **BLOCKED** | Exit code `-1` (`0/8` passaram) — requer `Skyrim Data\` + `loadorder.txt` junto ao binario (`ESLoaderTest.cpp:6-7`). |
| `TiltedReverse_Tests` (Catch2, submodulo) | **FAIL** | Exit code `-1` (`0/1`, `SIGSEGV`) — `reverse.cpp:21-32` tenta `LoadLibraryA("DLL.dll")` ausente sem check de ponteiro nulo. |
| UI (`Code/skyrim_ui`) — tentativa 1 (Node `24.18.0` / pnpm `12.16.1`) | **FAIL** | Exit code `1` — `ERR_PNPM_BROKEN_LOCKFILE` (`lockfileVersion 6.0` incompativel com `pnpm 12`, que exige `9.x`). |
| UI (`Code/skyrim_ui`) — tentativa 2 (`fnm` Node `v20.20.2` + `pnpm 9.15.9`) | **PASS** | Exit code `0` em `install --frozen-lockfile` (`920` pacotes) e `deploy:production` (`47.8s`); `dist/UI` gerado e copiado para `build\windows\x64\releasedbg\UI`. |
| Smoke test in-game (2 clientes Skyrim SE `1.6.1170`) | **BLOCKED / NOT RUN** | Depende de instalacao Steam do Skyrim SE `1.6.1170`, Address Library correspondente e 2 instancias/contas de teste. Pacote pronto para `EVB-004` / execucao assistida. |

---

## 2. Ferramentas Instaladas e Versoes Usadas

| Ferramenta | Versao verificada | Origem / Caminho |
| --- | --- | --- |
| `xmake` | `v3.1.2+HEAD.5d21e9daf` | `winget install --id Xmake-io.Xmake -e --silent` -> `C:\Program Files\xmake\xmake.exe` |
| `Visual Studio` | Visual Studio Community 2026 (`18.7.3+11925.98`, Dev18) | `F:\VISUAL STUDIO\fds` |
| `MSVC Toolset` (usado no build PASS) | `14.44.35207` (v143, compat VS 2022) | `F:\VISUAL STUDIO\fds\VC\Tools\MSVC\14.44.35207\bin\HostX64\x64\cl.exe` |
| `Windows SDK` | `10.0.26100.0` | `C:\Program Files (x86)\Windows Kits\10\` |
| `fnm` (escopo usuario) | `1.39.0` | `winget install --id Schniz.fnm -e --silent` -> `%USERPROFILE%\AppData\Local\Microsoft\WinGet\Links\fnm.exe` |
| `Node.js` (sistema / falha UI) | `v24.18.0` | `C:\Program Files\nodejs\node.exe` |
| `Node.js` (via `fnm`, PASS UI) | `v20.20.2` (`lts/iron`) | Gerenciado pelo `fnm` em escopo de usuario |
| `pnpm` (sistema / falha UI) | `12.16.1` | `%USERPROFILE%\AppData\Roaming\npm\pnpm.ps1` |
| `pnpm` (via `npx pnpm@9`, PASS UI) | `9.15.9` | Alinhado ao `.github/workflows/windows.yml` da `v1.8.4` (`pnpm 9` + `lts/iron`) |

---

## 3. Evidencias do Build C++ (`xmake`)

### 3.1 Tentativa 1 — VS 2026 com toolset padrao (`14.52.36418` / v145) — **FAIL**

Comando:
```powershell
xmake config --plat=windows --arch=x64 --mode=releasedbg --skyrim_version=1.6.1170 --yes -vD
# exit code: 0 (detectou: 2026(18.0, toolset:14.52), cl.exe 14.52.36418)

xmake -y
# exit code: -1
```

Erro literal:
```text
error: MemoryLayout.cpp
Code\immersive_launcher\loader\MemoryLayout.cpp(35): error C2127: '`anonymous-namespace'::pBasePtr': cannot initialize a 'constinit' entity with a non-constant expression
Code\immersive_launcher\loader\MemoryLayout.cpp(35): note: expression did not evaluate to a constant
Code\immersive_launcher\loader\MemoryLayout.cpp(35): note: failure was caused by evaluating a reinterpret_cast
```

### 3.2 Tentativa 2 — `--vs_toolset=14.44` com cache de pacotes residual da `14.52` — **FAIL (LNK2019)**

Comando:
```powershell
xmake config --plat=windows --arch=x64 --mode=releasedbg --skyrim_version=1.6.1170 --vs_toolset=14.44 --yes -vD
# exit code: 0 (detectou: 2026(18.0, toolset:14.44), cl.exe 14.44.35207)

xmake -y
# exit code: -1 (avancou ate 55%, passou MemoryLayout.cpp sem erros)
```

Erro literal de link (causado por `.lib` compilados na tentativa 1 com `14.52` em `%LOCALAPPDATA%\.xmake\packages`):
```text
error: gmock.lib(gtest-all.cc.obj) : error LNK2019: unresolved external symbol __std_rotate referenced in function ...
build\windows\x64\releasedbg\Console_Tests.exe : fatal error LNK1120: 1 unresolved externals
```

### 3.3 Tentativa 3 — Cache de pacotes limpo + `--vs_toolset=14.44` (v143) — **PASS**

Comandos:
```powershell
Remove-Item -Recurse -Force "$env:LOCALAPPDATA\.xmake\packages"
xmake config -c --plat=windows --arch=x64 --mode=releasedbg --skyrim_version=1.6.1170 --vs_toolset=14.44 --yes
# exit code: 0

xmake -y
# exit code: 0

xmake install -o distrib
# exit code: 0
```

Saida literal resumida:
```text
checking for Microsoft C/C++ Compiler (x64) ... ok
checking for Microsoft Visual Studio (x64) version ... 2026
  => install tiltedcore v0.2.9 (precompiled) .. ok
  => install openssl 1.1.1-w (precompiled) .. ok
  ... (todas as 29 dependencias instaladas ok)
generating Code\common\BuildInfo.h.in ... ok
=== xmake config -c (14.44) exit code: 0 ===
...
[ 93%]: <SkyrimTogetherServer> linking.releasedbg STServer.dll
[ 93%]: <SkyrimImmersiveLauncher> linking.releasedbg SkyrimTogether.exe
[ 94%]: <SkyrimServerRunner> linking.releasedbg SkyrimTogetherServer.exe
[100%]: build ok, spent 125.25s
=== xmake -y (14.44) exit code: 0 ===
...
install ok!
=== xmake install exit code: 0 ===
```

> **Conclusao de toolchain:** Nao foi necessario instalar o VS 2022 Build Tools separadamente. O Visual Studio Community 2026 ja contem o toolset MSVC `14.44.35207` (v143), que compila e linka 100% da baseline `v1.8.4` com `--vs_toolset=14.44` e cache limpo.

---

## 4. Binarios, PDBs e Configuracao de Servidor Verificados

### 4.1 Caminhos principais (`D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\` e `distrib\bin\`)

| Artefato | Tamanho (bytes) | Presente em `build\windows\x64\releasedbg\` | Presente em `distrib\bin\` |
| --- | ---: | :---: | :---: |
| `SkyrimTogether.exe` | `6,623,744` | Sim | Sim |
| `SkyrimTogether.pdb` | `68,349,952` | Sim | Sim |
| `SkyrimTogetherServer.exe` | `872,960` | Sim | Sim |
| `SkyrimTogetherServer.pdb` | `12,185,600` | Sim | Sim |
| `STServer.dll` | `7,327,744` | Sim | Sim |
| `STServer.pdb` | `64,565,248` | Sim | Sim |
| `EarlyLoad.dll` | `103,424` | Sim | Sim |
| `EarlyLoad.pdb` | `3,575,808` | Sim | Sim |
| `TPProcess.exe` | `950,272` | Sim | Sim |
| `TPProcess.pdb` | `8,654,848` | Sim | Sim |
| `SkyrimTogetherClient.pdb` | `31,698,944` | Sim | — (lib estatica linkada no launcher) |
| `TPTests.exe` / `TPTests.pdb` | `1,198,592` / `18,280,448` | Sim | Sim |
| `Console_Tests.exe` / `Console_Tests.pdb` | `1,132,032` / `13,430,784` | Sim | PDB sim |
| `ESLoader_Tests.exe` / `ESLoader_Tests.pdb` | `1,170,432` / `15,519,744` | Sim | PDB sim |
| `Resources_Tests.exe` / `Resources_Tests.pdb` | `888,832` / `11,186,176` | Sim | PDB sim |
| `TiltedReverse_Tests.exe` / `TiltedReverse_Tests.pdb` | `830,976` / `11,251,712` | Sim | Sim |
| Runtime DLLs (`libcef.dll`, `discord_game_sdk.dll`, `chrome_elf.dll`, `d3dcompiler_47.dll`, `dxcompiler.dll`, `dxil.dll`, `libEGL.dll`, `libGLESv2.dll`, `vk_swiftshader.dll`, `vulkan-1.dll`) | — | Copiadas via `distrib\bin\*` | Sim |
| UI (`index.html`, `main.js`, `polyfills.js`, `runtime.js`, `styles.css`, `assets/`) | — | `build\windows\x64\releasedbg\UI\` | `Code\skyrim_ui\dist\UI\` |

### 4.2 Geracao de config do servidor — **PASS**

```powershell
.\build\windows\x64\releasedbg\SkyrimTogetherServer.exe --generate-config "build\windows\x64\releasedbg\config\STServer.ini"
```

Saida literal:
```text
[2026-11-28 00:05:05.670] [info] [tid 19532]  Generated build\windows\x64\releasedbg\config\STServer.ini
generate-config exit code: 0
STServer.ini generated (2361 bytes)
```

---

## 5. Resultados dos Testes Automatizados (sem Skyrim)

| Target | Framework | Exit Code | Resultado | Detalhe |
| --- | --- | ---: | --- | --- |
| `TPTests` | Catch2 | `0` | **PASS** | `All tests passed (63 assertions in 6 test cases)` |
| `Console_Tests` | GoogleTest | `0` | **PASS** | `6 tests from 3 test suites ran. [PASSED] 6 tests.` |
| `Resources_Tests` | GoogleTest | `0` | **PASS** | `13 tests from 1 test suite ran. [PASSED] 13 tests.` |
| `ESLoader_Tests` | GoogleTest | `-1` | **BLOCKED** | `0/8` passaram (`BuildRecordCollection` retornou `nullptr`, demais 7 lançaram `SEH 0xc0000005`). Comentario no codigo (`Code/components/es_loader/ESLoaderTest.cpp:6-7`): exige pasta `Skyrim Data\` + `loadorder.txt` junto ao binario. |
| `TiltedReverse_Tests` | Catch2 | `-1` | **FAIL** | `0/1` (`SIGSEGV` em `Libraries/TiltedReverse/Code/tests/src/reverse.cpp:19`). Carrega `DLL.dll`/`DLL_r.dll` ausente e invoca `GetProcAddress` sem validar `handle != nullptr`. |

---

## 6. Evidencias do Build da UI (`Code/skyrim_ui`)

### 6.1 Tentativa 1 — Node `v24.18.0` + pnpm `12.16.1` (ambiente global) — **FAIL**

```powershell
pnpm install --frozen-lockfile
# exit code: 1
```

Erro literal:
```text
[WARN] The "pnpm" field in package.json is no longer read by pnpm. The following keys were ignored: "pnpm.overrides".
Error: ERR_PNPM_BROKEN_LOCKFILE
  × installing dependencies
  ╰─▶ The lockfile at "D:\projetos\skyrimeverbound\Code\skyrim_ui\pnpm-lock.yaml" is broken:
      The lockfileVersion of 6.0 is incompatible with this version of pnpm, which supports lockfileVersion 9.x (1:18)
```

### 6.2 Tentativa 2 — Solucao nao invasiva (`fnm` Node `v20.20.2` + `npx pnpm@9.15.9`) — **PASS**

Alinhado ao `.github/workflows/windows.yml` da `v1.8.4` (`pnpm 9` + `lts/iron`), sem alterar `package.json` nem `pnpm-lock.yaml`:

```powershell
fnm env --shell powershell | Out-String | Invoke-Expression
fnm use v20.20.2
npx.cmd --yes pnpm@9 install --frozen-lockfile
# exit code: 0 — Lockfile is up to date, resolution step is skipped; Packages: +920; Done in 36.1s using pnpm v9.15.9

npx.cmd --yes pnpm@9 run deploy:production
# exit code: 0 — Build at: 2026-11-28T02:49:09.535Z - Hash: 3da9cbd8523dfb1f - Time: 47847ms
```

Artefatos verificados em `Code\skyrim_ui\dist\UI\` (copiados para `build\windows\x64\releasedbg\UI\`):
- `index.html` (`18,391` bytes)
- `main.js` (`578,472` bytes)
- `polyfills.js` (`33,851` bytes)
- `runtime.js` (`1,086` bytes)
- `styles.css` (`5,029` bytes)
- `3rdpartylicenses.txt` (`39,651` bytes), `favicon.ico` (`948` bytes), `assets/`

---

## 7. Smoke Test In-Game e Hand-off para Onda 3 (`EVB-004` / `EVB-006`)

- **Smoke test 2 clientes:** **BLOCKED / NOT RUN** nesta etapa (requer copia Steam do Skyrim SE `1.6.1170`, Address Library correspondente e 2 instancias/contas de teste).
- **Entregaveis prontos para Onda 3:**
  - **Para `EVB-004` (Sol 6.2 #2):** pacote local montado em `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\` (binarios, DLLs CEF/Discord, `UI/`, `config/STServer.ini`).
  - **Para `EVB-006` (Sol 6.2 #2):** simbolos `.pdb` do build `v1.8.4` (`54b3a858`) disponiveis em `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\` e `D:\projetos\skyrimeverbound\distrib\bin\` (`SkyrimTogether.pdb`, `SkyrimTogetherServer.pdb`, `STServer.pdb`, `EarlyLoad.pdb`, `TPProcess.pdb`).
- **Controle de alteracoes:** Nenhum arquivo rastreado do repositorio foi editado por Neon 2; nenhum commit ou push foi executado.

---

## 8. Build `latest` (`1.7.104`)

**Motivacao:** A verificacao de pre-requisitos (`EVB-FND-04-prereq-check.md`) confirmou que o `SkyrimSE.exe` instalado na maquina e **`1.7.104.0`** (com `skse64_1_7_104.dll` e `versionlib-1-7-104-0.bin`). Na `v1.8.4`, o alvo `--skyrim_version=latest` compila para `1.7.104.0` (`Code/client/main.cpp:12-16`).

### 8.1 Preservacao do build `1.6.1170`

- Pasta `D:\projetos\skyrimeverbound\distrib\` mantida intacta (contem o install completo do build `1.6.1170`).
- Conteudo completo de `build\windows\x64\releasedbg\` do build `1.6.1170` arquivado **fora** do repositorio git em: `D:\tmp\everbound-build-1.6.1170-archive\`.

### 8.2 Comandos, Exit Codes e Saidas Literais (`latest` / `1.7.104`)

```powershell
xmake config -c --plat=windows --arch=x64 --mode=releasedbg --skyrim_version=latest --vs_toolset=14.44 --yes
# exit code: 0

xmake -y
# exit code: 0
# [ 94%]: <SkyrimTogetherClient> archiving.releasedbg SkyrimTogetherClient.lib
# [ 94%]: <SkyrimImmersiveLauncher> linking.releasedbg SkyrimTogether.exe
# [100%]: build ok, spent 124.641s

xmake install -o distrib-latest
# exit code: 0
# install ok!
```

Pacote runtime atualizado em `build\windows\x64\releasedbg\` (copia de `distrib-latest\bin\*` + `Code\skyrim_ui\dist\UI`).

### 8.3 Reexecucao de Testes Unitarios (`latest` / `1.7.104`)

| Target | Exit Code | Status | Saida literal resumida |
| --- | ---: | --- | --- |
| `TPTests` | `0` | **PASS** | `All tests passed (63 assertions in 6 test cases)` |
| `Console_Tests` | `0` | **PASS** | `[==========] 6 tests from 3 test suites ran. (1 ms total) / [  PASSED  ] 6 tests.` |
| `Resources_Tests` | `0` | **PASS** | `[==========] 13 tests from 1 test suite ran. (0 ms total) / [  PASSED  ] 13 tests.` |

### 8.4 Tabela de Hashes SHA256 — `1.6.1170` (`distrib\bin`) vs `latest / 1.7.104` (`distrib-latest\bin`)

| Artefato | Build `1.6.1170` (bytes) | SHA256 (`1.6.1170`) | Build `latest / 1.7.104` (bytes) | SHA256 (`latest / 1.7.104`) | Diferenca |
| --- | ---: | --- | ---: | --- | --- |
| `SkyrimTogether.exe` | `6,623,744` | `8b65edd6b7eac49c1d567e013623c7160e72d549250f27b863aa85b90fcf1ae3` | `6,623,744` | `989230be85acae5b37d99863bea9bf90c3a8cd87a5e9ddb8a6196f84a535b592` | **Alterado** (alvo `1.7.104.0`) |
| `SkyrimTogether.pdb` | `68,349,952` | `fcc46a75f661d9f6906d5b53ace535e8841fc584dd81009a64737ea0ca11dc39` | `71,110,656` | `b82e0c48c1538d306a60f9c2077072546c885a176699d7723ffe5689a21f2d95` | **Alterado** (alvo `1.7.104.0`) |
| `SkyrimTogetherServer.exe` | `872,960` | `0eb6bc2034040925b97710707fb1805a982c15e350471229919bbe073498955b` | `872,960` | `0eb6bc2034040925b97710707fb1805a982c15e350471229919bbe073498955b` | Identico |
| `SkyrimTogetherServer.pdb` | `12,185,600` | `4bb2c1c8f88c4f01414eb182545bd4cbf29700235d4234ea0d2c59816a0a26cf` | `12,185,600` | `4bb2c1c8f88c4f01414eb182545bd4cbf29700235d4234ea0d2c59816a0a26cf` | Identico |
| `STServer.dll` | `7,327,744` | `94fc282c6858d1ac2cd5b729040f0b02a9a729cfda40d933b7125be565918488` | `7,327,744` | `94fc282c6858d1ac2cd5b729040f0b02a9a729cfda40d933b7125be565918488` | Identico |
| `STServer.pdb` | `64,565,248` | `41de8209f27fef56923b6af44a3f637a7b15bb7b7f45f6dafd3bef4dcdee06c4` | `64,565,248` | `41de8209f27fef56923b6af44a3f637a7b15bb7b7f45f6dafd3bef4dcdee06c4` | Identico |
| `EarlyLoad.dll` | `103,424` | `3ff4b5f2b88debce1766674d2b694028d77a52d3a32f36ec4af371ff8ccdf035` | `103,424` | `3ff4b5f2b88debce1766674d2b694028d77a52d3a32f36ec4af371ff8ccdf035` | Identico |
| `EarlyLoad.pdb` | `3,575,808` | `5d26a891a976e413decc7fe57de31964e03a5568086e6be4b9125a69cd5321b6` | `3,575,808` | `5d26a891a976e413decc7fe57de31964e03a5568086e6be4b9125a69cd5321b6` | Identico |
| `TPProcess.exe` | `950,272` | `639c0fdad2e062bbb10d6717a3fd558a4d0331aaa478df3209b9f645aa53180d` | `950,272` | `639c0fdad2e062bbb10d6717a3fd558a4d0331aaa478df3209b9f645aa53180d` | Identico |
| `TPProcess.pdb` | `8,654,848` | `99f2aa34dd9a93c6527f66ae5bfc7e7370d6311a0bf8b9ae0cd43a49872b83c0` | `8,654,848` | `99f2aa34dd9a93c6527f66ae5bfc7e7370d6311a0bf8b9ae0cd43a49872b83c0` | Identico |

