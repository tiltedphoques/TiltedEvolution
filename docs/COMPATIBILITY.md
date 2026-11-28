# Compatibility and support policy

No Everbound compatibility has been certified. Upstream FAQ targets Steam Skyrim SE 1.6.117x; this fork currently targets exact 1.7.104 (owner decision 2026-11-28; 1.6.1170 compiles but is not validated), Windows x64 client, Windows/Linux x64 server and matching Address Library. Anniversary Upgrade paid content is not required and is excluded from clean-profile tests. Keep matching game files and required plugin versions; do not install simultaneous Together/Everbound client versions into one profile.

## Support tiers

| Tier | Meaning |
| --- | --- |
| S | Certified for an exact version/profile and defined scenarios |
| A | Tested with documented limitations |
| B | Needs integration patch; not supported without it |
| C | Experimental or known instability |
| F | Known incompatible in stated environment |
| U | Unknown / not tested (default) |

A classification applies to a specific version, runtime, dependencies and scenario, not all versions of a mod. Record whether a mod merely loads, plays locally, or synchronizes across clients. Graphics-only changes may be less risky but are not automatically certified. A mod list that works individually may fail in combination.

## Validation workflow

1. Test clean baseline with required dependencies, then add one mod at a time.
2. Record runtime, mod version, load order, plugin hashes where appropriate, server version and reproduction steps. Do not publish personally identifying paths or proprietary files.
3. Test join, disconnect, cells, combat, quests and save/reload; add targeted scenarios for changed systems.
4. Record evidence, limitations and tier. Revalidate on major runtime/mod updates.

Proposed handshake: negotiate required runtime and protocol, compare relevant gameplay plugin manifests and version/hash policy, warn for optional visual differences only after validation. A hash match cannot prove compatibility. Never auto-install executable mods from peers. Allow policy exceptions only when explicitly supported by the server and clearly disclosed.

Sources: [upstream FAQ](https://github.com/tiltedphoques/gitbook-wiki/blob/main/general-information/faq.md), [upstream compatibility tracker](https://github.com/tiltedphoques/Mod-Compatibility). Use reports as leads, not Everbound certification.

## Experimental server options and compatibility

These options default to **off** and are not part of any certified profile (tier U until tested; treat as tier C when enabled): `Gameplay:bEnableMiscQuestSync`, `Gameplay:bEnableItemDrops` (both marked "(Experimental)" in the server code) and `Gameplay:bSyncPlayerCalendar` (the server warns at start-up that it can disturb quest timing). A profile that changes any of them must record it with the test results. Mods that add miscellaneous quests, drop or spawn items, or change the calendar or time scale can interact with these options; no such interaction has been tested. Defaults and code references: `docs/NETWORK.md`, section "Implemented server options that change synchronization".
