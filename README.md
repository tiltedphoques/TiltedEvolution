# Skyrim Everbound

**One world. Many adventures.**

[Português (Brasil)](README.pt-BR.md) · [Roadmap](ROADMAP.md) · [Architecture](docs/ARCHITECTURE.md) · [Contributing](CONTRIBUTING.md)

> **Development status: pre-alpha / foundation.** This is the proposed documentation for an independent fork of Skyrim Together Reborn (TiltedEvolution). No Everbound release, benchmark, or compatibility certification has been completed yet.

## Vision

Skyrim Everbound aims to make cooperative Skyrim campaigns reliable, consistent and recoverable without sacrificing the original game's exploration and freedom. Stability comes before features. Changes must be measurable, reproducible, and reversible wherever possible.

## Project goals

- Reduce crashes, blocked quests, duplicate entities and inconsistent inventories.
- Make reconnection and recovery safe and predictable.
- Preserve existing upstream functionality while improving it incrementally.
- Validate complete cooperative campaigns, initially with two players, eventually with groups of up to eight.
- Provide transparent diagnostics, automated regression tests and documented compatibility.

## Initial support target

| Component | Target (not yet certified) |
| --- | --- |
| Game | Skyrim Special Edition, Steam, runtime 1.7.104 (current target; 1.6.1170 builds but is not validated) |
| Client | Windows x64 |
| Dedicated server | Windows and Linux x64 |
| Players | 2 initially; 2–8 for v1.0 validation |
| Mods | Clean baseline with required dependencies; other mods tested separately |
| Upstream | TiltedEvolution v1.8.4 (`54b3a85` abbreviated commit) |

VR, Oldrim, consoles, alternative storefronts, additional runtime versions and arbitrary modlists are outside the initial support scope. Upstream compatibility is not Everbound certification. Do not use experimental builds on your only save.

## Getting started

There is no Everbound binary release yet. Developers can follow [the build guide](docs/DEVELOPMENT.md) to reproduce the upstream baseline before changing code. Players should consult [compatibility](docs/COMPATIBILITY.md) and [testing guidance](docs/TESTING.md). For the original mod, see the [upstream wiki](https://wiki.tiltedphoques.com/tilted-online/).

## Documentation

| Document | Purpose |
| --- | --- |
| [Roadmap](ROADMAP.md) | Milestones, dependencies and release gates |
| [Architecture](docs/ARCHITECTURE.md) | Current topology and proposed evolution |
| [Development](docs/DEVELOPMENT.md) | Build, debugging and Git workflow |
| [Engineering standards](docs/ENGINEERING.md) | C++/engine/network coding conventions |
| [Testing](docs/TESTING.md) | Regression matrix and measurable quality targets |
| [Protocol](docs/NETWORK.md) | Replication, ownership and recovery contracts |
| [Compatibility](docs/COMPATIBILITY.md) | Support tiers and mod policy |
| [Backlog](docs/BACKLOG.md) | Initial issue/PR triage and implementation tasks |
| [Release process](docs/RELEASING.md) | Versioning, packaging and rollback |
| [Governance](docs/GOVERNANCE.md) | Maintainer responsibilities and decisions |
| [Sources](docs/UPSTREAM.md) | Baseline references and audit limits |

## Contributing

Start with [CONTRIBUTING.md](CONTRIBUTING.md), follow the inherited code conventions and submit small, independently testable changes. Report security issues privately as described in [SECURITY.md](SECURITY.md).

## Credits and licensing

Everbound is an independent continuation based on [TiltedEvolution](https://github.com/tiltedphoques/TiltedEvolution), created by the Skyrim Together / Tilted Phoques team and contributors. Preserve upstream copyright notices, commit history, license and third-party notices. The upstream project is GPL-3.0-or-later; distributed derivative code must comply with that license. See [attribution and licensing](docs/ATTRIBUTION.md). Skyrim and related marks belong to their respective owners. No affiliation or endorsement by Bethesda or the upstream team is implied.
