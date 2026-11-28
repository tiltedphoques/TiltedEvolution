# Release engineering

Proposed versioning: Everbound `v0.0.1` onward; use SemVer for the fork, with separate explicit wire-protocol and persistence schema versions. A version bump does not itself certify compatibility. Mark alpha/beta builds as pre-release; avoid collision with upstream tags or artifacts. Keep upstream tags/history intact; select unique fork tag names if collisions occur (e.g. `everbound-v0.1.0`).

## Release process

1. Freeze scope and create `release/<version>` from reviewed `everbound-dev`.
2. Pin commit, submodules, toolchain, build dependencies and CI configuration. Build clean Windows client, Windows/Linux server and UI using verified upstream targets.
3. Run automated checks and [release gates](TESTING.md#release-gates) appropriate to advertised scope. For early alpha, publish exact skipped gates and label experimental; never present it as stable.
4. Verify installation on clean profiles, server configuration, protocol mismatch rejection and upgrade/rollback. Retain existing executable and plugin identifiers until migration is explicitly validated.
5. Package client and server separately with license, notices, build metadata, version/compatibility manifest, SHA-256 checksums and debug symbols as separate artifacts. Do not bundle proprietary game files or secrets. Publish corresponding source, including required build scripts and relevant changes, under applicable license terms.
6. Review release notes and known issues. Tag the exact approved commit; publish only after required checks and review. Keep upstream release history and add fork notes in [EVERBOUND_CHANGELOG.md](EVERBOUND_CHANGELOG.md).
7. Merge verified release changes back into development; monitor reports and track regressions. Withdraw defective packages when necessary; publish advisory and corrective version rather than silently replacing artifacts.

## Rollback and saves

Document whether protocol, server database and save state are backward compatible. Back up the original save, matching co-save if applicable, server config and campaign database before upgrades. Roll back binaries together with compatible state; do not downgrade a migrated database without a tested reverse migration. If impossible, restore backup and clearly warn about progress loss after backup.

## CI policy

Review existing workflows before editing. Required checks should include formatting for changed C++ files, Windows build, Linux server build, relevant automated tests, UI build if changed and package smoke checks. Add sanitizer/fuzz jobs only where supported by the component. Avoid running untrusted PR code with write tokens or repository secrets. Manual in-game evidence is an additional gate, not a CI simulation. No new workflow is supplied by this documentation package.
