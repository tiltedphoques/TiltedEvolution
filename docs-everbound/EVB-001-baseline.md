# EVB-001 — Registro de Baseline (v1.8.4)

**Data de captura:** 2026-11-27  
**Worker:** Neon 2  
**Repositorio:** `D:\projetos\skyrimeverbound`  
**Status EVB-001:** CONCLUIDO (local; sem commit e sem push, aguardando liberacao)

---

## 1. Remotes e Branches

| Item | Valor verificado |
| --- | --- |
| `origin` | `https://github.com/Luudzy/SkyrimEverbound.git` |
| `upstream` | `https://github.com/tiltedphoques/TiltedEvolution.git` |
| Branch ativa (`HEAD`) | `everbound-dev` |
| `git rev-parse everbound-dev` | `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` |
| `git rev-parse v1.8.4^{commit}` | `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (confere com `54b3a85` documentado em `docs/UPSTREAM.md`) |
| `git rev-parse dev` (preservada intacta) | `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0` |

> **Aviso de working tree:** A branch ativa do working tree foi trocada de `dev` para `everbound-dev` (ancorada em `v1.8.4`). Nenhum commit foi criado e nenhum push foi executado.

---

## 2. Submodulos (`git submodule status --recursive` em `v1.8.4`)

Todos os 4 submodulos foram sincronizados e atualizados (`git submodule sync --recursive && git submodule update --init --recursive`), sem prefixos `+`, `-` ou `U`:

| Submodulo | Commit SHA (`v1.8.4`) | Ref / Descricao | Nota vs `dev` |
| --- | --- | --- | --- |
| `Libraries/TiltedConnect` | `e6f5759364a64462e717db1153781a7eae26a13e` | `heads/master` | Igual a `dev` |
| `Libraries/TiltedHooks` | `d7c175b86975679eb05883c097d7eb1c2165226a` | `heads/master` | Igual a `dev` |
| `Libraries/TiltedReverse` | `55ee3f29c62fea247148e57b94ec4941055139ed` | `heads/master` | Igual a `dev` |
| `Libraries/TiltedUI` | `0bec46b174d730832cbe0a10e8162bf6b0d3d66b` | `0bec46b` | Alinhado de `c7789de` (`dev`) para `0bec46b` (`v1.8.4`) |

Saida literal de `git submodule status --recursive`:
```text
 e6f5759364a64462e717db1153781a7eae26a13e Libraries/TiltedConnect (heads/master)
 d7c175b86975679eb05883c097d7eb1c2165226a Libraries/TiltedHooks (heads/master)
 55ee3f29c62fea247148e57b94ec4941055139ed Libraries/TiltedReverse (heads/master)
 0bec46b174d730832cbe0a10e8162bf6b0d3d66b Libraries/TiltedUI (0bec46b)
```

---

## 3. Ambiente e Versoes de Ferramentas (Maquina Local)

| Componente | Estado / Versao verificada | Observacoes |
| --- | --- | --- |
| **Sistema Operacional** | Microsoft Windows 11 Home — `10.0.26200` (64 bits) | — |
| **Git** | `git version 2.55.0.windows.2` (`C:\Program Files\Git\cmd\git.exe`) | OK |
| **Visual Studio** | **Visual Studio Community 2026** (`18.7.3+11925.98`, Dev18) em `F:\VISUAL STUDIO\fds` | **VS 2022 nao encontrado.** Contem componente `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` e espaco no caminho de instalacao. |
| **MSVC Toolsets instalados** | `14.44.35207` (v143), `14.51.36231`, `14.52.36418` | `cl.exe` fora do `PATH` global (requer Developer Shell). |
| **Windows SDK** | `10.0.26100.0` | — |
| **xmake** | **NAO INSTALADO** (ausente do `PATH` e de caminhos padrao) | **Bloqueador de EVB-002.** `xmake.lua` em `v1.8.4` exige `set_xmakever("3.0.0")`. |
| **Node.js** | `v24.18.0` (`C:\Program Files\nodejs\node.exe`) | Atencao em EVB-002: `Code/skyrim_ui/package.json` em `v1.8.4` usa Angular `16.1.2` / `@types/node` `18.x` (diferente de `dev`, que usa Angular 22). |
| **pnpm** | `12.16.1` (`%USERPROFILE%\AppData\Roaming\npm\pnpm.ps1`) | `Code/skyrim_ui/package.json` em `v1.8.4` nao declara `packageManager`. |
| **Python** | `Python 3.10.11` (`C:\Program Files\Python310\python.exe`) | OK |
| **CMake / Ninja** | `cmake` (`C:\Program Files\CMake\bin\cmake.exe`), `ninja` (`C:\Strawberry\c\bin\ninja.exe`) | Disponiveis |
| **GitHub CLI (`gh`)** | `gh version 2.106.0 (2026-11-25)` | OK |

---

## 4. Requisitos Verificados na Arvore `v1.8.4` (para EVB-002)

- **`xmake.lua` (`v1.8.4`)**:
  - `set_xmakever("3.0.0")`, `set_languages("c99", "cxx20")`, `set_arch("x64")`, `set_runtimes("MT")`.
  - Opcao `skyrim_version`: `latest` (default) ou `1.6.1170`.
  - Dependencias pinadas: `entt v3.10.0`, `tiltedcore 0.2.9`, `cryptopp 8.9.0`, `spdlog v1.13.0`, `cpp-httplib 0.14.0`, `gtest v1.14.0`, `mem 1.0.0`, `glm 0.9.9+8`, `zlib v1.3.1`, `discord 3.2.1`, `imgui v1.89.7`, `mimalloc 2.2.4`, `cmake 3.30.2`, `openssl 1.1.1-w`.
- **`Code/skyrim_ui/package.json` (`v1.8.4`)**:
  - Angular `^16.1.2`, `@angular/cli ^16.1.1`, TypeScript `~5.1.3`, `@types/node 18.x`.
  - Risco registrado para Onda 2 (`EVB-002`): validar compatibilidade do Node `v24.18.0` / `pnpm 12.16.1` com Angular 16.1.2.

---

## 5. Evidencia de Comandos Executados

```powershell
git status -sb
# ## dev...origin/dev
# ?? PLANO-SPRINT-1.md

git fetch upstream --tags
git rev-parse 'v1.8.4^{commit}'
# 54b3a858e228dc8807ed65bc3f9ac3c3f81b610d

git switch -c everbound-dev v1.8.4
# Switched to a new branch 'everbound-dev'

git submodule sync --recursive
git submodule update --init --recursive
# Submodule path 'Libraries/TiltedUI': checked out '0bec46b174d730832cbe0a10e8162bf6b0d3d66b'

git rev-parse HEAD
# 54b3a858e228dc8807ed65bc3f9ac3c3f81b610d
git rev-parse everbound-dev
# 54b3a858e228dc8807ed65bc3f9ac3c3f81b610d
git rev-parse dev
# 13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0
```
