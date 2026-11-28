# STAB-001, gate 0.1 e backlog 0.2

**RASCUNHO NÃO APROVADO · 2026-11-28.** Revisão da árvore local `everbound-dev`, HEAD `d3f9c4615b014134eab9d1a5295e3a744879faa7`, com alterações locais em andamento. Referência upstream `v1.8.4` (`54b3a858e228dc8807ed65bc3f9ac3c3f81b610d`). O cliente de referência usa Skyrim 1.7.104. Li `CLAUDE.md`, `docs/PROGRESS.md`, `STAB-STATUS.md`, roadmap, ADRs do repo e notas complementares do Obsidian.

- **STAB-001 · BLOQUEADO EXTERNO.** Falta um ambiente Linux para auditar o binário e verificar o relato. A fase estática localizou o assert no GameNetworkingSockets v1.4.1. A origem da falha no processo do usuário não foi confirmada.
- **Gate 0.1 · recomendo manter aberto.** Há regressão headless no Windows, diagnósticos e build reportados. A disposição de todos os P0 e a validação em jogo do candidato ainda não têm evidência completa. [Revisão do gate](GATE-STABILITY-0.1-RASCUNHO.md)
- **0.2 Engine · proposta.** Inventário de ABI, um piloto EngineBridge validado em runtime e encaminhamento explícito de STAB-003, STAB-010 e STAB-007. [Backlog priorizado](BACKLOG-v0.2-ENGINE-RASCUNHO.md)

## STAB-001 · Ambiente observado

| Comando / checagem | Resultado |
| --- | --- |
| `wsl.exe -l -v` | Exit 1. `O Subsistema do Windows para Linux não está instalado.` |
| `wsl.exe --status` | Exit 50 com a mesma mensagem. |
| `Get-Command docker.exe,podman.exe -ErrorAction SilentlyContinue` | Nenhum executável retornado. |
| `Test-Path 'C:/Program Files/Docker/Docker/resources/bin/docker.exe'` | `False` no caminho padrão consultado. |
| `Get-Command xmake -All` | `xmake.exe` disponível no Windows. |

O build Linux via WSL é inviável no estado atual. O CLI Windows de xmake não demonstra disponibilidade de toolchain Linux. Também não foi identificado um runtime Docker/Podman utilizável por estas consultas. Nenhuma instalação, build, execução de jogo ou operação Git de escrita foi feita. [Instalação do WSL](https://learn.microsoft.com/en-us/windows/wsl/install)

## STAB-001 · Código do #952

1. O issue aberto relata servidor 1.8.4 em Kubuntu 26.04, queda durante uma conexão normal e assert em `EVP_DigestSignUpdate`. A descrição pública não identifica o ELF preciso, a origem do pacote, as bibliotecas carregadas ou o stack acima do assert. A taxa reportada pertence ao ambiente do relato. [Issue upstream #952](https://github.com/tiltedphoques/TiltedEvolution/issues/952)
2. Na tag do GameNetworkingSockets, `src/common/crypto_openssl.cpp:435–454` implementa `CCrypto::GenerateHMAC256`. As alocações de contexto e chave HMAC, `EVP_DigestInit_ex` e `EVP_DigestSignInit` têm verificações anteriores. O site do assert de update coincide exatamente com a linha 451. A API OpenSSL usa retorno 1 para sucesso. O issue não informa um código de erro do OpenSSL que discrimine as hipóteses. [GNS v1.4.1, implementação HMAC](https://github.com/ValveSoftware/GameNetworkingSockets/blob/v1.4.1/src/common/crypto_openssl.cpp#L435-L454) · [OpenSSL EVP_DigestSign](https://docs.openssl.org/1.1.1/man3/EVP_DigestSignInit/)
3. A implementação upstream chama a mesma função durante `FinishCryptoHandshake` em `src/steamnetworkingsockets/clientlib/steamnetworkingsockets_connections.cpp:1560,1658,1708`. Existem também chamadas STUN nas linhas 383 e 399 do arquivo correspondente. Isso torna a fase de transporte plausível sem identificar qual chamador falhou. No projeto, `Libraries/TiltedConnect/Code/connect/src/SteamInterface.cpp:15` inicializa GNS e `Server.cpp:54,95,108,224–234` cria o listener e recebe mensagens antes do despacho a `Code/server/GameServer.cpp:554–567`. A queda observada no issue não foi atribuída ao parser do mod. [Handshake do GNS](https://github.com/ValveSoftware/GameNetworkingSockets/blob/v1.4.1/src/steamnetworkingsockets/clientlib/steamnetworkingsockets_connections.cpp#L1560) · [Chamadas STUN](https://github.com/ValveSoftware/GameNetworkingSockets/blob/v1.4.1/src/steamnetworkingsockets/clientlib/steamnetworkingsockets_stun.cpp#L383)
4. `Libraries/TiltedConnect/xmake.lua:6,10,25–32` pede GNS v1.4.1, fixa OpenSSL `1.1.1-w` e define `STEAMNETWORKINGSOCKETS_STATIC_LINK` no consumidor. `xmake.lua:49–52,66–74` também fixa a árvore de dependências OpenSSL e habilita SSL no cpp-httplib. `Code/server/xmake.lua:3–4,15–17,26–35` configura um núcleo compartilhado, visibilidade escondida no Linux e as duas dependências. Esses pinos e flags não provam como um ELF específico resolveu `libcrypto`. `Code/server/Services/ServerListService.cpp:75,101–103` mostra que o trabalho HTTPS da árvore atual usa `std::async` e verificação TLS. A semelhança temporal com o handshake não prova concorrência defeituosa nem influencia a janela do relato upstream por si só. [Configuração OpenSSL do GNS](https://github.com/ValveSoftware/GameNetworkingSockets/blob/v1.4.1/CMakeLists.txt#L63-L109)

**Hipóteses em aberto.** ABI/versão de `libcrypto`, vinculação estática mais DSO dinâmico no mesmo processo, ambiente/configuração OpenSSL, e problema do próprio GNS ou do contexto de criptografia. O relato, a distribuição e o pino do xmake são compatíveis com várias hipóteses. Não foi demonstrada mistura OpenSSL 1.1/3, falha de provider, concorrência causal com o anúncio, regressão do fork ou correção em versão posterior. O issue público não mostra PR ou commit vinculado, em acordo com o material de triagem local. [Triagem do projeto](EVB-FND-03-fix-sha-check.md) · [Issue upstream](https://github.com/tiltedphoques/TiltedEvolution/issues/952)

## Inspeção ELF sem Linux

Baixei por HTTPS o tarball oficial amd64 em memória e comparei o SHA-256 com o digest da API da release. Extraí somente dois membros para um diretório temporário fora do repo e li os headers com `readelf` no Windows. Nenhum ELF foi executado. [Artefato oficial v1.8.4 amd64](https://github.com/tiltedphoques/TiltedEvolution/releases/download/v1.8.4/SkyrimTogetherServer-1.8.4-linux-amd64.tar.gz)

| Artefato | SHA-256 | Evidência extraída |
| --- | --- | --- |
| `SkyrimTogetherServer-1.8.4-linux-amd64.tar.gz` | `925abda2e272b70719481cd67302588fc8d1218ec53c945af78ab18882796b2c` | 5.253.155 bytes. Digest igual ao da API. |
| `SkyrimTogetherServer` | `9d7904dba8a4b47f32917f539737043d8e4cb27f5b387ad563c63cba606e9cdc` | `readelf -W -d` exit 0. `NEEDED libSTServer.so`, `NEEDED libcrypto.so.3` e `RUNPATH $ORIGIN`. Build ID `0977ba6fc7986eff11dcbb79ea40e96ed27dd0d4`. |
| `libSTServer.so` | `8341e889aad828ee1ba375ca6d19a6440506444955e54447b8a200ada4a4708b` | `readelf -W -d` exit 0. Sem `libcrypto` ou `libssl` em `NEEDED` direto. Build ID `72be085cf2f7c116c5573a73dd8e79fa149e4718`. |

A distribuição upstream amd64 tem dependência dinâmica do OpenSSL 3 no runner, embora o projeto fixe 1.1.1-w no grafo de fonte. Além disso, em *libSTServer.so*, a tabela dinâmica de símbolos exibida por *readelf -W --dyn-syms* mostra:

| Símbolo | Entrada em libSTServer.so |
| --- | --- |
| EVP_DigestSignInit | GLOBAL FUNC definido na seção 12 |
| EVP_DigestSignFinal | GLOBAL FUNC definido na seção 12 |
| EVP_DigestSignUpdate | GLOBAL NOTYPE UND (requer resolução externa) |

Isso torna a interposição de símbolos/ABI uma hipótese prioritária para esse pacote publicado. A tabela não identifica o provedor efetivo de cada chamada, a versão do código que fornece os símbolos definidos ou o pacote que o usuário do issue executou. Falta seguir os bindings do loader em Linux e comparar com o build do fork.


## Caminhos para obter a evidência Linux

1. **CI como controle de construção.** `.github/workflows/linux.yml:3–14,27–30,46–49,59–91` usa Ubuntu 24.04 amd64/arm64, puxa submódulos e instala xmake 3.1.0. A sequência produz `SkyrimTogetherServer` e `libSTServer.so`, checa a arquitetura e gera configuração. O workflow tem PR, push em `master` e chamada de outro workflow. O empacotamento em tarball depende da opção de upload. Usar uma execução autorizada com o SHA do candidato, registrar logs e hashes. A API da release listou os tarballs upstream `SkyrimTogetherServer-1.8.4-linux-amd64.tar.gz` e `SkyrimTogetherServer-1.8.4-linux-arm64.tar.gz` como controles já publicados. A etapa de geração de configuração não exercita conexão. [Workflow upstream](https://github.com/tiltedphoques/TiltedEvolution/blob/v1.8.4/.github/workflows/linux.yml) · [Release v1.8.4](https://github.com/tiltedphoques/TiltedEvolution/releases/tag/v1.8.4)
2. **Ubuntu/WSL2 ou host Linux dedicado quando provisionado.** Confirmar `wsl -l -v`, versão 2, arquitetura e distro no host WSL. Em Linux, usar checkout completo com os submódulos no filesystem Linux, em diretórios separados para upstream e candidato. O SHA do HEAD local por si só não identifica alterações ainda fora do Git. Para o candidato, registrar também a revisão efetivamente entregue e os hashes. Ter GCC/C++20, Git, curl, pkg-config, unzip, CA certificates, headers SSL, binutils e xmake 3.1.0. As dependências de resolução vêm do xmake. Sequência da CI, para execução posterior no ambiente autorizado:

~~~bash
uname -m
cat /etc/os-release
xmake --version
xmake config --mode=releasedbg --yes -vD
xmake -y
xmake install -o packaged
mkdir -p release-stage
install -m 755 packaged/bin/SkyrimTogetherServer release-stage/
install -m 644 packaged/lib/libSTServer.so release-stage/
file release-stage/SkyrimTogetherServer release-stage/libSTServer.so
readelf -d release-stage/SkyrimTogetherServer
readelf -d release-stage/libSTServer.so
ldd release-stage/SkyrimTogetherServer
ldd release-stage/libSTServer.so
sha256sum release-stage/SkyrimTogetherServer release-stage/libSTServer.so
./release-stage/SkyrimTogetherServer --generate-config release-stage/config/STServer.ini
~~~

3. **Docker em host apto como controle Debian.** `Dockerfile:8–33,37–47` usa Debian 12 para construir e Debian 12 slim para executar, com o binário e a biblioteca no mesmo diretório. Usar checkout e submódulos completos, contexto limpo, registrar digest das imagens-base e versão de xmake sob a receita. Para uma imagem local amd64, `docker buildx build --platform linux/amd64 --load -t everbound-server:qa .`. A receita padrão usa build `release` e obtém xmake no momento do build. O workflow `.github/workflows/docker-server-image.yml` faz push e depende de credenciais do registro, logo é desnecessário para o controle privado. Executar smoke interno ao laboratório. O resultado em Debian 12 não responde pela compatibilidade em Kubuntu 26.04. [Docker Buildx](https://docs.docker.com/reference/cli/docker/buildx/build/)
4. **QA2-STB-04.** Comparar um host do perfil afetado (Kubuntu 26.04) com Ubuntu 24.04 ou Debian 12 de controle. Usar pacote de release oficial como referência adicional e símbolos do próprio build. Registrar distro, arquitetura, kernel, glibc, versões de OpenSSL e GNS, linkagem, Build IDs e módulos de fato carregados. `readelf -d` mostra `NEEDED`, RPATH/RUNPATH, e `ldd` resolve dependências no ambiente. Para componentes estáticos ou símbolos interpostos, complementar com map de link, `readelf -Ws`/`objdump -T` e módulos no core. `openssl version -a` identifica o CLI do host. Em uma execução normal e isolada, marcar o estágio atingido e preservar diagnóstico de crash/Core e fila de erros do OpenSSL se puder ser obtida com símbolos, sem registrar chaves ou payloads. Gate de STAB-001 requer causa ancorada na evidência e uma regressão no perfil corrigido ou exclusão formal e explícita do perfil.

**Já é possível em Windows:** auditar a árvore de dependências e os relatos, verificar proveniência da release e preparar a coleta acima. Smoke Windows é um controle de escopo para o fork. Ainda faltam build Linux do candidato, resolução efetiva do loader, stack do incidente, erro OpenSSL, comparação no host afetado e verificação de correção. Nenhum diff de código foi proposto para STAB-001 porque a cadeia causal ainda está aberta.
