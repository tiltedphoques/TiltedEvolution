# Developer setup and baseline

## Prerequisites

Use a Windows x64 development machine with Visual Studio 2022 (C++ desktop and game workloads), Git, xmake, Node.js and pnpm. Use the upstream-supported Steam game runtime and matching Address Library for SKSE Plugins. Check dependency versions against the pinned tree and lockfiles; record actual versions in the baseline report. Avoid spaces in the checkout path. Do not distribute game files. A Linux server build is a separate validation target.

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
xmake config -m releasedbg
xmake project -k vsxmake
xmake -y
xmake install -o distrib
```

Use `releasedbg` for the injected client. Upstream warns that `debug` mode is server-only. For local debugging, copy installed files from `distrib/bin` into `build/windows/x64/releasedbg` as needed. Verify output paths against the checked-out build files; do not assume a fork rename changes executable names.

```bash
cd Code/skyrim_ui
pnpm install
pnpm deploy:develop
```

Copy `dist/UI` to the runtime output folder (or create a development symlink). Prefer the checked-in lockfile and use a frozen install once verified compatible. For production UI, upstream documents `pnpm deploy:production`. Regenerate VS projects after upstream merges that change the build.

## Smoke test

1. Back up saves, create a clean game profile and install the matching Address Library. Use disposable test saves, not an existing campaign.
2. Start the dedicated server locally using the generated configuration; confirm logs and local binding before exposing ports. Use the existing launcher (`SkyrimTogether.exe` in upstream distribution) or the Skyrim launcher project in Visual Studio.
3. Start two legitimate client instances on appropriate test machines/accounts. Load matching test saves after the introduction for the initial baseline. Use upstream debug UI (F3) and connection UI; verify join, party, movement, cell transition, combat, inventory and clean disconnect.
4. Capture server/client logs, exact runtime, dependency list, build SHA, test duration and results. Compare against unmodified upstream. Never publish dumps unredacted.

## Tests and CI

Inspect `xmake.lua`, `Code/tests`, existing `.github/workflows` and any test targets in the pinned tree. Record the actual test invocation in the first CI implementation rather than invent target names. Build and run supported tests on each PR; use licensed game instances for manual/integration tests outside public CI. Linux server CI must be verified separately; use upstream Docker/build scripts as starting points and pin toolchain/images.

## Upstream integration

```bash
git fetch upstream --tags
git switch everbound-dev
git switch -c upstream-sync/review
git log --oneline HEAD..upstream/dev
```

Review changes and their prerequisites; merge or cherry-pick only after agreement, test and open PR. Never blindly merge upstream `dev` into release branches. Preserve attribution. Maintain a record of upstream commit, local mapping, conflicts and test results.

Source: [upstream build guide](https://wiki.tiltedphoques.com/tilted-online/technical-documentation/build-guide). These commands were documented, not executed against Skyrim in this package.
