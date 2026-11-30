# EVB-ENG-05 · Experimento isolado do leitor Address Library V5

Estado **parcial** em 2026-11-28. O experimento compara a leitura e o mapeamento offline. A decisão sobre o backend do EngineBridge depende de validação em jogo, ABI e revisão do ADR.

## Entradas fixadas

- Legado. `VersionDb.h` do Everbound na base `4b1814c9f929b130fb1399bd2377447d727ee6c5`. A inclusão usa um alias de string para compilar sem o PCH. O caminho medido chama o overload numérico real e constrói os mapas direto e reverso.
- Candidato. `REL::detail::address_library_v5` do fork 1001Bits no commit `73041d57ae71d87ef414ce66a04a7cddffce1244` (MIT). SHA-256 do header `37642c1092b7d097acfc8244b29e799458596d1ca10f56b7a79873c6732afb0c`. O harness usa somente o leitor upstream e uma tabela densa própria. [Header fixado](https://github.com/1001Bits/CommonLibSSE-NG/blob/73041d57ae71d87ef414ce66a04a7cddffce1244/extern/CommonLibSSE/include/REL/AddressLibraryV5.h)
- Dependência. `binary_io` 2.0.6 (MIT), arquivo validado pelo SHA-512 publicado no port da vcpkg. [Port fixado](https://github.com/microsoft/vcpkg/blob/78b61582c9e093fda56a01ebb654be15a0033897/ports/rsm-binary-io/portfile.cmake)
- Fixture local. `versionlib-1-7-104-0.bin`, 2.263.132 bytes, SHA-256 `8aab3dd251d135b849bd983f86a4a205c920fa3e81f8e30c0e63ccfef9423842`. A fixture permanece na instalação do jogo.
- `alandtse/CommonLibSSE-NG` também tem suporte V5 documentado. Seu código e licença formam outro candidato e não foram medidos aqui. [Implementação V5 upstream](https://github.com/alandtse/CommonLibSSE-NG/commit/7b47c5a)

## Execução

Em Windows x64, com MSVC e CMake, obtenha o header no diretório `REL` de um include root local e extraia a dependência fixada. Execute a partir da raiz do Everbound.

```powershell
cmake -S testlab/experiments/address-library -B testlab/reports/address-library-build -A x64 "-DCANDIDATE_INCLUDE=<include root>" "-DBINARY_IO_SOURCE=<binary_io-2.0.6>"
cmake --build testlab/reports/address-library-build --config Release
& testlab/reports/address-library-build/Release/address_library_probe.exe '<Skyrim directory>'
```

## Resultado

MSVC 19.51 / Release x64. Nove pares no mesmo processo, alternando a ordem dos leitores. Comparou presença e RVA de todas as posições e verificou o total do mapa legado.

| Medida | Resultado |
|---|---:|
| Posições da tabela | 565.759 |
| IDs mapeados | 435.162 |
| Divergências | 0 |
| Carga legada mediana | 111,48 ms |
| Leitor candidato e tabela densa mediana | 9,41 ms |

A medição cobre abertura, leitura e construção de estruturas diferentes. O candidato não construiu mapa reverso. A diferença não estima o custo de trocar bibliotecas, o tempo de carregamento do Skyrim ou o custo de um hook. Não houve attach, chamada de função nativa, teste de comportamento, teste de crash ou medição de frame time.

## Consequência para o piloto

A leitura V5 do candidato é suficiente para manter esse leitor na lista de experimentos offline. O backend atual permanece em uso, com a seleção do piloto e a decisão de adoção abertas. A próxima comparação deve exercitar a mesma operação de gameplay nas variantes do EngineBridge e o caminho de inicialização do launcher com SKSE. Registrar paridade de ABI, erro limpo em runtime não suportado, custo de build/binário e custo em jogo antes da disposição do ADR.
