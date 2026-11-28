# Como incorporar esta documentação ao fork

Este ZIP contém apenas documentação e modelos do GitHub. Não contém o código do mod, binários, licença substituta ou workflows executáveis. A aplicação deve ser feita em uma branch de documentação, após inspecionar os arquivos já existentes.

## Passos

1. Crie um fork de https://github.com/tiltedphoques/TiltedEvolution e escolha o nome `SkyrimEverbound` (verifique disponibilidade e conflitos de marca antes de publicar).
2. Clone o fork e siga a seção de baseline do [guia de desenvolvimento](docs/DEVELOPMENT.md). Se já houver um fork local, não recrie branches nem remotes sem verificar.
3. Crie `docs/foundation` a partir de `everbound-dev`.
4. Extraia o ZIP em uma pasta separada. Compare os arquivos com o repositório. Copie o README e os novos documentos seletivamente; mescle CONTRIBUTING, SECURITY, templates e demais arquivos se já existirem. Preserve `LICENSE`, `CODE_GUIDELINES.md`, `AGENTS.md`, `CHANGELOG.md`, `.clang-format`, workflows, assets e histórico originais.
5. Habilite o canal privado de segurança no GitHub antes de publicar SECURITY.md ou ajuste o contato para um endereço real. Configure proteção de branches conforme [governança](docs/GOVERNANCE.md). Os nomes das branches são propostas e não foram criados.
6. Revise `git status` e `git diff`, faça commit e abra uma PR para `everbound-dev`.

```bash
git switch everbound-dev
git switch -c docs/foundation
# Copie/mescle os documentos após revisão.
git add README.md README.pt-BR.md ADOPTION.pt-BR.md ROADMAP.md CONTRIBUTING.md SECURITY.md CODE_OF_CONDUCT.md docs .github/ISSUE_TEMPLATE .github/pull_request_template.md
git diff --cached --stat
git commit -m "docs: establish Everbound project foundation"
git push -u origin docs/foundation
```

Não substitua o changelog original: as notas do fork estão em `docs/EVERBOUND_CHANGELOG.md`. Não altere o nome de DLLs, plugins ESP, IDs de formulário, namespaces ou protocolo só para aplicar a identidade visual. A mudança de nomes internos requer avaliação de compatibilidade.

## Próximo marco

EVB-001 a EVB-006: fixar baseline, compilar, coletar issues, medir desempenho, revisar CI existente e criar diagnóstico. Nenhuma dessas tarefas foi executada neste pacote.
