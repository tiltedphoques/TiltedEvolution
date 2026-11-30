# Everbound TestLab

Autonomous QA harness for Skyrim Everbound. Status values are only `PASS`, `FAIL`, `BLOCKED`, `NOT_RUN`.

## Setup

```powershell
cd testlab
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m pytest            # env + server smoke; in-game tests skip as BLOCKED
```

## Layout

| Path | Purpose |
| --- | --- |
| `lab/discover.py` | Finds Skyrim (registry, Steam libraries, `EVB_SKYRIM_DIR`), SKSE, Everbound binaries, UI, ffmpeg |
| `lab/server.py` | Dedicated server in a throw-away `runs/<ts>/server` dir, free UDP port, random password, no announce |
| `lab/monitor.py` | psutil CPU/RSS/private/threads sampler |
| `lab/capture.py` | dxcam screenshots, ffmpeg `gdigrab` video (needs interactive desktop) |
| `lab/crash.py` | Copies new `.dmp`/SKSE/Everbound logs since a timestamp (copy only, never deletes) |
| `lab/report.py` | `reports/<ts>-<name>/report.{json,md}` (gitignored) |
| `tests/` | pytest scenarios; markers `server`, `ingame`, `twoclient` |

## Safety rules

- Server tests never touch the build tree: binaries are copied to `runs/` (gitignored).
- In-game tests are skipped unless `EVB_INGAME=1` (and `EVB_TWO_CLIENTS=1` for two clients). They take over keyboard/mouse and write to `Documents\My Games`, so they need the owner present.
- Reports/logs may contain personal paths. Redact (`docs-everbound/redigir-log.py`) before sharing; never commit `reports/` or `runs/`.
- Protect the owner's real saves. The portable MO2 smoke uses a disposable profile and verifies the live INIs and saves against a SHA-256-checked backup before and after launch.

## In-game roadmap (not implemented)

1. Verify profile-local INI and save redirection with a neutral process, then verify it again for the game under the Everbound launcher.
2. Launch via `skse64_loader.exe`, wait for window + log marker, screenshot (dxcam), input via PyDirectInput.
3. Two-client scenario = EVB-004 gate (party, movement, cell change, combat, inventory, disconnect).

## Rodada supervisionada (você joga, o TestLab observa)

```powershell
# 1. backup dos saves antes (cópia; guarda o caminho impresso)
.\.venv\Scripts\python.exe scripts/saves_guard.py backup --to D:\tmp\everbound-qa
# 2. servidor isolado + monitor de recursos (servidor e cada SkyrimTogether.exe) até criar o arquivo STOP
.\.venv\Scripts\python.exe scripts/round.py --out D:\tmp\everbound-qa\round3 --duration 3600 --item-drops
#    (crie D:\tmp\everbound-qa\round3\STOP para encerrar; saída: round.json e logscan.md)
# 3. depois: conferir saves e INIs por SHA-256
.\.venv\Scripts\python.exe scripts/saves_guard.py verify --backup <pasta do passo 1>
# logs dos clientes -> tabela de evidência (sem veredito)
.\.venv\Scripts\python.exe -m lab.logscan --date AAAA-MM-DD --since HH:MM --until HH:MM A=<tp_client.log> B=<tp_client_instance_2.log>
```

O servidor usa um console próprio para receber `/quit`. Confira `server_quit_exit_code` em `round.json` e `server/logs/STServerOut.log`. A porta padrão do CEF é `127.0.0.1:8384`.

## Smoke com perfil descartável do MO2

Use uma instância portátil exclusiva de QA com o perfil local. O perfil deve
redirecionar tanto os INIs quanto os saves. Faça o teste com um processo neutro
antes de abrir o jogo. Verifique o INI local efetivo e leia um arquivo sentinela
pela pasta virtual de saves. Use uma cópia regular do runtime e da pasta Data,
com a Address Library correspondente, além de um pacote Everbound local.

```powershell
.\testlab\profile\smoke_mo2.ps1 -Mo2Root <instância portátil> -QaRoot <cópia com game e bin> `
    -Profile <perfil de QA> -VerifiedBackup <backup guardado fora do repositório>
```

O smoke observa o processo e a janela, verifica os hashes dos arquivos pessoais,
e lista os logs e dumps do pacote. É uma verificação de startup. Use uma rodada
separada para capturar contexto de thread e comportamento de gameplay.

### Dois clientes e conexão pelo overlay

Acrescente `-ClientCount 2 -CefDebugPortBase 28940` ao smoke. Use um launcher
compilado com suporte a porta CEF por processo. O MO2 encaminha o segundo
lançamento pelo mesmo perfil descartável. O smoke exige duas janelas do jogo
visíveis ao mesmo tempo.

Com o servidor local da rodada ativo, use Node.js com WebSocket nativo para
verificar o overlay e solicitar a conexão individualmente:

```powershell
$overlay = 'D:\copia-de-QA\bin\UI\index.html'
node testlab/ui/enginebridge-connect.cjs probe 28940 $overlay
node testlab/ui/enginebridge-connect.cjs probe 28941 $overlay
node testlab/ui/enginebridge-connect.cjs connect 28940 $overlay 29080
node testlab/ui/enginebridge-connect.cjs connect 28941 $overlay 29080
```

O script usa o loopback e confere o caminho do overlay. O sucesso do comando
indica que a ponte CEF aceitou a solicitação. Confirme jogadores autenticados
pelo log `server/logs/STServerOut.log`. Passe `--client-exe` ao `round.py` para
restringir a amostragem aos processos do launcher de QA.

For baseline comparisons, use `-BinDirectory bin-v184` with a verified
v1.8.4 distribution staged under the same QA root. Keep the runtime and
profile fixed. Point `round.py --server-build`, `--client-exe` and
`--client-logs` to that distribution. Use the in-game overlay for both
baseline windows because the original launcher uses one fixed debug port.
Use the default `bin` and the same launcher in both EngineBridge runs.
Enable `-EquipmentPilot` only for the candidate.

## EngineBridge equipment pilot

Use the same staged launcher for both modes. The MO2 smoke runs the legacy
backend by default. Add `-EquipmentPilot` to the same smoke command for the
candidate. The candidate should log `EngineBridge equipment pilot enabled`.
The smoke checks startup and exit. Replication and load measurements require
the same gameplay workload for both modes.

The ownership fence has an independent CTest target that builds without the game:

```powershell
cmake -S testlab/experiments/enginebridge -B testlab/reports/enginebridge-build
cmake --build testlab/reports/enginebridge-build --config Release
ctest --test-dir testlab/reports/enginebridge-build -C Release --output-on-failure
```

## Pacotes forjados contra um servidor real (loopback)

Compile o cliente headless (`xmake f -P testlab/headless -c --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44` e `xmake -P testlab/headless -y`; sem `-P` o xmake usa o projeto raiz). Depois:

```powershell
python testlab/scripts/net_forge.py --label current --build build/windows/x64/releasedbg --out testlab/reports/net-forge
python testlab/scripts/net_forge.py --label v184 --build testlab/reports/engine-qa-v02a/bin-v184 --out testlab/reports/net-forge
```

`tests/test_protocol_forge.py` roda uma amostra no pytest. No baseline v1.8.4, `forge-anim` derruba o servidor.
