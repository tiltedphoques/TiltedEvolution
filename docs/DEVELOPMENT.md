# Developer setup and baseline

## Prerequisites

Use a Windows x64 development machine with Visual Studio (C++ desktop and game workloads) providing the **MSVC v143 toolset 14.44** (VS 2022 17.14, or a newer VS with that toolset installed), Git, xmake, and Node.js 20 with pnpm 9 for the UI. The current runtime target is **Skyrim SE 1.7.104** (`--skyrim_version=latest`, see `docs/COMPATIBILITY.md`; 1.6.1170 compiles but is not validated) with the matching Address Library for SKSE Plugins.

Verified toolchain pins for `v1.8.4` (see `docs/BASELINE.md`, `docs-everbound/EVB-002-build-baseline.md`): toolset 14.44 is required because the default VS 2026 toolset 14.52 fails with `C2127` in `Code/immersive_launcher/loader/MemoryLayout.cpp(35)`; the UI lockfile is v6, so Node 20.20.2 + pnpm 9.15.9 work and pnpm 12 / Node 24 fail with `ERR_PNPM_BROKEN_LOCKFILE`. Check dependency versions against the pinned tree and lockfiles; record actual versions in the baseline report. Avoid spaces in the checkout path. Do not distribute game files. A Linux server build is a separate validation target.

## Clone and pin

Create your GitHub fork first. Replace `YOUR_USER` with your actual account. Commands assume a fresh clone, not an existing working tree.

```bash
git clone --recursive https://github.com/YOUR_USER/SkyrimEverbound.git
cd SkyrimEverbound
git remote add upstream https://github.com/tiltedphoques/TiltedEvolution.git
git fetch upstream --tags
git rev-parse v1.8.4^{commit}
git switch -c everbound-dev v1.8.4
git submodule update --init --recursive
git rev-parse HEAD
git submodule status --recursive
git push -u origin everbound-dev
```

The full SHA must be recorded and checked against upstream's published tag (abbreviated `54b3a85`). Stop if it differs. Preserve the original branches and history. Capture tool versions, environment and submodule SHAs in the baseline report.

## Build

From a suitable VS developer shell at repository root:

```bash
xmake config -m releasedbg --skyrim_version=latest --vs_toolset=14.44
xmake project -k vsxmake
xmake -y
xmake install -o distrib
```

Use `releasedbg` for the injected client. Pass `--vs_toolset=14.44` on a machine whose default toolset is newer; after changing toolset, clear the xmake package cache, because packages built with another toolset can fail to link (`LNK2019 __std_rotate` was observed). Upstream warns that `debug` mode is server-only. For local debugging, copy installed files from `distrib/bin` into `build/windows/x64/releasedbg` as needed. Verify output paths against the checked-out build files; do not assume a fork rename changes executable names.

```bash
cd Code/skyrim_ui
pnpm install
pnpm deploy:develop
```

Use Node 20.20.2 and pnpm 9.15.9 here. Build the UI **before** `xmake install` for a distributable package: `xmake install` copies `Code/skyrim_ui/dist/UI` to `<install dir>/bin/UI` when it exists (STAB-021; reported working in a manual check, see `docs-everbound/STAB-STATUS.md`) and prints a warning when it does not. When running from `build/windows/x64/releasedbg`, copy `dist/UI` there yourself (or create a development symlink); the game loads `<exe dir>\UI\index.html`. Prefer the checked-in lockfile and use a frozen install once verified compatible. For production UI, upstream documents `pnpm deploy:production`. Regenerate VS projects after upstream merges that change the build.

## Smoke test

1. Back up saves, create a clean game profile and install the matching Address Library. Use disposable test saves, not an existing campaign.
2. Start the dedicated server locally using the generated configuration; confirm logs and local binding before exposing ports. Use the existing launcher (`SkyrimTogether.exe` in upstream distribution) or the Skyrim launcher project in Visual Studio.
3. Start two legitimate client instances on appropriate test machines/accounts. Load matching test saves after the introduction for the initial baseline. Use upstream debug UI (F3) and connection UI; verify join, party, movement, cell transition, combat, inventory and clean disconnect.
4. Capture server/client logs, exact runtime, dependency list, build SHA, test duration and results. Compare against unmodified upstream. Never publish dumps unredacted.

## Tests and CI

Skyrim-independent unit tests are built by `xmake -y` and run with `powershell -File Tools/Scripts/run-unit-tests.ps1` from a built tree (default `build\windows\x64\releasedbg`). `TPTests`, `Console_Tests` and `Resources_Tests` must pass; `ESLoader_Tests` and `TiltedReverse_Tests` are listed known failures (see `docs/TESTING.md`). Exit code 0 = as expected, 1 = a required test failed or is missing, 2 = a known failure now passes. Execution on GitHub-hosted CI has **not** been verified. Build and run supported tests on each PR; use licensed game instances for manual/integration tests outside public CI. Linux server CI must be verified separately; use upstream Docker/build scripts as starting points and pin toolchain/images.

## Upstream integration

```bash
git fetch upstream --tags
git switch everbound-dev
git switch -c upstream-sync/review
git log --oneline HEAD..upstream/dev
```

Review changes and their prerequisites; merge or cherry-pick only after agreement, test and open PR. Never blindly merge upstream `dev` into release branches. Preserve attribution. Maintain a record of upstream commit, local mapping, conflicts and test results.

Source: [upstream build guide](https://wiki.tiltedphoques.com/tilted-online/technical-documentation/build-guide). These commands were documented, not executed against Skyrim in this package.
