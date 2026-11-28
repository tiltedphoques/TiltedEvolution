# Baseline Record — v1.8.4

## Source

| Item | Value |
| --- | --- |
| Upstream repo | `tiltedphoques/TiltedEvolution` |
| Tag | `v1.8.4` |
| Full commit SHA | `54b3a858e228dc8807ed65bc3f9ac3c3f81b610d` |
| Fork | `github.com/Luudzy/SkyrimEverbound` (not pushed yet) |
| Local branch | `everbound-dev` (pinned to the SHA above) |
| `dev` branch | `13ff0b5a934bf3016c8c898d9a019aa04e5c1fb0`, preserved untouched, 23 commits ahead of `v1.8.4` |

## Submodules (at `v1.8.4`)

| Submodule | SHA |
| --- | --- |
| `Libraries/TiltedConnect` | `e6f5759364a64462e717db1153781a7eae26a13e` |
| `Libraries/TiltedHooks` | `d7c175b86975679eb05883c097d7eb1c2165226a` |
| `Libraries/TiltedReverse` | `55ee3f29c62fea247148e57b94ec4941055139ed` |
| `Libraries/TiltedUI` | `0bec46b174d730832cbe0a10e8162bf6b0d3d66b` |

## Toolchain that successfully builds this baseline

| Tool | Version | Notes |
| --- | --- | --- |
| OS | Windows 11 Home, build 26200 | |
| Visual Studio | Community 2026, 18.7.3+11925.98 (Dev18) | No VS 2022 installed; VS 2026 ships multiple MSVC toolsets |
| MSVC toolset | **14.44.35207 (v143)** | **Required.** The VS2026 default (14.52.36418) fails: `error C2127` in `Code/immersive_launcher/loader/MemoryLayout.cpp(35)` |
| xmake | 3.1.2+HEAD.5d21e9daf | installed via winget |
| Node.js (C++ build) | not needed | |
| Node.js (UI build) | **20.20.2** (via `fnm`), **not** the system 24.18.0 | System pnpm 12 + Node 24 fails (`ERR_PNPM_BROKEN_LOCKFILE`, lockfile v6) |
| pnpm (UI build) | **9.15.9** (via `npx pnpm@9`) | matches upstream CI's pin for v1.8.4 |
| Python | 3.10.11 | |
| GitHub CLI | 2.106.0, authenticated | |

## Build artifacts (both runtime targets built and hashed)

Full SHA-256 table in `docs-everbound/EVB-002-build-baseline.md` section 8. Server/launcher/EarlyLoad/TPProcess binaries are bit-identical between the `1.6.1170` and `latest`(1.7.104) builds; only `SkyrimTogether.exe`/`.pdb` (the client, which embeds `kSupportedGameVersions`) differ.

| Build | `SkyrimTogether.exe` SHA-256 |
| --- | --- |
| `--skyrim_version=1.6.1170` | `8b65edd6b7eac49c1d567e013623c7160e72d549250f27b863aa85b90fcf1ae3` |
| `--skyrim_version=latest` (1.7.104.0) | `989230be85acae5b37d99863bea9bf90c3a8cd87a5e9ddb8a6196f84a535b592` |

PDB GUID/Age pairing verified for `SkyrimTogether`, `SkyrimTogetherServer`, `STServer` — see `docs-everbound/EVB-006-validacao.md`.

## Unit test results (executed, not just compiled)

| Target | Result |
| --- | --- |
| `TPTests` | PASS — 63 assertions, 6 test cases |
| `Console_Tests` | PASS — 6/6 |
| `Resources_Tests` | PASS — 13/13 |
| `ESLoader_Tests` | FAIL (0/8) — missing Skyrim `Data\`/`loadorder.txt` fixture, not a code defect |
| `TiltedReverse_Tests` | FAIL (SIGSEGV) — missing test DLL, no null-check; upstream-inherited |

## Server idle baseline (no clients, no game — the only metric currently measurable)

From `docs-everbound/EVB-004-medicoes-parciais.md`: startup to ready message 53.6 ms; CPU ≈0.21% of one core over 15 s; working set 16.6–17.9 MiB; private memory ≈71 MiB. **Not** a network/sync/in-game baseline — those remain BLOCKED pending the two-client smoke test (see `docs/PROGRESS.md`).

## Game environment on the owner's machine (read-only, verified)

| Item | Value |
| --- | --- |
| Install path | `F:\SteamLibrary\steamapps\common\Skyrim Special Edition` |
| `SkyrimSE.exe` | 1.7.104.0 |
| SKSE64 | present, matches 1.7.104 |
| Address Library | `versionlib-1-7-104-0.bin` present (also `versionlib-1-6-1170-0.bin`) |
| DLCs | Dawnguard, HearthFires, Dragonborn, Update.esm, plus Creation Club content, all present |
| Third-party SKSE plugins | none found (quarantine not needed) |
