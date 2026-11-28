# EVB-HEADLESS-CLIENT — Viabilidade e Evidencia de Rede Real contra Servidor Local (`v1.8.4`)

**Data:** 2026-11-28  
**Worker:** Neon 2  
**Ambiente:** `127.0.0.1:10599` (loopback exclusivo), `bAnnounceServer=false`, senha de teste `everbound-test-pw`, copia isolada do servidor em `D:\tmp\everbound-headless\server-copy\` (build `latest` `v1.8.4` @ `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`).  
**Codigo do repo alterado:** **Nenhum** (tudo criado e compilado em `D:\tmp\everbound-headless\`).

---

## 1. Resumo Executivo (`REPRODUZIDO` / `NAO REPRODUZIDO` / `BLOQUEADO`)

| Item | Resultado | Resumo da Evidencia |
| --- | --- | --- |
| **Viabilidade de cliente headless sem Skyrim** | **PASS / VIAVEL** | `everbound_headless.exe` compilado em `3.17s` (`exit 0`) linkando diretamente `SkyrimEncoding.lib` + `TiltedConnect.lib` ja compilados. O handshake `AuthenticationRequest` nao exige Skyrim, Steam ticket nem lista de mods (quando `bEnableModPolicy=false`). |
| **(1) `AuthenticationRequest` valido** | **REPRODUZIDO (PASS)** | Servidor aceitou (`kAccepted`, `PlayerId=1`, `Version=v1.8.4`, `Difficulty=4`) e enviou pacotes subsequentes (`ServerOpcode=37` `kStringCacheUpdate`, `ServerOpcode=3` `kServerTimeSettings`, `ServerOpcode=8` `kNotifyPlayerList`). Desconexao limpa. |
| **(2) Versao/build tag incompativel** | **REPRODUZIDO (PASS)** | Cliente enviou `Version=v0.0.0-incompatible`; servidor rejeitou limpo com `AuthenticationResponse::Type=kWrongVersion` + `OnDisconnected(kKicked)` e permaneceu vivo (`Server alive: True`). |
| **(3) Achado A-13 (`AuthenticationRequest` duplicado na mesma conexao)** | **REPRODUZIDO (CRASH CONFIRMADO)** | Enviar um 2o `AuthenticationRequest` valido na mesma conexao derruba o servidor imediatamente com **Access Violation `0xC0000005`** lendo endereco `0x0000000000000078` (`nullptr + 0x78`) em `STServer!Player::SetEndpoint+0x19` chamado por `STServer!GameServer::HandleAuthenticationRequest+0x9dc` (`GameServer.cpp:904-905`, pois `PlayerManager::Create(aConnectionId)` retorna `nullptr` quando a conexao ja existe). Minidump (`80,608` bytes) capturado e simbolizado via `cdb.exe` + `STServer.pdb`. |
| **(4) Achado A-14 (`ClientReferencesMoveRequest` `ReadVarInt >= 2^32`)** | **NAO EXECUTADO (OPCIONAL)** | Nao disparado contra o processo para evitar loop infinito/OOM local; confirmado estaticamente em `Code/encoding/Messages/ClientReferencesMoveRequest.cpp:21-26` (`uint64_t count` comparado a `uint32_t i = 0u` -> wrap de 32 bits se `count >= 2^32`). |

---

## 2. Arquitetura do Cliente Minimo (`D:\tmp\everbound-headless\`)

- **Arquivos criados fora do repo:**
  - `D:\tmp\everbound-headless\xmake.lua`: projeto `xmake` (`cxx20`, `x64`, `MT`, `releasedbg`, `--vs_toolset=14.44`), reutilizando os pacotes ja em cache (`tiltedcore 0.2.9`, `hopscotch-map v2.3.1`, `snappy 1.1.10`, `gamenetworkingsockets v1.4.1`, `libuv v1.48.0`, `glm 0.9.9+8`, `zlib v1.3.1`) e linkando `SkyrimEncoding.lib` e `TiltedConnect.lib` de `D:\projetos\skyrimeverbound\build\windows\x64\releasedbg\`.
  - `D:\tmp\everbound-headless\main.cpp`: subclasse de `TiltedPhoques::Client` reproduzindo `TransportService::Send` / `TransportService::OnConsume`, com trava de seguranca exigindo `--host 127.0.0.1` e modos `--mode valid`, `--mode wrong-version` e `--mode dup-auth`.
- **Build:**
  ```powershell
  xmake config -c --plat=windows --arch=x64 --mode=releasedbg --vs_toolset=14.44 --yes
  # exit code: 0
  xmake -y
  # [100%]: build ok, spent 3.172s
  # exit code: 0
  ```
- **Isolamento do servidor:** copia somente de `SkyrimTogetherServer.exe`, `SkyrimTogetherServer.pdb`, `STServer.dll` e `STServer.pdb` em `D:\tmp\everbound-headless\server-copy\`, com `config\STServer.ini` gerado e ajustado para `uPort=10599`, `sPassword=everbound-test-pw`, `bAnnounceServer=false`.

---

## 3. Evidencias Literais dos Testes

### 3.1 Teste (1) `valid` e Teste (2) `wrong-version`

Comandos:
```powershell
everbound_headless.exe --host 127.0.0.1 --port 10599 --password everbound-test-pw --mode valid --timeout-ms 5000
# exit code: 0

everbound_headless.exe --host 127.0.0.1 --port 10599 --password everbound-test-pw --mode wrong-version --timeout-ms 5000
# exit code: 0
```

Saida literal do cliente:
```text
--- Running Test 1: --mode valid ---
[client] Mode=valid Endpoint=127.0.0.1:10599
[client] OnConnected() fired (BUILD_COMMIT=v1.8.4)
[client] Sending AuthenticationRequest #1 (Version=v1.8.4)
[client] OnConsume: ServerOpcode=0 (15 bytes)
[client] AuthenticationResponse: Type=kAccepted Version=v1.8.4 PlayerId=1 ModsCount=0 Difficulty=4
[client] OnConsume: ServerOpcode=37 (3 bytes)
[client] OnConsume: ServerOpcode=3 (13 bytes)
[client] OnConsume: ServerOpcode=8 (2 bytes)
[client] Closing cleanly after receiving auth response.
[client] OnDisconnected: Reason=kAborted
[Test 1 client exit code]: 0

--- Running Test 2: --mode wrong-version ---
[client] Mode=wrong-version Endpoint=127.0.0.1:10599
[client] OnConnected() fired (BUILD_COMMIT=v1.8.4)
[client] Sending AuthenticationRequest (Version=v0.0.0-incompatible)
[client] OnConsume: ServerOpcode=0 (15 bytes)
[client] AuthenticationResponse: Type=kWrongVersion Version=v1.8.4 PlayerId=0 ModsCount=0 Difficulty=0
[client] OnDisconnected: Reason=kKicked
[Test 2 client exit code]: 0
Server alive after Test 1 & 2: True
```

Log literal do servidor (`D:\tmp\everbound-headless\server-t12.log`):
```text
[2026-11-28 00:27:16.613] [info] [tid 19796]  Server v1.8.4 started on port 10599
[2026-11-28 00:27:16.614] [warning] [tid 19796]  bAnnounceServer is set to false. The server will not show up as a public server. If you are just playing with friends, this is probably what you want.
[2026-11-28 00:27:16.615] [info] [tid 19796]  Loaded 0 resources
> Server started, type /help for a list of commands.
[2026-11-28 00:27:18.603] [info] [tid 19796]  Connection received 258daf3
[2026-11-28 00:27:18.623] [info] [tid 19796]  New player 'HeadlessProbe' [258daf3] connected with 0 mods
	: 
[2026-11-28 00:27:19.241] [info] [tid 19796]  Connection ended 258daf3 - 'HeadlessProbe' disconnected
[2026-11-28 00:27:19.266] [info] [tid 19796]  Connection received 5c3c9602
[2026-11-28 00:27:19.286] [info] [tid 19796]  New player 5c3c9602 '127.0.0.1' tried to connect with client v0.0.0-incompatible - Version mismatch
[2026-11-28 00:27:19.286] [info] [tid 19796]  Connection ended 5c3c9602 - 'NULL' disconnected
```

### 3.2 Teste (3) Achado A-13 (`AuthenticationRequest` duplicado) sob `cdb.exe`

Comando do debugger (`C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe`):
```powershell
cdb.exe -y D:\tmp\everbound-headless\server-copy -logo D:\tmp\everbound-headless\a13-cdb.log -cf D:\tmp\everbound-headless\a13.cdb D:\tmp\everbound-headless\server-copy\SkyrimTogetherServer.exe
# a13.cdb: g / .dump /m D:\tmp\everbound-headless\a13-crash.dmp / .exr -1 / kP 12 / r rax,rcx,rdx,rip,rsp / q
```

Saida literal do cliente:
```text
[client] Mode=dup-auth Endpoint=127.0.0.1:10599
[client] OnConnected() fired (BUILD_COMMIT=v1.8.4)
[client] Sending AuthenticationRequest #1 (Version=v1.8.4)
[client] OnConsume: ServerOpcode=0 (15 bytes)
[client] AuthenticationResponse: Type=kAccepted Version=v1.8.4 PlayerId=1 ModsCount=0 Difficulty=4
[client] Sending DUPLICATE AuthenticationRequest #2 on same connection (A-13)
[client] OnConsume: ServerOpcode=37 (3 bytes)
[client] OnConsume: ServerOpcode=3 (13 bytes)
[client] OnConsume: ServerOpcode=8 (2 bytes)
[client] 2.5s elapsed after duplicate auth without disconnect; closing.
[client] OnDisconnected: Reason=kAborted
[Test 3 client exit code]: 0
```

Saida literal simbolizada do `cdb.exe` (`D:\tmp\everbound-headless\a13-cdb.log`, exit code `0`, minidump `80,608` bytes):
```text
(48bc.319c): Access violation - code c0000005 (first chance)
STServer!std::basic_string<char,std::char_traits<char>,TiltedPhoques::StlAllocator<char> >::_Tidy_deallocate [inlined in STServer!Player::SetEndpoint+0x19]:
00007fff`09fbe7e9 48837f780f      cmp     qword ptr [rdi+78h],0Fh ds:00000000`00000078=????????????????

0:000> .dump /m D:\tmp\everbound-headless\a13-crash.dmp
Creating D:\tmp\everbound-headless\a13-crash.dmp - mini user dump
Dump successfully written

0:000> .exr -1
ExceptionAddress: 00007fff09fbe7e9 (STServer!std::basic_string<char,std::char_traits<char>,TiltedPhoques::StlAllocator<char> >::_Tidy_deallocate)
   ExceptionCode: c0000005 (Access violation)
  ExceptionFlags: 00000000
NumberParameters: 2
   Parameter[0]: 0000000000000000
   Parameter[1]: 0000000000000078
Attempt to read from address 0000000000000078

0:000> kP 12
Child-SP          RetAddr               Call Site
(Inline Function) --------`--------     STServer!std::basic_string<...>::_Tidy_deallocate(void)
(Inline Function) --------`--------     STServer!std::basic_string<...>::operator=(void)+0x5
00000082`49def5a0 00007fff`09ffb9bc     STServer!Player::SetEndpoint(aEndpoint = 0x00000082`49def620 "127.0.0.1")+0x19
00000082`49def5d0 00007fff`09fffad7     STServer!GameServer::HandleAuthenticationRequest(aConnectionId = 0xe7b43903, acRequest = ...)+0x9dc
00000082`49defce0 00007fff`0a2981df     STServer!GameServer::OnConsume(..., aConnectionId = 0xe7b43903)+0xf8
00000082`49defdc0 00007ff7`7e589a1d     STServer!TiltedPhoques::Server::Update(void)+0x17f
00000082`49defe30 00007ff7`7e59a81a     SkyrimTogetherServer!DediRunner::RunGSThread(void)+0x2d
00000082`49defe60 00007ff7`7e5cd110     SkyrimTogetherServer!main(argc = 0n1, ...)+0xba
```

- **Processos remanescentes apos os testes:** `Remaining SkyrimTogetherServer processes: 0`.
- **Causa raiz confirmada:** `GameServer::HandleAuthenticationRequest` (`Code/server/GameServer.cpp:904-905`) chama `Player* pPlayer = m_pWorld->GetPlayerManager().Create(aConnectionId); pPlayer->SetEndpoint(remoteAddress);` sem verificar se `aConnectionId` ja foi autenticado ou se `pPlayer != nullptr`. Em `PlayerManager::Create` (`Code/server/Game/PlayerManager.cpp:27-40`), se `aConnectionId` ja existe em `m_players`, retorna `nullptr` -> dereferencia nula em `pPlayer->SetEndpoint` (`rdi = 0`, leitura em `rdi + 0x78`).

---

## 4. Hashes SHA256 dos Artefatos de Teste

| Arquivo | Tamanho (bytes) | SHA256 |
| --- | ---: | --- |
| `D:\tmp\everbound-headless\build\windows\x64\releasedbg\everbound_headless.exe` | `2,561,024` | `fd1ab6b0419f78dc92498133d9b6a3710212005a1f16f245cf47945394cfaa27` |
| `D:\tmp\everbound-headless\server-copy\SkyrimTogetherServer.exe` | `872,960` | `0eb6bc2034040925b97710707fb1805a982c15e350471229919bbe073498955b` |
| `D:\tmp\everbound-headless\server-copy\STServer.dll` | `7,327,744` | `94fc282c6858d1ac2cd5b729040f0b02a9a729cfda40d933b7125be565918488` |
| `D:\tmp\everbound-headless\a13-crash.dmp` | `80,608` | `e5dd0e43cdcbe0057f1567facf1e4fc1d8c2e2cef93eed31ae791a13d86e2694` |

---

## 5. Conclusao de Viabilidade para Harness de Testes (`EVB-014` / `0.1`+)

Um cliente headless C++ linkando `SkyrimEncoding.lib` + `TiltedConnect.lib` e **100% viavel sem Skyrim** para testar contratos de rede do servidor dedicado (`auth`, `version mismatch`, `password`, `party`, `chat`, `ownership`, `reconnect`, `malformed/duplicate packets`) em loopback local e em CI automatizada. Apenas comportamentos dependentes da Creation Engine (hooks de cliente, renderizacao, fisica, quests/scripts) continuam exigindo instancias reais do Skyrim SE.
