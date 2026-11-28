# Upstream references and audit boundaries

Reference date: 2026-11-27. Initial baseline proposed: TiltedEvolution v1.8.4, abbreviated commit `54b3a85`. Resolve and record the full SHA locally before development.

| Reference | Use |
| --- | --- |
| [Repository and README](https://github.com/tiltedphoques/TiltedEvolution) | Project topology, GPL statement, contribution rules |
| [Release history](https://github.com/tiltedphoques/TiltedEvolution/releases) | Baseline tag and historical fixes |
| [v1.8.4](https://github.com/tiltedphoques/TiltedEvolution/releases/tag/v1.8.4) | Initial reproducible reference |
| [Build guide](https://wiki.tiltedphoques.com/tilted-online/technical-documentation/build-guide) | Toolchain and development steps |
| [Code guidelines](https://github.com/tiltedphoques/TiltedEvolution/blob/dev/CODE_GUIDELINES.md) | C++20 and naming conventions |
| [FAQ](https://github.com/tiltedphoques/gitbook-wiki/blob/main/general-information/faq.md) | Upstream platform and compatibility scope |
| [Issues](https://github.com/tiltedphoques/TiltedEvolution/issues) / [PRs](https://github.com/tiltedphoques/TiltedEvolution/pulls) | Triage inputs |
| [Mod compatibility tracker](https://github.com/tiltedphoques/Mod-Compatibility) | Compatibility research leads |

Upstream 1.8.4 release notes already include party quest progression, movement and multiple crash fixes; 1.8.3 includes NPC duplication fixes. Retest regressions before implementing duplicate fixes. Documentation may refer to a different branch than the pinned baseline; confirm actual files and tool targets locally.

## Limits

No source checkout, complete issue export, build, in-game test, benchmark, release, branch protection or GitHub settings change was executed during preparation of this package. The previous issue investigation was partial, not a complete individual audit. Proposed modules, protocol, targets and support scope are not implemented features. No name/trademark clearance was performed. Use the backlog to close these gaps before public claims.
