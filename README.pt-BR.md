# Skyrim Everbound

**Um mundo. Muitas aventuras.**

[English](README.md) · [Roadmap](ROADMAP.md) · [Arquitetura](docs/ARCHITECTURE.md)

> Pré-alpha / fundação. Este pacote estabelece a documentação proposta de um fork independente. Ainda não existe uma versão Everbound compilada, testada ou publicada.

O Skyrim Everbound busca transformar a experiência cooperativa de Skyrim em uma campanha confiável, com menos crashes, dessincronizações, bloqueios de quests e perdas de progresso. Nossa prioridade é estabilizar a base antes de ampliar funcionalidades.

## Escopo inicial

A base proposta é TiltedEvolution v1.8.4 (commit abreviado `54b3a85`), com Skyrim Special Edition Steam 1.7.104 (alvo atual; 1.6.1170 compila, mas não foi validado), cliente Windows x64 e servidor Windows/Linux x64. Começaremos com dois jogadores e evoluiremos para validar grupos de até oito. Mods adicionais, versões alternativas, VR e consoles não fazem parte do suporte inicial. Nenhuma compatibilidade foi certificada pelo Everbound.

## Como participar

1. Leia [o guia de desenvolvimento](docs/DEVELOPMENT.md) e compile a versão original sem alterações.
2. Escolha uma tarefa no [backlog](docs/BACKLOG.md) e registre um caso de reprodução.
3. Siga [CONTRIBUTING.md](CONTRIBUTING.md) e os [padrões técnicos](docs/ENGINEERING.md).
4. Envie uma PR pequena para `everbound-dev`, acompanhada de evidências de teste.

## Documentação técnica

A documentação principal é em inglês para facilitar colaboração internacional. Consulte o [README principal](README.md) para o índice completo. O [guia de adoção](ADOPTION.pt-BR.md) explica como aplicar este pacote sem apagar arquivos importantes do upstream.

## Licença e créditos

Projeto independente baseado em [TiltedEvolution](https://github.com/tiltedphoques/TiltedEvolution), do time Skyrim Together / Tilted Phoques e seus contribuidores. Preservaremos a licença GPL-3.0-ou-posterior, os avisos de copyright e o histórico. Não somos afiliados à Bethesda nem representamos a equipe original.
