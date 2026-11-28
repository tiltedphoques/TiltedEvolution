# STAB-014, STAB-013 e A-23 · Validação e propostas

Base de leitura: working tree atual de `everbound-dev`, HEAD `d3f9c4615b014134eab9d1a5295e3a744879faa7`. O alvo do cliente é Skyrim 1.7.104. Li `CLAUDE.md`, `docs/PROGRESS.md`, `STAB-STATUS.md`, auditoria, EVB-006 e o backlog do vault. Os patches abaixo são propostas geradas contra o código atual, incluindo os trechos já modificados pelo projeto.

## STAB-014 · CrashHandler do cliente

| Achado | Evidência atual e correção |
| --- | --- |
| Handle inválido tratado como sucesso | **CONFIRMADO.** `Code/client/CrashHandler.cpp:51,73–74,95–100` inicia com `NULL` e testa `!hDumpFile`, mas `CreateFile` indica erro com `INVALID_HANDLE_VALUE`. O patch distingue a falha e registra o código do Windows. |
| Sucesso de dump sem verificar a escrita | **CONFIRMADO.** `CrashHandler.cpp:88–100` ignora o `BOOL` de `MiniDumpWriteDump` e registra criação após verificar apenas o handle. O patch captura `GetLastError()` antes de fechar o handle e reporta falha de escrita. Tenta remover seu arquivo incompleto e mantém o dump anterior nesse ramo. |
| Retenção baseada no caminho completo | **CONFIRMADO.** `CrashHandler.cpp:65–74,146–154` procura qualquer ocorrência de `crash` no caminho inteiro e tenta apagar os resultados antes de existir um novo dump. A proposta opera após escrita bem-sucedida, exclui o dump atual, filtra arquivo regular pelo prefixo `crash_` e extensão `.dmp` e não segue links simbólicos. Nome com UTC e PID mais `CREATE_NEW` evita sobrescrever um arquivo já existente. |
| Chamada por ponteiro de filtro nulo | **CONFIRMADO.** `CrashHandler.cpp:112–121` compara o filtro recém-lido ao original e o chama. Um filtro atual nulo diverge de um original não nulo. A proposta exige um filtro não nulo e usa `unique_lock` para o trecho que solta o mutex durante a chamada externa. |

A proposta trabalha com caminhos Windows Unicode e valida o retorno de `GetModuleFileNameW`. Mantém o gatilho existente de AV e a política de minidump fora de `IS_MASTER`. **NÃO CONFIRMADOS** em execução: erro de I/O nesse cliente, integridade do dump após correção, cooperação com crash loggers em Skyrim 1.7.104 e retenção simultânea entre launchers. Também não foi medida a possibilidade de deadlock em DbgHelp dentro do próprio processo. [Patch do cliente](patches/STAB-014-client-crash-handler.patch) · [CreateFileW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) · [MiniDumpWriteDump](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/nf-minidumpapiset-minidumpwritedump)

## STAB-014 · Captura fatal externa do servidor

**CONFIRMADO por leitura.** `Code/server_runner/main.cpp:83–123,205–228` define um handler de encerramento por console/sinal cuja chamada está comentada. A busca em `Code/server` e `Code/server_runner` não encontrou instalação de captura fatal própria. O núcleo é `STServer` e o runner usa o basename `SkyrimTogetherServer` (`Code/server/xmake.lua:38–42`, `Code/server_runner/xmake.lua:27–34`). A captura externa atende esse ponto sem adicionar um handler ao processo.

**Windows, PASS para captura manual controlada.** Usei cópias do runner, DLL e PDBs já disponíveis em `build/windows/x64/releasedbg`. Antes de abrir a porta, parei em `STServer!CheckBuildTag` e o depurador gerou uma falha sintética local. O CDB registrou `Access violation - code c0000005 (!!! second chance !!!)` e `Dump successfully written`. A reabertura confirmou `ExceptionCode: c0000005` e resolveu `SkyrimTogetherServer!main+0x39` no contexto da falha. Os dois módulos carregaram PDB privado. A captura de controle anterior de EVB-006 já havia resolvido `STServer!CheckBuildTag`. Ambos os comandos desta rodada retornaram 0.

| Módulo e símbolos usados | GUID / Age | SHA-256 da imagem | SHA-256 do PDB |
| --- | --- | --- | --- |
| `SkyrimTogetherServer.exe` / `SkyrimTogetherServer.pdb` | `EEF0A13A-EF5B-4C36-8F11-685A2B90A314` / 3 | `FB3793CDFC1A36031E04A4494595B1C1E7C3BEAAD5C0794E001954EB175019E7` | `DE4CF70AED3734730780FFD3675858A0C2A483DB49D1F4528A5417BDC4510199` |
| `STServer.dll` / `STServer.pdb` | `0EC19592-E9F9-427D-A9D9-5B7E7996AF57` / 4 | `5BCAF2A185E1F961BC04ADAE3032A3AB29A3964B823990203DB9C5786D79C53A` | `9FB7A72177D775E4B273F3ED722938138F9ACA66FCCF6D31E57F83C99F93A08D` |

O dump `server-fatal.dmp` contém 39.382 bytes, SHA-256 `119913F92DD6C36141615AB7030E861F2EBCCB193AE316C951C7C3AACDE328AC`. Dump e saídas completas ficaram em diretório de QA fora do repositório.

**Procedimento Windows.** Em uma pasta privada, preservar o log, o runner, a DLL e seus PDBs. Conferir `llvm-readobj --coff-debug-directory` e `llvm-pdbutil dump --summary` para cada par. Rodar o dedicado sob CDB ou anexar ao PID confirmado. Em uma parada fatal de segunda chance, executar `.dump /m <arquivo-privado.dmp>`. Reabrir com símbolos e imagens locais e manter apenas uma assinatura redigida no relatório.

~~~powershell
& $cdb -y . -i . -z server-fatal.dmp -c '.symopt- 0x40; .symopt+ 0x400; .reload /f; lmv m SkyrimTogetherServer; lmv m STServer; .exr -1; .ecxr; k; q'
~~~

Para captura sem depurador anexado, WER LocalDumps por executável é uma opção documentada e **NÃO VALIDADA** nesta etapa. Não houve falha espontânea em uma sessão de jogo. [EVB-006](EVB-006-validacao.md) · [Comando .dump](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/-dump--create-dump-file-) · [WER LocalDumps](https://learn.microsoft.com/en-us/windows/win32/wer/collecting-user-mode-dumps)

**Linux, NOT RUN.** Em um host com `systemd-coredump`, conferir política de retenção e disponibilidade de core do serviço. Usar `coredumpctl info <PID>` para identificar o evento e `coredumpctl dump <PID> --output=<arquivo-privado>` para extraí-lo. Guardar executável ELF e `libSTServer.so` da mesma instalação, confirmar Build IDs com `readelf -n` e abrir o core com `gdb -nx -q <executável> <core>`. Conferir `info sharedlibrary` e `thread apply all bt`. Em host sem systemd, usar o core produzido pela política local. Criação de core, símbolos e funcionamento no pacote Linux permanecem sem evidência real. [coredumpctl](https://www.freedesktop.org/software/systemd/man/latest/coredumpctl.html) · [GDB e arquivos de debug](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Separate-Debug-Files.html)

## STAB-013 · A-34 e #817

| Ponto | Validação e proposta |
| --- | --- |
| Assert de shout | **CONFIRMADO.** `Code/client/Games/Skyrim/EquipManager.cpp:34–47` repete `sizeof(MagicEquipData)` logo após declarar `ShoutEquipData`. Corrigir o tipo no assert de `0x10` para verificar o layout C++ local no alvo x64. A ABI real do engine não foi verificada. |
| ScratchAllocator de envio | **CONFIRMADO.** `Code/server/GameServer.cpp:632–645` instancia o allocator e só chama `Reset()` nele. O buffer possui construção independente. Retirar as duas referências, preservando serialização e envio. Ganho de memória/tempo não medido. |
| Emplace de ModsComponent | **CONFIRMADO como redundância.** `Code/server/World.cpp:27,41–46` cria o objeto no contexto e reexecuta `emplace` para cada plugin. O EnTT instalado v3.10.0 (`entt/entity/registry.hpp:161–168`) usa `try_emplace` no contexto, que devolve o objeto existente. O código atual não demonstra perda da lista por substituição. Trocar o acesso redundante por `at<ModsComponent>()`. |
| Verificação TLS | **CONFIRMADO.** `Code/server/Services/ServerListService.cpp:101–105` desliga a verificação no cliente HTTPS. O cpp-httplib 0.14.0 instalado (`httplib.h:1328,8480–8505,8516–8549`) carrega raízes do Windows ou os caminhos padrão do OpenSSL e verifica cadeia e nome quando habilitada. Ativar a verificação em patch separado. O anúncio real com a cadeia do host e os pacotes Linux/Windows de produção **NÃO foi testado**. |
| Inicializador de summon em header | **CONFIRMADO estruturalmente.** `Code/client/Games/Skyrim/Effects/SummonCreatureEffect.h:12–35` declara a função e o inicializador no header. A busca de includes atuais e em HEAD não encontrou nenhuma TU incluindo o arquivo. `RTTI.cpp:1924–1925` usa a declaração de RTTI, e `Code/client/xmake.lua` inclui os `.cpp` de Skyrim por glob. Mover o inicializador para um `.cpp` compilado ativaria hoje o detour do ID `34989`. Registro duplicado em execução **NÃO CONFIRMADO**. A mudança fica pendente de confirmação binária e autorização para ativar o hook. |

#817 pede avaliar uma migração para CommonLibSSE e elaborar um plano. Nenhuma evidência do issue estabelece a ABI dos tipos locais ou confirma o ID do detour em 1.7.104. A avaliação de migração permanece em EVB-012. [Patch de higiene](patches/STAB-013-hygiene.patch) · [Patch TLS](patches/STAB-013-server-list-tls.patch) · [Issue upstream #817](https://github.com/tiltedphoques/TiltedEvolution/issues/817)

## A-23 · Leitura do opcode e payload truncado

**CONFIRMADO.** `Code/encoding/Messages/ClientMessageFactory.cpp:32–41` ignora o `bool` retornado por `ReadBits`. A declaração instalada de TiltedCore 0.2.9 (`TiltedCore/Buffer.hpp:51–56`) confirma o contrato. A implementação upstream (`Code/core/src/Buffer.cpp:178–192`) zera o destino antes do teste de tamanho e devolve `false` se faltarem bytes. Logo, a hipótese de leitura de lixo de pilha **NÃO SE CONFIRMA** para esta dependência. Em erro de leitura, o valor zero passa a checagem de faixa e corresponde a `kAuthenticationRequest` (`Code/encoding/Opcodes.h:3–5`). No código atual, `GameServer.cpp:554–567` despacha o objeto quando a fábrica retorna um ponteiro.

**Patch mínimo.** Inicializar explicitamente e retornar `nullptr` quando a leitura do opcode falha, conservando a checagem de faixa e o formato de rede. O restante do caso continua parcial. `ClientMessageFactory.cpp:17–21` entrega o objeto mesmo sem resultado de `DeserializeRaw`. Esse método é `void` (`Code/encoding/Messages/Message.h:20–22`), o reader não expõe estado de erro acumulado, e helpers como `ReadString` em TiltedCore `Code/core/src/Serialization.cpp:5–13` descartam o `bool` de `ReadBytes`. Propagar falha de payload exige alteração coordenada dos decodificadores e helpers. Sem execução deste cenário, o efeito no servidor e qualquer aproveitamento em runtime permanecem **NÃO CONFIRMADOS**. [Patch A-23](patches/STAB-A23-client-opcode-read.patch) · [TiltedCore Buffer v0.2.9](https://github.com/tiltedphoques/TiltedCore/blob/v0.2.9/Code/core/src/Buffer.cpp) · [TiltedCore Serialization v0.2.9](https://github.com/tiltedphoques/TiltedCore/blob/v0.2.9/Code/core/src/Serialization.cpp)

## Verificação dos entregáveis

`git --no-optional-locks apply --check -- <patch>` retornou **0** para os quatro arquivos, individualmente e em conjunto. A captura Windows executou sobre artefatos já existentes. Build, testes dos patches aplicados, Skyrim, captura Linux e WER **NOT RUN**.
