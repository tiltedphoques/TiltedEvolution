# EVB-FND-04 — Verificacao de Pre-requisitos para Smoke Test de 2 Clientes

**Data de verificacao:** 2026-11-28  
**Worker:** Neon 2 (modo somente leitura; nenhum arquivo do jogo foi copiado, alterado ou executado)  
**Referencia de build:** `everbound-dev` @ `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` (`v1.8.4`)

---

## 1. Veredito de Viabilidade

- **Smoke test com o binario atual do `EVB-002` (`--skyrim_version=1.6.1170`):** **BLOCKED (incompativel por versao do executavel)** — o `SkyrimSE.exe` instalado na maquina e **`1.7.104.0`**, enquanto o build do `EVB-002` foi compilado com `TP_SKYRIM_1_6_1170` (exige `1.6.1170.0` ou `1.6.1179.0` em `Code/client/main.cpp:12-16,72` e aborta com `ShowIncompatibleVersionError` / `exit(4)`).
- **Smoke test na `v1.8.4` com `--skyrim_version=latest` (`1.7.104.0`):** **VIAVEL apos decisao de escopo + limpeza de perfil SKSE**, pois a `v1.8.4` suporta nativamente `1.7.104.0` (`Code/client/main.cpp:15`), e tanto `SkyrimSE.exe 1.7.104.0`, `skse64_1_7_104.dll` quanto `versionlib-1-7-104-0.bin` ja estao presentes.
- **`ESLoader_Tests`:** **VIAVEL fora do repo** — todos os ESMs (`Skyrim.esm`, `Update.esm`, `DLCs`) e o `loadorder.txt` existem na maquina (basta usar copia/symlink temporario fora do repositorio git).

---

## 2. Tabela de Pre-requisitos (`PRESENTE` / `AUSENTE` / `VERSAO`)

| Item | Status | Versao / Detalhe Verificado | Acao Humana Necessaria |
| --- | --- | --- | --- |
| **Steam (Registro HKLM/HKCU)** | **PRESENTE** | `C:\Program Files (x86)\Steam` (`HKLM\WOW6432Node`, `HKLM`, `HKCU`). Bibliotecas em `libraryfolders.vdf`: `C:\Program Files (x86)\Steam`, `F:\SteamLibrary`, `D:\SteamLibrary`. | Nenhuma (apenas manter Steam aberto durante o smoke test). |
| **Skyrim Special Edition (`appmanifest_489830.acf`)** | **PRESENTE** | Instalado em `F:\SteamLibrary\steamapps\common\Skyrim Special Edition` (`StateFlags = 4`, `buildid = 24914197`). | Nenhuma para instalacao basica. |
| **`SkyrimSE.exe`** | **PRESENTE (VERSAO DIVERGENTE DO ALVO `1.6.1170`)** | **`1.7.104.0`** (`FileVersion` / `ProductVersion` / `FileVersionRaw` = `1.7.104.0`, `37,910,440` bytes). Alvo documentado no `README.md` e compilado no `EVB-002`: `1.6.1170`. | **Decisao obrigatoria:** (A) autorizar recompilacao do cliente com `--skyrim_version=latest` para testar diretamente em `1.7.104.0`, **OU** (B) fazer downgrade controlado da instalacao para `1.6.1170.0` (e alinhar SKSE correspondente) mantendo o build atual. |
| **Address Library (`Data\SKSE\Plugins\versionlib-*.bin`)** | **PRESENTE** | Diretorio `Data\SKSE\Plugins` presente (`24` arquivos no total): `14` arquivos `versionlib-1-6/1-7-*.bin` (incluindo **`versionlib-1-6-1170-0.bin`** e **`versionlib-1-7-104-0.bin`**) e `10` arquivos `version-1-5-*.bin` (Address Library 1.5.x). **Zero DLLs de plugins SKSE de terceiros** encontradas. (`Data\Plugins` ausente — o cliente procura em `Data\SKSE\Plugins`, cf. `Code/client/main.cpp:24`). | Nenhuma quarentena de DLL SKSE necessaria (`Data\SKSE\Plugins` ja contem apenas arquivos `.bin` da Address Library). |
| **SKSE64** | **PRESENTE (para `1.7.104`)** | `skse64_loader.exe` (`255,752` B) e `skse64_1_7_104.dll` (`1,210,120` B) na raiz do jogo. | Nenhuma se seguir **Opcao A (`1.7.104.0`)**. Se seguir **Opcao B (`1.6.1170`)**, substituir por SKSE64 compativel com `1.6.1170` (ou remover temporariamente para baseline pura). |
| **Base ESMs e DLCs em `Data\`** | **PRESENTE** | `Skyrim.esm` (`249,752,131` B), `Update.esm` (`19,121,864` B), `Dawnguard.esm` (`25,884,488` B), `HearthFires.esm` (`3,979,105` B), `Dragonborn.esm` (`64,664,159` B). | Nenhuma. |
| **`loadorder.txt` em `Data\`** | **AUSENTE em `Data\` / PRESENTE em `<LOCALAPPDATA>`** | Ausente em `F:\SteamLibrary\steamapps\common\Skyrim Special Edition\Data\`. Presente em `<LOCALAPPDATA>\Skyrim Special Edition\loadorder.txt` (`664` B) e `Plugins.txt` (`106` B). | Para rodar `ESLoader_Tests` (fora do repo): copiar `ESLoader_Tests.exe` para um diretorio temporario externo com junction/copia de `Data\` e copiar `<LOCALAPPDATA>\Skyrim Special Edition\loadorder.txt` para dentro dessa pasta `Data\` temporaria (sem nunca copiar arquivos do jogo para o repositorio). |
| **Saves descartaveis pos-Helgen** | **NAO VERIFICADO** | Nao inspecionamos arquivos de save pessoais. | Fazer backup dos saves pessoais e preparar 2 saves descartaveis apos a introducao de Helgen antes do smoke test (`docs/DEVELOPMENT.md`, `docs/TESTING.md`). |

---

## 3. Viabilidade de 2 Instancias Locais na Mesma Maquina (Sem Executar o Jogo)

- **Suporte arquitetural:** Sim, e suportado pelo projeto (`AGENTS.md`: *"run a local server plus two or more game clients on one machine"*). Como o `SkyrimTogether.exe` (`Code/immersive_launcher`) carrega `SkyrimSE.exe` diretamente dentro do proprio processo, ele nao esbarra no bloqueio de instancia unica do launcher padrao do Skyrim, permitindo abrir 2 janelas de `SkyrimTogether.exe` conectadas ao `SkyrimTogetherServer.exe` local (`127.0.0.1`).
- **Pre-requisitos operacionais para rodar 2 instancias locais com seguranca:**
  1. **Alinhamento de versao:** resolver primeiro a divergencia `SkyrimSE.exe 1.7.104.0` vs build `1.6.1170` (Opcao A ou B acima).
  2. **Steam ativo** em segundo plano (sessao Steam valida).
  3. **Modo janela (`bFull Screen=0`)** configurado no `SkyrimPrefs.ini` para facilitar alternancia entre os dois clientes e uso da UI de conexao/debug (`F3` / `Right Ctrl`).
  4. **Perfil limpo e saves descartaveis:** remover/isolar os ~10 plugins SKSE extras em `Data\SKSE\Plugins` e usar saves de teste pos-Helgen (nunca campanha pessoal).
  5. **Recursos locais:** 2 instancias simultaneas de Skyrim SE + servidor dedicado exigem RAM/VRAM suficientes (~8–12 GB de RAM livre recomendados para evitar OOM artificial durante o smoke test).

---

## 4. Evidencias Brutas Coletadas (Somente Leitura)

- **Registro Steam:** `HKLM:\SOFTWARE\WOW6432Node\Valve\Steam`, `HKLM:\SOFTWARE\Valve\Steam` e `HKCU:\SOFTWARE\Valve\Steam` apontam para `C:\Program Files (x86)\Steam`.
- **`libraryfolders.vdf`:** listou `C:\Program Files (x86)\Steam`, `F:\SteamLibrary`, `D:\SteamLibrary`.
- **Manifesto `489830`:** encontrado em `F:\SteamLibrary\steamapps\appmanifest_489830.acf` (`installdir = "Skyrim Special Edition"`, `buildid = "24914197"`, `StateFlags = "4"`).
- **Verificacao no codigo `v1.8.4` (`Code/client/main.cpp:12-16`):**
  - `#ifdef TP_SKYRIM_1_6_1170` -> `{"1.6.1170.0", "1.6.1179.0"}`
  - `#else` (`--skyrim_version=latest`) -> `{"1.7.104.0", "1.7.104.0"}`
