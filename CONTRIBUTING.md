# Contributing to Skyrim Everbound

All contributions are welcome: C++, testing, documentation, translations, build tooling and compatibility reports. Please follow the [code of conduct](CODE_OF_CONDUCT.md).

## Workflow

1. Search existing fork/upstream issues; link related reports. Open a new issue if necessary and agree on scope before large changes.
2. Reproduce the problem on the pinned baseline with a clean profile. Record exact game/mod version, OS, logs and steps. Never attach proprietary binaries, credentials or unredacted crash dumps.
3. Fork or clone the Everbound repository; build via [DEVELOPMENT.md](docs/DEVELOPMENT.md). Branch from `everbound-dev` (`fix/evb-012-reference-lifetime`, `feature/...`, `docs/...`).
4. Make the smallest meaningful change. Follow upstream `CODE_GUIDELINES.md`, `.clang-format` and [engineering rules](docs/ENGINEERING.md). Add regression tests or explicitly document why a manual test is needed.
5. Run relevant checks and record commands, results, test environment and evidence. Do not report skipped tests as passing.
6. Open a PR to `everbound-dev`, not the release branch. Link the issue and include migration/rollback risks. Request subsystem review. Address feedback with new commits until review is complete.

## Definition of done

- Reproduction, root cause (or explicitly bounded hypothesis) and change scope documented.
- Tests demonstrate old failure and new behavior where practical.
- No known new P0/P1 regression; format/build/tests pass for affected targets.
- Engine lifetime, threading, protocol and save risks reviewed when relevant.
- Logs contain no secrets; documentation and compatibility notes updated.
- Maintainer approval and release note recorded. High-risk changes need independent review; if unavailable, remain experimental.

## Commits and reviews

Prefer `fix(client): reject stale actor handle`, `test(network): cover duplicate event`, `docs: describe recovery limitations`. Keep upstream cherry-picks traceable (`git cherry-pick -x` when applicable). Avoid mixing formatting, renaming and behavior changes. Do not force-push shared branches or commit generated binaries. PR authors confirm they have permission to contribute under the existing project license; no additional CLA is proposed.

## Reporting and security

Use the bug template for functional issues, the compatibility template for mod reports, and the feature template for proposals. For vulnerabilities, use the private process in [SECURITY.md](SECURITY.md). Do not contact upstream support for fork-only problems.
