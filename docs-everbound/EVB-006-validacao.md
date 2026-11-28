# EVB-006 · Parte B · Validação de símbolos e redação

**2026-11-28 · Windows x64. PASS** para o pareamento dos três binários, a resolução de frames em dois minidumps e a redação. **BLOCKED** para validação do CrashHandler dentro do Skyrim nesta execução sem o jogo.

Artefatos de `build/windows/x64/releasedbg`, no commit `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (`v1.8.4`), compilados com MSVC 14.44.35207. Usei cópias dos binários para depurar o servidor. O programa de teste foi compilado fora do repo. [Relatório EVB-002](EVB-002-build-baseline.md)

## Pareamento dos artefatos

Executei `llvm-readobj --coff-debug-directory <imagem>` (LLVM 23.1.5), `llvm-pdbutil dump --summary <PDB>` e `Get-FileHash -Algorithm SHA256 <arquivo>`. A checagem automática exigiu igualdade entre `PDBGUID`/`PDBAge` do PE e `GUID`/`Age` do PDB. Saída:

~~~text
SkyrimTogether PASS GUID={BF055762-8B6D-45BF-B472-5FD3062F2EC9} Age=2
SkyrimTogetherServer PASS GUID={EEF0A13A-EF5B-4C36-8F11-685A2B90A314} Age=1
STServer PASS GUID={F9A475AC-E3E4-4874-A47A-92C049B397DB} Age=1
~~~

| Arquivo | SHA-256 |
| --- | --- |
| SkyrimTogether.exe | `989230BE85ACAE5B37D99863BEA9BF90C3A8CD87A5E9DDB8A6196F84A535B592` |
| SkyrimTogether.pdb | `B82E0C48C1538D306A60F9C2077072546C885A176699D7723FFE5689A21F2D95` |
| SkyrimTogetherServer.exe | `0EB6BC2034040925B97710707FB1805A982C15E350471229919BBE073498955B` |
| SkyrimTogetherServer.pdb | `4BB2C1C8F88C4F01414EB182545BD4CBF29700235D4234EA0D2C59816A0A26CF` |
| STServer.dll | `94FC282C6858D1AC2CD5B729040F0B02A9A729CFDA40D933B7125BE565918488` |
| STServer.pdb | `41DE8209F27FEF56923B6AF44A3F637A7B15BB7B7F45F6DAFD3BEF4DCDEE06C4` |

## Resolução em minidump

Usei o CDB x64 10.0.26100.6584. Os comandos abaixo pressupõem `$cdb` com o caminho da ferramenta e execução na pasta privada que contém as imagens e os PDBs.

### Captura em breakpoint no servidor Everbound

`CheckBuildTag` é executado antes de abrir a porta UDP. Capturei o minidump nessa parada de controle.

~~~powershell
& $cdb -y . -c '.symopt- 0x40; .symopt+ 0x400; bu STServer!CheckBuildTag; g; .dump /m server-control.dmp; k; q' .\SkyrimTogetherServer.exe --generate-config config\discard.ini
& $cdb -y . -i . -z server-control.dmp -c '.symopt- 0x40; .symopt+ 0x400; .reload /f; lmv m SkyrimTogetherServer; lmv m STServer; k; q'
~~~

Captura e análise saíram com código 0. `server-control.dmp` tem **38.710 bytes**, SHA-256 `E7B2C500B451B4F69EB2FEDB22C9F54FE02B440DCC41EFD8E3B60FFD96ADF1F2`. A reabertura confirmou símbolos PDB privados para `SkyrimTogetherServer` e `STServer` e resolveu:

~~~text
STServer!CheckBuildTag
SkyrimTogetherServer!main+0x39
~~~

### Exceção de segunda chance em programa próprio

O executável de QA chamou `main → RunQaFixture → RaiseQaException`, com `__declspec(noinline)` nas duas últimas funções. A última chamou `RaiseException(0xe0426006u, EXCEPTION_NONCONTINUABLE, 0, nullptr)` sem handler no programa. O código da exceção é um marcador de QA.

~~~powershell
# Em shell MSVC x64, ativado com vcvars64.bat -vcvars_ver=14.44
cl /nologo /std:c++17 /MT /Zi /Od qa_exception.cpp /link /DEBUG:FULL /INCREMENTAL:NO /PDB:qa_exception.pdb
& $cdb -y . -c 'sxd 0xe0426006; g; .dump /m qa_exception.dmp; k; q' .\qa_exception.exe
& $cdb -y . -i . -z qa_exception.dmp -c '.symopt- 0x40; .symopt+ 0x400; .reload /f; lmv m qa_exception; .exr -1; .ecxr; k; q'
~~~

O detector registrou `code e0426006 (!!! second chance !!!)` e `Dump successfully written`. Captura e análise saíram com código 0. `qa_exception.dmp` tem **34.868 bytes**, SHA-256 `381DF2F867A238658F05B4ECB15B6127CD30A82FF4707E40E87DA6B6CD1E783A`. Na reabertura, `.exr -1` leu `ExceptionCode: e0426006`, `.ecxr` selecionou o contexto e o PDB privado resolveu:

~~~text
qa_exception!RaiseQaException+0x1a
qa_exception!RunQaFixture+0x9
qa_exception!main+0x9
~~~

A validação de stack em binários Everbound abrangeu o runner e a DLL. A entrega do launcher foi validada por GUID/Age. Dumps e saídas integrais permanecem em armazenamento local fora do repo. [Minidumps no CDB](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/opening-a-crash-dump-file-using-cdb) · [Comando .dump](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/-dump--create-dump-file-)

## Redação de logs

O script remove o nome Windows detectado no ambiente e nomes indicados por `--user`. Trata caminhos absolutos, IPv4/IPv6 e formatos comuns de credenciais. Cria um novo arquivo UTF-8. [Script redigir-log.py](redigir-log.py)

~~~powershell
python -B docs-everbound/redigir-log.py $logOriginal $copiaRedigida
python -B docs-everbound/redigir-log.py $fixture $fixtureRedigida --user QA.Exemplo
~~~

**Log real.** Usei `logs/STServerOut.log` gerado na sessão medida de 15 s. A execução saiu com código 0. A entrada permaneceu intacta e a saída coincidiu byte a byte nos **423 bytes** do log, que continha startup, aviso de listagem, quantidade de recursos e encerramento. SHA-256 da entrada antes/depois e da saída: `DB2929B5C199A46767B1EDC8965F40A1D71DAD9EE1061271D1A29C630CD24865`. A mensagem `Loaded 0 resources` foi preservada.

**Log sintético antes.** O trecho usa nomes e segredos fictícios e IPs reservados para documentação.

~~~text
[QA fixture] username=QA.Exemplo log="C:\Users\QA.Exemplo\Documents\Meu Save\session.log" endpoint=192.0.2.14:10578 token=FAKE_TOKEN_123
[QA fixture] client=[2001:db8::42]:10578 source=::ffff:192.0.2.99 Authorization: Bearer QA_FAKE_BEARER_456
[QA fixture] {"username":"QA.Exemplo","refresh_token":"FAKE SECRET COM ESPACOS","secret":"fake-quoted"}
~~~

**Depois.**

~~~text
[QA fixture] username=[USUARIO] log="[CAMINHO]" endpoint=[IP]:10578 token=[SEGREDO]
[QA fixture] client=[IP]:10578 source=[IP] Authorization: [SEGREDO]
[QA fixture] {"username":"[USUARIO]","refresh_token":"[SEGREDO]","secret":"[SEGREDO]"}
~~~

Em Python 3.10.11, as asserções verificaram 11 marcadores removidos e 13 substituições no fixture completo (3 caminhos, 3 IPs, 4 segredos e 3 usuários). Conferi parse do JSON, preservação da versão e dos horários, UTF-16, usuário Windows local sem imprimi-lo, IPv6 com zona e recusa de sobrescrita com código 1. O SHA-256 do arquivo de origem permaneceu igual.

~~~text
PASS redaction: markers=11 replacements=13 JSON=UTF-8/UTF-16 coverage=OK no-clobber=OK input_hash=unchanged
~~~

A saída exige revisão humana antes de compartilhamento. Segredos sem rótulo em formatos desconhecidos, dados codificados e apelidos em texto livre podem passar pelas regras.
