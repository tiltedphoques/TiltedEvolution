# STAB-015 e STAB-021: CI de testes unitários e `xmake install` sem a UI

Data: 2026-11-28. Somente leitura de git; nenhum arquivo em `Code/`, `Libraries/` ou `.github/` foi editado; nada foi compilado nem executado em CI. Entregas: `docs-everbound/patches/STAB-015-windows-yml-unit-tests.patch` e `docs-everbound/patches/STAB-021-xmake-install-ui.patch`.

## Verificação dos patches

`git apply --check` (não altera nada) passou nos dois contra a árvore atual (`everbound-dev`). Os arquivos alvo usam CRLF e os patches preservam isso. Para aplicar: `git apply docs-everbound/patches/<arquivo>.patch`, só com autorização.

## STAB-015: testes unitários no `windows.yml`

Lido: `.github/workflows/windows.yml` (workflow `Build windows`, job `build`, runner `windows-2022`, shell padrão `bash`) e `Tools/Scripts/run-unit-tests.ps1` (já rastreado, commit `01537352`).

O que o script faz (lido, linhas 46-123): roda `TPTests`, `Console_Tests`, `Resources_Tests` como obrigatórios; roda `ESLoader_Tests` e `TiltedReverse_Tests` como `KNOWN-FAIL` com motivo; qualquer `*Tests.exe` não listado roda como obrigatório. Exit 0 = esperado; 1 = obrigatório falhou/ausente; 2 = known-fail passou (mudança de estado). Todos os 5 pedidos estão cobertos por um só comando, sem esconder falhas.

O patch altera o `windows.yml` assim:
1. `env.VS_TOOLSET: '14.44'` e `--vs_toolset="$VS_TOOLSET"` no `xmake config` (o toolset mais novo falha em `MemoryLayout.cpp(35)`, EVB-002).
2. A chave do cache do xmake passa a incluir o toolset (EVB-002 teve `LNK2019 __std_rotate` com pacotes de outro toolset).
3. Passo `Run unit tests` (`shell: pwsh`) logo depois de "Output distrib binaries via xmake", e upload dos logs como artefato (`if: always()`).

Decisões que tomei e por quê:
- O passo vem **depois** do `cp -rf distrib/bin/* "$STR_BUILD_DIR"`, porque a verificação local rodou numa pasta de build que já tinha as DLLs do CEF/Discord ao lado dos testes. Não verifiquei se os testes precisam delas; se não precisarem, o passo pode subir para logo depois do build.
- `-LogDir` aponta para `$RUNNER_TEMP`, porque o passo de empacotamento faz `mv "$STR_BUILD_DIR"/*` e levaria uma pasta de logs para o zip de release.
- Os testes rodam nas duas chamadas do `windows-playable-build.yml` (nomes de artefato incluem versão do Skyrim e modo, para não colidir).

**Não verificado (só a primeira execução no fork confirma):**
- se o toolset `14.44` existe no `windows-2022` com esse nome (o README da imagem lista VS 2022 17.14, mas não a pasta do toolset);
- se os testes passam no runner (só rodaram localmente);
- se `catch2`, usado pelo `TPTests`, é resolvido no CI (EVB-005 G3);
- tempo do passo.

**Não incluído de propósito** (continua em `PROPOSTA-CI-TESTES.md`): pin de Node 20.20.2/pnpm 9.15.9, guard de dono em "Checkout master on tag push", trigger `everbound-dev`/`workflow_dispatch`. Sem o trigger, o workflow só roda em PR e em `master`, então **o patch sozinho não executa em push na `everbound-dev`**. Isso depende da decisão do Luiz sobre o branch estável (STAB-015 já registra isso). A parte "consertar testes que falham" do STAB-015 (checagem de nulo em `reverse.cpp`, fixture do `ESLoader_Tests`) **não** está neste patch.

## STAB-021: `xmake install` não leva a UI

Causa, confirmada no código:
- O jogo carrega a UI de `<pasta do exe>\UI\index.html` (`Libraries/TiltedUI/Code/ui/src/OverlayApp.cpp:61`).
- A UI sai do `pnpm ... deploy:production` em `Code/skyrim_ui/dist/UI` (`Code/skyrim_ui/angular.json`, `outputPath: dist/UI`; `dist/` é ignorado pelo git).
- O único `after_install` relevante está em `Code/client/xmake.lua:18-30`. Ele copia as DLLs do CEF/Discord, **só** `cursor.dds` e `cursor.png` de `skyrim_ui/src/assets/images` e apaga `*Tests.exe`. Não há nenhum passo que copie `dist/UI`. Também não há `add_installfiles` nem outra regra de install nos `xmake.lua` do repositório (busca por `install` em todos eles).
- O próprio CI contorna isso: `windows.yml` copia `Code/skyrim_ui/dist/UI` para a pasta de build à mão, depois do `xmake install`.
- Indício circunstancial: em `distrib-latest/bin/UI` a data de modificação é 13:31:08.61, 0,2 s depois de `Code/skyrim_ui/dist/UI/index.html` (13:31:08.39), compatível com cópia manual. Isso não prova a causa; a prova é a leitura do `after_install` acima.

Patch mínimo: no `after_install` do cliente, se `skyrim_ui/dist/UI/index.html` existe, copia o conteúdo para `<installdir>/bin/UI`; se não existe, imprime um aviso amarelo explicando como gerar a UI. O xmake não passa a compilar a UI (isso exigiria Node/pnpm dentro do xmake, mais invasivo). Efeito no CI atual: o `xmake install` roda antes do build da UI, então o aviso aparece e o passo manual de cópia continua necessário; reordenar esses dois passos é opcional e não está no patch.

**Não verificado:** não rodei `xmake install` (regra desta tarefa), então não vi o patch funcionar. Dúvida específica: a semântica de `os.cp(".../*", destino)` com subdiretórios e o `os.mkdir` prévio vêm da documentação do xmake, não de execução. A primeira ação ao aplicar é rodar `xmake install -o <dir de teste>` com `dist/UI` presente e conferir `<dir>/bin/UI/index.html`, e depois sem `dist/UI` para conferir o aviso. Também não confirmei se o `after_install` de um target estático roda no `xmake install` completo; o comportamento atual (cursores e DLLs aparecem em `distrib-latest/bin`) indica que sim, mas os outros arquivos podem ter vindo de cópia manual.

## Pendências para o Luiz

1. Branch estável (para o trigger e o guard de dono da CI).
2. Autorizar o `git apply` dos dois patches e o commit; sem isso nada foi alterado.
