# Perfil Isolado para o TestLab In-Game (Skyrim SE 1.7.104 + Everbound)

**Data:** 2026-11-28  
**Worker:** Hydrogen  
**Script entregue:** `testlab/profile/make_profile.ps1`  
**Diretorio de experimento testado:** `D:\tmp\everbound-qa\profile-test\` (`%USERPROFILE%\Documents\My Games` intacto: `2029` saves antes/depois, `Skyrim.ini` mtime inalterado)

---

## 1. Como o Everbound e o Skyrim SE 1.7.104 Resolvem Caminhos (Evidencia em Codigo)

| Recurso | Mecanismo Confirmado (`arquivo:linha`) | Como Isolar no TestLab |
| --- | --- | --- |
| **Logs do cliente (`tp_client*.log`)** | `Code/client/TiltedOnlineApp.cpp:65` (`TiltedPhoques::GetPath() / "logs"`) e `:28-56` (mutexes nomeados `SkyrimTogether.ClientLog.Instance_1`, `_2`, ...). | Copiar `distrib-latest\bin\*` para `<ProfileDir>\bin\`. Os logs ficam isolados em `<ProfileDir>\bin\logs\`. |
| **Pasta `UI/` e cache CEF** | `Libraries/TiltedUI/Code/ui/src/OverlayApp.cpp:61` (`currentPath / L"UI" / L"index.html"`, relativo ao `SkyrimTogether.exe`). Cache CEF da 2a+ instancia vai para `%TEMP%\tiltedui_cef_cache\<slot>` (`OverlayApp.cpp:170-172`). | `distrib-latest\bin\UI\` e copiado para `<ProfileDir>\bin\UI\`. |
| **Selecao do `SkyrimSE.exe` e `WorkingDirectory`** | `Code/immersive_launcher/Launcher.cpp:150-175` aceita `--exePath <caminho>\SkyrimSE.exe` (`PathArgument.cpp:62-81` grava `HKCU\Software\TiltedPhoques\TiltedEvolution\Skyrim Special Edition\TitlePath` e `TitleExe`). `PathRerouting.cpp:10-32` chama `SetCurrentDirectoryW(gamePath)` e coloca `appPath;gamePath` no `PATH`. | Criar `<ProfileDir>\game\` com junction `Data\` -> `F:\SteamLibrary\...\Data` e copia dos arquivos raiz; lancar com `"<ProfileDir>\bin\SkyrimTogether.exe" --exePath "<ProfileDir>\game\SkyrimSE.exe"`. *(Nota: `--exePath` sobrescreve o registro `HKCU` da OOBE; use `-r` ou `--exePath` apontando de volta para o Steam ao terminar).* |
| **SKSE64 (`skse64_1_7_104.dll`)** | `Code/client/ScriptExtender.cpp:77-153` varre `std::filesystem::current_path()` (`gamePath`) por `skse64_<ver>.dll` e chama `StartSKSE` in-process (nao executa `skse64_loader.exe`, logo flags de `skse64_loader` nao se aplicam). | Copiar `skse64_1_7_104.dll` para perfil com SKSE, ou omitir (`make_profile.ps1 -DisableSkse`) para baseline vanilla pura. |
| **INIs e `Saves\` (`sLocalSavePath`)** | Por padrao, o Skyrim SE consulta `SHGetKnownFolderPath(FOLDERID_Documents)` -> `<Documents>\My Games\Skyrim Special Edition\` e le `[General] SLocalSavePath=Saves\` (confirmado no `Skyrim.ini:25` e `SkyrimCustom.ini:103` reais). | **Opcao A (nao invasiva, no perfil):** `make_profile.ps1` grava `bUseMyGamesDirectory=0` e `sLocalSavePath=Saves\` em `<ProfileDir>\game\Skyrim.ini` + `<ProfileDir>\game\Saves\`. **Opcao B (garantida pelo SO):** rodar sob usuario Windows de teste dedicado ou usar `usvfs` (MO2), pois `SHGetKnownFolderPath` nao obedece `%USERPROFILE%` se `HKCU\...\User Shell Folders\Personal` estiver fixo. |
| **Carregar save sem dialogo modal "conteudo ausente"** | O dialogo modal ocorre ao selecionar "Continue" em saves que dependem de plugins ausentes (`docs/PROGRESS.md:40`). | Gerar 1 save limpo de **New Game** (ou pos-Helgen com apenas `Skyrim.esm` + DLCs + `SkyrimTogether.esp`) e copiar esse `.ess` para `Saves\`; no INI de teste, usar `[General] sStartingConsoleCommand=load <nome_do_save>` (ou `coc Riverwood` apenas para testes rapidos sem quest, ciente do aviso em `TiltedOnlineApp.cpp:115` sobre facegen). |

---

## 2. Procedimento Passo a Passo (TestLab)

1. **Criar o perfil isolado** (fora do repo, sem tocar em `Documents\My Games`):
   ```powershell
   powershell -ExecutionPolicy Bypass -File D:\projetos\skyrimeverbound\testlab\profile\make_profile.ps1 `
     -ProfileDir "D:\tmp\everbound-qa\profile-test" `
     -DisableSkse `
     -Width 1280 -Height 720
   ```
   *(Opcional: passar `-AutoLoadSave "EverboundTest"` para gravar `sStartingConsoleCommand=load EverboundTest` no `Skyrim.ini` do perfil).*
2. **Lancar servidor dedicado isolado** (porta `10578`, `bAnnounceServer=false`) via `testlab/scripts/round.py` apontando `--client-logs D:\tmp\everbound-qa\profile-test\bin\logs`.
3. **Lancar 1 ou 2 clientes apontando para o perfil:**
   ```powershell
   "D:\tmp\everbound-qa\profile-test\bin\SkyrimTogether.exe" --exePath "D:\tmp\everbound-qa\profile-test\game\SkyrimSE.exe"
   ```
4. **Restaurar registro OOBE ao finalizar** (se o usuario jogar normalmente depois): rodar `SkyrimTogether.exe --exePath "F:\SteamLibrary\steamapps\common\Skyrim Special Edition\SkyrimSE.exe"`.

---

## 3. O que foi Verificado vs Nao Verificado

- **Verificado por execucao:**
  - `make_profile.ps1` executado contra `D:\tmp\everbound-qa\profile-test` com `-DisableSkse` (`exit 0`).
  - Criados `bin\SkyrimTogether.exe`, `bin\UI\index.html`, `bin\logs\`, `game\SkyrimSE.exe`, `game\Data` (`Junction` -> Steam `Data\`), `game\Skyrim.ini`, `game\SkyrimPrefs.ini`, `game\Saves\`, sem `skse64_1_7_104.dll`.
  - Confirmado que `<MyDocuments>\My Games\Skyrim Special Edition\Saves` manteve exatamente `2029` arquivos e `Skyrim.ini` manteve o mesmo `LastWriteTimeUtc`.
- **NAO verificado (requer execucao real do `SkyrimSE.exe 1.7.104` com Steam ativo):**
  - Se o binario `SkyrimSE.exe 1.7.104.0` honra `bUseMyGamesDirectory=0` no `Skyrim.ini` da pasta `game\` em vez de ler `Documents\My Games\Skyrim Special Edition\`. *(Caso `1.7.104` ignore `bUseMyGamesDirectory=0`, a alternativa sem tocar `Documents\My Games` real e hook `SHGetKnownFolderPath` no launcher/DLL de teste ou usuario Windows dedicado).*
  - Se `sStartingConsoleCommand=load <save>` pula o menu principal sem exibir o dialogo modal em `1.7.104`.
