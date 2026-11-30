# EVB-SOAK-servidor — Soak Test do Servidor Dedicado em Loopback

## Objetivo

Validar estabilidade, vazamento de memória (RSS) e uso de CPU do servidor dedicado (`SkyrimTogetherServer.exe` + `STServer.dll`) sob ciclos contínuos de conexão, autenticação e desconexão de `N` clientes em loopback (`127.0.0.1`), sem depender do jogo ou de compilação adicional.

## Artefato Criado

- Script: [server_soak.py](file:///D:/projetos/skyrimeverbound/testlab/scripts/server_soak.py)
- Dependências reutilizadas (sem alteração):
  - [server.py](file:///D:/projetos/skyrimeverbound/testlab/lab/server.py) (`DedicatedServer`)
  - [monitor.py](file:///D:/projetos/skyrimeverbound/testlab/lab/monitor.py) (`ResourceMonitor`)
  - [discover.py](file:///D:/projetos/skyrimeverbound/testlab/lab/discover.py) (`BUILD`)
  - Cliente headless pré-compilado: `testlab/headless/build/windows/x64/releasedbg/everbound_headless.exe`

## Funcionamento e Parâmetros

1. Sobe um `DedicatedServer` isolado em `testlab/runs/<timestamp>-server-soak/server` (porta UDP livre aleatória, senha aleatória, `bAnnounceServer=false`).
2. Inicia `ResourceMonitor` amostrando CPU (`cpu_s`), `rss`, `private` e `threads` do processo do servidor a cada `--interval` segundos (padrão `1.0s`).
3. Lança `--clients` threads concorrentes (padrão `4`), cada uma executando `everbound_headless.exe --host 127.0.0.1 --port <port> --password <pw> --mode valid --timeout-ms <ms>` em loop até atingir `--duration` (padrão `60s`).
4. Verifica continuamente se o processo do servidor permanece vivo durante toda a janela e encerra com `quit_graceful()` (`/quit` no console).
5. Critérios de falha (`exit code 1`):
   - Servidor morrer durante o soak (`alive_during_soak == false`).
   - Amostras insuficientes (`samples_n < 2`).
   - Crescimento de RSS (`rss_max_mib - rss_start_mib`) maior que `--max-rss-growth-mib` (padrão `64.0 MiB`).
   - Nenhum ciclo bem-sucedido (`cycles_ok == 0`) ou qualquer ciclo com falha (`cycles_failed > 0`).
6. Salva o resumo e todas as amostras em `testlab/runs/<timestamp>-server-soak/soak_result.json`.

### CLI

```powershell
testlab\.venv\Scripts\python.exe testlab\scripts\server_soak.py --duration 60 --clients 4 --max-rss-growth-mib 64
```

Opções principais:
- `--clients` (padrão `4`)
- `--duration` (padrão `60.0` segundos)
- `--interval` (padrão `1.0` segundos)
- `--max-rss-growth-mib` (padrão `64.0` MiB)
- `--client-timeout-ms` (padrão `5000` ms)
- `--pause-ms` (padrão `50` ms entre reconexões por worker)
- `--out` (opcional; padrão `testlab/runs/<timestamp>-server-soak`)

## Execução Real Registrada (`--duration 30`)

Comando executado:

```powershell
D:\projetos\skyrimeverbound\testlab\.venv\Scripts\python.exe D:\projetos\skyrimeverbound\testlab\scripts\server_soak.py --duration 30
```

Resultado real obtido (`exit code 0`, `status: PASS`):

| Métrica | Valor Real |
| --- | --- |
| Status | `PASS` |
| Duração configurada / real | `30.0s` / `30.359s` |
| Workers concorrentes (`--clients`) | `4` |
| Porta UDP (loopback) | `63954` |
| Startup do servidor | `0.512s` |
| Servidor vivo durante todo o soak | `true` |
| Exit code no `/quit` | `0` |
| Ciclos totais / OK / falhos | `164` / `164` / `0` |
| Amostras `ResourceMonitor` | `31` (janela `30.21s`, intervalo `1.0s`) |
| CPU média (% de 1 core) | `1.138%` |
| RSS inicial | `16.613 MiB` |
| RSS máximo | `19.469 MiB` |
| RSS final | `19.469 MiB` |
| Crescimento de RSS (pico - inicial) | `2.856 MiB` (limite `64.0 MiB`) |
| Memória privada máxima | `71.117 MiB` |
| Threads máximas | `12` |
| Artefato de saída | `testlab\runs\20261129-111835-server-soak\soak_result.json` |

## Item 8 — Soak com Clientes Simultâneos (`hold` + `churn`) e Aviso de Encerramento

Extensão em [server_soak.py](file:///D:/projetos/skyrimeverbound/testlab/scripts/server_soak.py) e teste curto em [test_server_soak.py](file:///D:/projetos/skyrimeverbound/testlab/tests/test_server_soak.py):

- Divide `--clients N` entre clientes fixos (`--hold-clients`, padrão `max(1, N // 2)`) que permanecem conectados durante toda a janela e clientes de `churn` (`N - hold_clients`) que conectam/autenticam/desconectam em loop.
- Verifica: servidor vivo durante toda a execução, ausência de `"Couldn't parse"` em `STServerOut.log`, crescimento de RSS <= `--max-rss-growth-mib` (padrão `64.0 MiB`), threads <= `--max-threads` (padrão `64`), `/quit` com exit code `0`, e recebimento de `ServerShutdownNotice grace_ms=500` em todos os clientes `hold` conectados.
- **Escopo explícito:** esta suíte headless **NÃO cobre `QA-013`** (churn de NPCs/IDs no mundo) **nem o soak de 24 horas**.

### Resultados Reais Registrados

| Execução | Status | Hold / Churn | Ciclos Churn (OK/Total) | Avisos `grace_ms=500` | `Couldn't parse` | CPU (% core) | RSS inicial → máx (cresc.) | Memória privada máx | Threads máx | `/quit` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `4` clientes / `60s` (`--clients 4 --duration 60`) | **PASS** | `2` / `2` | `165 / 165` | `2 / 2` | `0` | `0.751%` | `16.551 → 19.211 MiB` (`+2.660 MiB`) | `71.152 MiB` | `12` | `0` |
| `8` clientes / `120s` (`--clients 8 --duration 120`) | **PASS** | `4` / `4` | `656 / 656` | `4 / 4` | `0` | `1.083%` | `16.551 → 23.969 MiB` (`+7.418 MiB`) | `71.145 MiB` | `12` | `0` |

- Artefatos de execução:
  - `testlab\runs\20261129-114623-server-soak\soak_result.json` (`4` clientes / `60s`)
  - `testlab\runs\20261129-114736-server-soak\soak_result.json` (`8` clientes / `120s`)
- Suíte pytest completa (`testlab/.venv/Scripts/python.exe -m pytest testlab/tests -q` incluindo `test_server_soak_4_clients_15s`): **`52 passed, 2 skipped in 121.44s (0:02:01)`** (`exit code 0`).

## Soak de 1 h, 8 clientes, churn (2026-11-29): **FAIL**

`server_soak.py --clients 8 --duration 3600` (4 retidos + 4 em churn). Artefato: `testlab/runs/20261129-115742-server-soak/soak_result.json`.

| Métrica | Valor |
| --- | --- |
| Ciclos | 19.518 de 19.518 OK, 0 falhas, 0 "Couldn't parse" |
| Servidor | vivo durante todo o teste; `/quit` com código 0; 4 de 4 avisos de encerramento |
| CPU | 1,256 % de um core |
| RSS | 17,3 → **188,1 MiB** (máx.), 164,4 ao final; crescimento 170,7 MiB, limite 64 MiB |
| Threads | máx. 12 (estável) |

O crescimento é **aproximadamente linear** (+14 MiB a cada 5 min, ~9 KB por ciclo de conexão), padrão de vazamento por conexão, não de oscilação do alocador. Funcionalmente não houve falha; o critério de memória reprovou.

**Causa não identificada.** Hipóteses não verificadas: estado por conexão/jogador não liberado na saída, cache de strings, alocador retendo páginas. Para separar regressão de comportamento herdado, comparação com o v1.8.4 sob a mesma carga (próxima seção). Não confirmado em jogo; a carga aqui são conexões headless, sem personagens.

### Comparação com o v1.8.4 (mesma carga, 15 min, 8 clientes, em paralelo, 2026-11-29)

| Servidor | Ciclos | RSS inicial → final | Threads | Parse errors |
| --- | ---: | --- | ---: | ---: |
| v1.8.4 (`bin-v184`, cliente com `EVB_CLIENT_VERSION=v1.8.4`) | 4.877 / 4.877 | 17,3 → 60,0 MiB | 13 | 0 |
| Atual | 4.836 / 4.836 | 17,3 → 59,7 MiB | 12 | 0 |

**Conclusão: o crescimento de memória com churn é herdado do v1.8.4; não é regressão desta branch.** A curva é a mesma (≈ +3 MiB/min nos dois). A causa continua desconhecida e o vazamento continua existindo: vai ao backlog (estado por conexão não liberado, cache de strings ou retenção do alocador; não testado). O baseline "reprova" apenas no check de aviso de encerramento, que ele não envia (esperado). Limite: conexões headless sem personagens; em jogo o perfil pode diferir.
