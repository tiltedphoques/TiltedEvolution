# Notas do Rascunho de Workflow CI (`CI-WORKFLOW-RASCUNHO.yml`)

> **STATUS: RASCUNHO NAO EXECUTADO**
> - Nenhum arquivo foi colocado em `.github/workflows/`.
> - Nenhuma compilacao, execucao de workflow, commit ou push foi realizado.
> - Todo o comportamento em runner GitHub Actions listado abaixo e **NAO EXECUTADO / NAO VERIFICADO**.

Baseado em:
- [docs-everbound/PROPOSTA-CI-TESTES.md](PROPOSTA-CI-TESTES.md)
- [.github/workflows/windows.yml](../.github/workflows/windows.yml)
- [Tools/Scripts/run-unit-tests.ps1](../Tools/Scripts/run-unit-tests.ps1)
- [testlab/README.md](../testlab/README.md)
- [testlab/pytest.ini](../testlab/pytest.ini)
- [testlab/lab/discover.py](../testlab/lab/discover.py)
- [testlab/tests/test_environment.py](../testlab/tests/test_environment.py)

---

## 1. Escopo do rascunho

O arquivo [CI-WORKFLOW-RASCUNHO.yml](CI-WORKFLOW-RASCUNHO.yml) define um job unico (`build-and-test`) em `windows-latest` que:

1. Faz checkout completo (`fetch-depth: 0`) e inicializa submodulos (`--recursive --depth=1`), necessario para `BuildInfo.h` e bibliotecas em `Libraries/`.
2. Configura cache de pacotes do xmake (`~/AppData/Local/.xmake/packages`) com chave composta por `runner.os`, `VS_TOOLSET` e `hashFiles('**/xmake.lua')`, alem de `restore-keys` (conforme apontado em `EVB-005-ci-review.md` G11).
3. Instala o `xmake` `3.1.0` (`xmake-io/github-action-setup-xmake@v1`), configura (`releasedbg`, `x64`, `latest`, `--vs_toolset=14.44`) e compila (`xmake -y`).
4. Executa `xmake install -o distrib` e copia `distrib/bin/*` para `build/windows/x64/releasedbg/` para garantir que DLLs de dependencia estejam ao lado dos executaveis de teste e de `SkyrimTogetherServer.exe`.
5. Executa `./Tools/Scripts/run-unit-tests.ps1` (que valida `TPTests`, `Console_Tests` e `Resources_Tests` como obrigatorios, e reporta `ESLoader_Tests` e `TiltedReverse_Tests` como `KNOWN-FAIL`), salvando logs em `$RUNNER_TEMP/unit-test-logs` como artefato.
6. Instala Python `3.10` + `testlab/requirements.txt` (com cache de pip) e roda `pytest` em `testlab/` sem testes in-game (`-m "not ingame and not twoclient" --ignore=tests/test_environment.py`), enviando `testlab/reports/` como artefato.

---

## 2. Pontos de atencao e riscos (NAO VERIFICADOS)

| Item | Motivo / Detalhe | Evidencia nos arquivos lidos |
| --- | --- | --- |
| **`windows-latest` vs `windows-2022`** | O workflow existente usa `windows-2022`. `windows-latest` pode apontar para `windows-2025` (ou imagem mais recente) e nao ter o toolset MSVC `14.44` instalado, ou falhar em `MemoryLayout.cpp:35` com MSVC 14.52. | `PROPOSTA-CI-TESTES.md` §0 e §2.2; `.github/workflows/windows.yml` |
| **Action `setup-python@v5`** | `testlab/requirements.txt` foi pinado em Python `3.10.11`. O rascunho usa `actions/setup-python@v5` com `python-version: '3.10'`. Nao foi validado se ha conflito de tags/versoes no runner. | `testlab/requirements.txt:1` |
| **`BUILD_MODE=releasedbg` obrigatorio para o `testlab`** | `testlab/lab/discover.py` fixa `BUILD = REPO / "build" / "windows" / "x64" / "releasedbg"`. Se `BUILD_MODE` mudar para `release`, `env.server_exe` ficara `None` e os testes `@pytest.mark.server` serao pulados. | `testlab/lab/discover.py:12,88-100` |
| **Exclusao de `test_environment.py`** | `test_environment.py` nao possui marcador `ingame` e faz `assert` para `SkyrimSE.exe`, `skse64_loader.exe`, `distrib-latest/bin/UI/index.html` e `ffmpeg`. Sem `--ignore=tests/test_environment.py`, o pytest falhara em qualquer runner sem Skyrim instalado. | `testlab/tests/test_environment.py:7-31` |
| **Testes `server` no `testlab`** | `test_server_smoke.py`, `test_server_security.py`, `test_protocol_forge.py` e `test_protocol_version.py` sobem `SkyrimTogetherServer.exe` em loopback/UDP. Nao foi executado em runner GitHub Actions (possivel bloqueio de firewall/porta ou diferenca de tempo de startup). | `testlab/tests/test_server_smoke.py`, `testlab/pytest.ini` |
| **Dependencias GUI/Desktop no `requirements.txt`** | `testlab/requirements.txt` inclui `dxcam==0.3.0`, `PyDirectInput==1.0.4`, `pywin32==312` e `opencv-python-headless==5.1.0.95`. Nao foi testado se `pip install` e os imports funcionam sem desktop interativo no `windows-latest`. | `testlab/requirements.txt` |
| **UI (`Code/skyrim_ui`) nao incluida** | Este rascunho foca apenas nos testes C++ e no `pytest` do `testlab`; o build da UI (Node `20.20.2` / pnpm `9.15.9`) permanece no `windows.yml`. | `PROPOSTA-CI-TESTES.md` §2.3 |
| **Pinning de Actions por SHA** | As actions usam tags (`@v7`, `@v6`, `@v5`, `@v1`) como no `windows.yml` atual, sem pin por commit SHA. | `PROPOSTA-CI-TESTES.md` §4 |

---

## 3. O que NAO foi executado

- Compilacao com `xmake` (local ou CI): **NAO EXECUTADO**.
- `Tools/Scripts/run-unit-tests.ps1` neste rascunho: **NAO EXECUTADO** (referencia historica em `PROPOSTA-CI-TESTES.md` §1).
- `pytest` do `testlab` em runner `windows-latest`: **NAO EXECUTADO**.
- Validacao sintatica YAML via `actionlint` ou execucao via `workflow_dispatch`: **NAO EXECUTADO**.
- Criacao ou alteracao de arquivos em `.github/`: **NAO REALIZADO**.
- `git commit` / `git push`: **NAO REALIZADO**.

---

## 4. Proximos passos sugeridos (somente com autorizacao)

1. Revisar se o runner deve permanecer `windows-latest` ou voltar para `windows-2022` (onde VS 2022 / toolset `14.44` e esperado).
2. Decidir se o `pytest` do `testlab` deve rodar no mesmo job de build (`windows.yml`) ou em um workflow dedicado apos autorizacao para mover para `.github/workflows/`.
3. Validar em uma branch descartavel via `workflow_dispatch` antes de habilitar `pull_request` ou protecao de branch.
