# Known Issues — v1.8.4 Baseline

Confirmed, reproduced, or tool-verified issues as of 2026-11-28. Static-only findings (not reproduced) live in `docs/AUDIT.md` and `docs-everbound/ARQUITETURA-AUDITORIA.md`; this file is for things actually observed failing.

## Confirmed by execution

1. **`TiltedReverse_Tests` crashes (SIGSEGV).** `Libraries/TiltedReverse/Code/tests/src/reverse.cpp:21-32` calls `LoadLibraryA("DLL.dll")` for a DLL that is not built and does not null-check the result before calling `GetProcAddress`. Exit code `-1073741819`. Reproduced by Neon 2 and re-run by Claude Code #2. Upstream-inherited, not introduced here.
2. **`ESLoader_Tests` fails (0/8) in a clean checkout.** `Code/components/es_loader/ESLoaderTest.cpp:6-7` requires a Skyrim `Data\` directory and `loadorder.txt` next to the test binary. Not a code defect; an environment/fixture gap. Candidate fix tracked as STAB-015.
3. **Server crash on duplicate `AuthenticationRequest` (A-13).** Confirmed live with a loopback-only probe client, not just statically: `PlayerManager::Create` returns `nullptr` on an existing connection id, and `GameServer::HandleAuthenticationRequest` (`Code/server/GameServer.cpp:904-905`) doesn't check before calling `pPlayer->SetEndpoint(...)`. Access violation reading near-null, symbolized against the matching PDB. Tracked as STAB-002. **Do not** treat the reproduction steps as a tool to run against anything but an isolated loopback test server.
4. **MSVC 14.52 (VS 2026 default toolset) fails to build `v1.8.4`.** `error C2127` in `Code/immersive_launcher/loader/MemoryLayout.cpp(35)`: a `constinit` entity initialized with a `reinterpret_cast`, which that toolset rejects. Workaround: build with `--vs_toolset=14.44`. Matches a report on upstream PR #891.
5. **`Code/skyrim_ui` fails to install with Node 24 / pnpm 12.** `ERR_PNPM_BROKEN_LOCKFILE`: the checked-in lockfile is v6, which pnpm 12 can't read. Works with Node 20.20.2 + pnpm 9.15.9, matching upstream CI's pin.

## Environment/documentation mismatches found

6. **README/ROADMAP say the target runtime is 1.6.1170; the actual `v1.8.4` default (`skyrim_version=latest`) targets 1.7.104.0** (`Code/client/main.cpp:12-16`). The owner's installed game is 1.7.104.0. Owner decided (2026-11-28) to use 1.7.104 as the current target. README, README.pt-BR, COMPATIBILITY and CLAUDE.md corrected on 2026-11-28 (1.6.1170 compiles but is not validated). ROADMAP had no 1.6.1170 reference. STAB-016 reduced to: confirm ROADMAP wording and re-check upstream docs.
7. **No CI workflow executes the unit test binaries** (`TPTests`, `Console_Tests`, `Resources_Tests`, `ESLoader_Tests`). `xmake -y` compiles them; nothing runs them. Tracked as STAB-015.

## Not reproduced (leads only)

- Issue #952 (Linux server crash in `EVP_DigestSignUpdate`): no code difference between `v1.8.4` and `dev`; not reproduced on this (Windows) baseline.
- Issue #610 (invisible players after cell load): static hypothesis in `CharacterService::RunSpawnUpdates`, not reproduced (requires the blocked smoke test).

## Packaging

8. **`xmake install -o <dir>` não inclui a pasta `UI\`.** O cliente carrega `<pasta do exe>\UI\index.html` (`Libraries/TiltedUI/Code/ui/src/OverlayApp.cpp:61`); sem ela o overlay mostra uma página de erro do navegador embutido. Reproduzido em 2026-11-28 com `distrib-latest\bin` (o build de `build\...\releasedbg` tinha `UI\` porque o Neon 2 a copiou à mão). Contornado copiando `Code/skyrim_ui/dist/UI`. Tarefa sugerida: empacotamento reprodutível (STAB-015/016).
