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
- Do not touch the owner's real saves. A disposable-save profile is NOT implemented yet (see roadmap).

## In-game roadmap (not implemented)

1. Isolated profile: separate `Skyrim.ini` `sLocalSavePath` + disposable save, restored after run. Needs verification that SKSE/Everbound honor it.
2. Launch via `skse64_loader.exe`, wait for window + log marker, screenshot (dxcam), input via PyDirectInput.
3. Two-client scenario = EVB-004 gate (party, movement, cell change, combat, inventory, disconnect).

## Rodada supervisionada (você joga, o TestLab observa)

```powershell
# 1. backup dos saves antes (cópia; guarda o caminho impresso)
.\.venv\Scripts\python.exe scripts/saves_guard.py backup --to D:\tmp\everbound-qa
# 2. servidor isolado + monitor de recursos (servidor e cada SkyrimTogether.exe) até criar o arquivo STOP
.\.venv\Scripts\python.exe scripts/round.py --out D:\tmp\everbound-qa\round3 --duration 3600 --item-drops
#    (crie D:\tmp\everbound-qa\round3\STOP para encerrar; saída: round.json e logscan.md)
# 3. depois: conferir saves e restaurar os que o autosave do jogo apagou (só copia)
.\.venv\Scripts\python.exe scripts/saves_guard.py verify --backup <pasta do passo 1> --restore-missing
# logs dos clientes -> tabela de evidência (sem veredito)
.\.venv\Scripts\python.exe -m lab.logscan --date AAAA-MM-DD --since HH:MM --until HH:MM A=<tp_client.log> B=<tp_client_instance_2.log>
```

Notas: `round.py` não controla o jogo. `/quit` gracioso pelo helper ainda não é confiável (cai em encerramento forçado). O CEF expõe DevTools em `127.0.0.1:8384` no primeiro cliente (permite controlar a UI sem mouse).
