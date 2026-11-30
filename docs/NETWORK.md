# Networking and recovery contracts

Proposed design, not an implemented wire format. Audit `Code/encoding`, server and client services first; reuse existing mechanisms where they satisfy these contracts. Do not change protocol compatibility without a versioned migration.

## Session state machine

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Handshake
    Handshake --> Syncing: compatible
    Handshake --> Disconnected: rejected
    Syncing --> Active: snapshot validated
    Active --> Recovering: timeout or divergence
    Recovering --> Syncing: resume accepted
    Recovering --> Disconnected: expired or unsafe
    Active --> Disconnected: leave
    Syncing --> Disconnected: invalid snapshot
```

Handshake negotiates protocol version, game runtime, required capabilities and mod policy. Reject incompatible peers with actionable reasons; do not downgrade silently. Authentication and authorization must be distinct; bind operations to a server-side session and group membership. Disconnect cancels pending local work or marks it unresolved; never grant success without confirmation.

## Replication classes

| Class | Examples | Semantics |
| --- | --- | --- |
| Ephemeral | Movement, animation samples | Sequenced, coalescible, newest valid state wins |
| Critical | Item transfer, quest event, ownership handoff | Reliable delivery plus application-level deduplication and acknowledgement |
| Snapshot | Authoritative shared state at revision R | Bounded, versioned, validated; apply only when consistent |
| Control | Join, leave, permissions, capability | Reliable, authenticated as applicable, rate limited |

Proposed logical envelope: protocol version, message type, session ID, stream sequence, payload length; critical messages additionally carry operation ID and entity revision/epoch as applicable. Define integer widths, max sizes and encoding rules in a separate reviewed wire specification after auditing upstream. No binary layout is implied here.

## Ownership transfer

Server assigns entity network ID, owner session and monotonically increasing epoch. Handoff: freeze or fence previous epoch, obtain a validated state snapshot where possible, choose eligible new owner, publish new epoch, then resume. Reject stale updates even if sender reconnects. If owner disappears, expire lease and use last trusted snapshot or mark entity unavailable. Never allow two valid owners for the same entity simultaneously. Define ID reuse and wrap behavior before implementation.

## Reliable operations

Use operation IDs scoped to session/campaign with a defined retention window. Server verifies authorization, expected revision and preconditions, commits exactly one logical effect, returns result and new revision. Duplicate requests return prior result, not a second effect. Transport reliability alone is insufficient. After timeout, query operation status rather than blindly reapply. A durable confirmation must not be sent before the durable commit when persistence is enabled.

## Reconnection

Server issues a bounded resume capability with expiry; validate campaign and identity. Client reports last acknowledged revision. Send missing operations only if retention and compatibility allow; otherwise send a full supported-state snapshot. Buffer newer updates with strict limits, validate snapshot, apply on appropriate engine thread, acknowledge revision, then resume. On mismatch, stop affected shared operations and offer diagnostics; never forcibly repair arbitrary quest scripts or overwrite a save.

## Fault handling

Test packet delay, loss, duplicates, reorder, disconnect at every transaction step, stale ownership, malformed payload, server restart and slow clients. Measure bandwidth per client, queue backlog, p95 update age, operation latency and resync rates. Prefer improvements to current transport; replacement requires profiling and an ADR.

## Implemented server options that change synchronization (as of `v1.8.4` + Everbound working tree)

This section describes the **current code**, not the proposed design above. Defaults are the values compiled into `Code/server/**`; the dedicated server writes them to `STServer.ini` (`--generate-config [path]`). Behavior marked "not verified in game" was read from code only.

| Option (ini section) | Default | Effect (code) | Notes |
| --- | --- | --- | --- |
| `Gameplay:bEnableMiscQuestSync` | `false` | Quest updates with client quest type 0 (None) or 6 (Miscellaneous) are dropped by the server unless true (`Code/server/Services/QuestService.cpp:13,38-44`). Other quest types are relayed to the party. | Marked "(Experimental)" in the code. Misc quests therefore do not advance for other players by default. Not verified in game. |
| `Gameplay:bSyncPlayerCalendar` | `false` | Copies the date of the player furthest ahead to all clients on connection (`Code/server/GameServer.cpp:42,142`). When enabled the server logs a warning at start-up (`GameServer.cpp:119-122,219-220`). | The warning says the calendar can jump forward or backward and disturb quest timing; with it off, days still progress but the exact date differs slightly between clients. Time speed is separate: `Gameplay:uTimeScale` (default 20, valid 0..1000; invalid values are reset to 20, `GameServer.cpp:524-536`). |
| `Gameplay:bEnableItemDrops` | `false` | The server clears the `Drop` flag on inventory change notifications unless true, and always for remote NPC interactions (`Code/server/Services/InventoryService.cpp:17,92`). | Marked "(Experimental)". With it off, items dropped by a player are not synced as world drops to other clients. Not verified in game; see STAB-022/STAB-024. |
| `Gameplay:bEnableXpSync` | `true` | Combat experience is shared within the party (`Code/server/Services/CharacterService.cpp:46,580`). | |
| `Gameplay:fGoldLossFactor` | `0.0` | Fraction of gold lost on respawn after death (`Code/server/Services/PlayerService.cpp:24,155`). | 0 loses nothing. |
| `Gameplay:bEnableDeathSystem` | `true` | Custom multiplayer death system (`GameServer.cpp:40,141,173`). | Disable only with another mod that replaces death. |
| `Gameplay:bEnablePvp` | `false` | PvP flag sent to clients (`GameServer.cpp:38,139`). | Togglable at runtime by a server command. |
| `Gameplay:bSyncPlayerHomes` | `false` | Chests and displays in player homes and other no-reset zones (`GameServer.cpp:39,140`). | |
| `Gameplay:bEnableGreetings` | `false` | NPC greetings (`GameServer.cpp:37,138`). | Off because they can be spammy with dialogue sync. |
| `Gameplay:bAutoPartyJoin` | `true` | Players join a party automatically while there is only one party and the server is not public (`GameServer.cpp:43,210-212`). | |
| `Gameplay:uDifficulty` | `4` | Difficulty for all players (0 Novice .. 5 Legendary) (`GameServer.cpp:36`). | |
| `GameServer:uPort` / `uMaxPlayerCount` / `bPremiumMode` | `10578` / `8` / `true` | Port; player cap (more than 8 is not recommended); tick rate 60 (true) or 30 (`GameServer.cpp:25-27`). | |
| `Gameplay:bProtagonistMode` | `false` | In a party, only the leader can publish quest progress when enabled. | Protocol v2 appends the mode as a varint after capabilities in `AuthenticationResponse` and after settings in `NotifySettingsChange`. Readers default to disabled when the trailer is absent. |
| `ModPolicy:bEnableModCheck` / `bAllowSKSE` / `bAllowMO2` | `false` / `true` / `true` | Mod policy at join (`GameServer.cpp:45-47`; flagged locked). | Present in the working tree; check against the final handshake code before documenting as released. |

Deliberately **not** claimed here: that any of these options is safe on long sessions, or that turning an experimental option on fixes a specific upstream issue. The two-client rounds recorded in `docs-everbound/EVB-004-smoke-2-clientes.md` did not exercise item drops or misc-quest sync.
