# EVB-004 · Parte B · Medições parciais do dedicado vazio

**2026-11-28 · PASS** para startup, coleta de CPU/memória e tamanho de log no dedicado vazio. **BLOCKED** nesta execução para smoke de dois clientes, métricas in-game e baseline de rede. O teste rodou sem Skyrim, saves, mods, recursos carregados ou clientes.

## Ambiente e método

- Usei cópias de `SkyrimTogetherServer.exe` e `STServer.dll` de EVB-002 (`releasedbg`, MSVC 14.44.35207, commit `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`). [Build](EVB-002-build-baseline.md) · [Hashes dos módulos](EVB-006-validacao.md)
- Windows 11 Home x64, build 26200, AMD Ryzen 5 5600GT, 12 CPUs lógicas e 31,9 GiB de RAM. Python 3.10.11 e psutil 7.2.2. Um dedicado por vez, em diretório temporário fora do repo.
- Na configuração temporária, habilitei o console, usei uma porta UDP temporária disponível, senha de teste aleatória, `bAnnounceServer=false` e `bPremiumMode=true` (alvo configurado de 60 updates/s). O fonte da tag mostra que o servidor pode fazer requisição ao serviço de listagem mesmo com visibilidade pública desabilitada. A execução não mediu tráfego.
- Medi startup com `time.perf_counter()`, de imediatamente antes de `subprocess.Popen` até ler `Server v1.8.4 started on port …` em stdout. Em seguida, `psutil.Process(pid).net_connections(kind="udp")` confirmou que a porta esperada pertencia ao processo.
- Usei console Windows privado com `CONIN$` e `WriteConsoleInputW`. Executei `/players` antes e depois da janela. Amostrei 16 vezes em t0…t15, com intervalo aproximado de 1 s. CPU cumulativa é `cpu_times().user + .system`. Working set e memória privada são `memory_info().rss` e `.private`. CPU média equivalente a um núcleo é a diferença de CPU dividida pela duração observada. Para a média normalizada do host, dividi pelas 12 CPUs lógicas.
- Consultei o tamanho de `logs/STServerOut.log` no início e no fim da janela e após a saída do processo por `/quit`. O arquivo tinha 0 bytes no início da janela apesar de stdout já ter mensagens. O logger do runner usa flush periódico de 2 s.

## Resultado válido · 03:18:07.969 UTC

| Medição | Resultado |
| --- | ---: |
| Startup até a mensagem de prontidão | 53,641 ms |
| Janela efetiva e denominador de CPU | 15,000831 s |
| CPU acumulada no início → fim | 0,046875 → 0,078125 s |
| CPU do processo na janela | 0,031250 s |
| Uso médio equivalente a um núcleo | 0,2083% |
| Uso médio da capacidade lógica do host | 0,0174% |
| Working set mín. → máx. | 17.444.864 → 18.767.872 bytes (16,637 → 17,898 MiB) |
| Memória privada mín. → máx. | 74.326.016 → 74.620.928 bytes (70,883 → 71,164 MiB) |
| Log início → fim da janela → após saída | 0 → 350 → 423 bytes |
| Jogadores antes e depois | 0 e 0, confirmado no console |
| Encerramento via `/quit` | Código 0 |

Amostras em segundos desde o início do lançamento. Linhas com valores de CPU e memória iguais foram agrupadas.

| t (s) | N | CPU acumulada (s) | Working set (bytes) | Memória privada (bytes) |
| --- | ---: | ---: | ---: | ---: |
| 0,061238 | 1 | 0,046875 | 17.444.864 | 74.326.016 |
| 1,061706 a 9,062581 | 9 | 0,062500 | 18.767.872 | 74.620.928 |
| 10,061772 a 15,062068 | 6 | 0,078125 | 18.767.872 | 74.620.928 |

Trecho de stdout, com os prefixos de log removidos:

~~~text
Server started, type /help for a list of commands.
No players on here. Invite some friends!
No players on here. Invite some friends!
Server shutdown requested
~~~

O medidor confirmou `port_verified=true` e encerrou com `harness_exit=0`.

## Tentativas e limites

1. **Instrumentação inicial.** O servidor registrou `v1.8.4` na prontidão. O filtro inicial esperava caracteres hexadecimais, excedeu seu timeout e encerrou o processo que o medidor criou. Sem amostras de CPU ou memória.
2. **Filtro corrigido, stdin por pipe.** Porta confirmada, startup de 60,360 ms e 0,031250 s de CPU em 15,001236 s. Working set de 17,891 MiB, memória privada de 71,176 MiB e log de 350 bytes antes/depois. Os comandos `/players` e `/quit` ficaram sem resposta no prazo. O medidor encerrou seu processo.
3. **Console Windows privado.** Execução válida acima. Confirmou zero jogadores nos limites da janela e encerramento limpo.

A resolução do contador de CPU é grosseira para a janela curta. O startup mede a chegada da mensagem ao harness, seguida de verificação da porta. Há uma execução completa e faltam repetições para quantificar dispersão. Custo por tick, amostras por frame, confiabilidade in-game e bytes/s por cliente seguem pendentes. Logs brutos, amostras JSON e o medidor temporário ficaram fora do repo. [Contadores de processo no Windows](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.process)
