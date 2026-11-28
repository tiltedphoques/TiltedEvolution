# Quality assurance and release criteria

Status: proposed test plan. All results are NOT RUN until evidence is attached. Separate automated tests that can run without Skyrim from manual/integration tests using legally installed game instances.

## Baseline protocol

Pin v1.8.4, full SHA, submodules, game runtime, toolchain, hardware, OS, dependencies, server config, save checkpoint and scenario. Use clean matched mod profiles, fixed routes/durations and repeated runs. Run baseline and fork under equivalent conditions. Record crashes by cause (confirmed mod, game, third party, unknown), session-hours, affected players, quest attempts, operation counts, packet bytes and CPU time. Include all failed runs and report uncertainty; never discard unexplained crashes to improve statistics.

| Metric | Definition | Target (not measured) |
| --- | --- | --- |
| MTBC | Client-hours / confirmed mod crashes; separately report server-hours | 3× baseline |
| Critical desync | Reproducible divergent events / relevant events or session-hours | 90% lower |
| Quest blocker | Blocked attempts / quest attempts | 90% lower |
| Network | Bytes/s/client at same workload, inbound/outbound | 40% lower where feasible |
| CPU | Incremental mod CPU/frame or server tick cost, p95/p99 | 30% lower where feasible |

Zero crashes do not establish infinite reliability. Report exposure and uncertainty; distinguish an observed zero from a guarantee. Avoid percentage comparisons with zero baselines. Use instrumentation overhead controls.

## Test layers

| Layer | Required coverage |
| --- | --- |
| Unit | Encoding, validation, state transitions, revisions and deduplication |
| Integration | Server services, session join/leave, simulated clients, transaction retries |
| Fuzz | Malformed/truncated/oversized messages and unusual values; bounded resources |
| In-game | Hooks, engine objects, UI and save behavior on actual runtime |
| Regression | Every fixed P0/P1 has a reproducible test or manual script |
| Soak / stress | Long sessions, actor churn, memory/queue growth, many operations |
| Compatibility | Supported runtime, OS, required dependency versions and selected mod profiles |

## Core test matrix

| ID | Scenario | Pass condition |
| --- | --- | --- |
| QA-001 | Startup, connect, party, disconnect; repeat 20 times | No crash, residual session or stuck control |
| QA-002 | Cell transitions, fast travel, reconnect | Actors reappear; no duplicate network entities |
| QA-003 | Owner leaves during NPC combat | Single current owner, no stale updates or duplicate actor |
| QA-004 | Two players loot same unique object | One committed transfer, no duplicate or lost item |
| QA-005 | Disconnect before/after transfer acknowledgement | Retry resolves same outcome; conserved inventory |
| QA-006 | Quest trigger, dialogue, scene and item objective | Group progress agrees where supported; no blocker |
| QA-007 | Leader change / reconnect during quest | Either validated continuation or safe refusal with explanation |
| QA-008 | Combat, magic, projectiles, death, respawn | Health/effects converge; no permanently locked controls |
| QA-009 | Sleep/wait, doors, containers, followers | Consistent supported state; no crash |
| QA-010 | Restart server / restore checkpoint | Confirmed durable state preserved; no original save overwritten |
| QA-011 | Incompatible version/load order | Actionable rejection, no partial join |
| QA-012 | Malformed packets and oversized snapshots | Rejected safely; server remains available |
| QA-013 | Long-session NPC churn | No unbounded memory/queue growth, no duplicate IDs |
| QA-014 | Disabled experimental feature / rollback | Safe fallback or explicit unsupported migration |

Network conditions: repeat core replication cases at 20, 80, 150 and 250 ms RTT; loss 0%, 1%, 3%, 5%, jitter 0/20/50 ms and selected reorder/duplicate cases. Use a manageable pairwise matrix and full combinations for high-risk transactions. Test burst outages, not just independent packet loss. Record emulator configuration and actual measured conditions.

## Campaign certification

Main story is mandatory for v1.0; Companions, College of Winterhold, Thieves Guild, Dark Brotherhood, Civil War, Daedric quests, Dawnguard and Dragonborn require individually tracked coverage. Do not advertise an untested questline as supported. Include Helgen separately as a high-risk introduction experiment; initial sessions begin after introduction. Capture quest ID, objective, stages, player roles, save checkpoint and outcomes; compare script/alias/scene behavior where possible.

## Release gates

- No open reproducible P0 or P1 in the advertised support scope; no known save corruption or exploitable critical vulnerability.
- Clean Windows client and Windows/Linux server build, tested package installation and matching protocol handshake.
- Full supported core matrix and main campaign completed with two players, plus representative 4- and 8-player scenarios; explicitly document untested combinations.
- 12-hour uninterrupted two-player session and 24-hour server soak with representative client churn, no confirmed mod crash, no uncontrolled memory or queue growth. These are minimum acceptance runs, not reliability guarantees.
- No duplicate/lost confirmed inventory transactions, no save corruption in tested cases; reconnect and backup/restore drills pass if advertised.
- No material performance regression against baseline without documented review and adjusted scope; attach raw results and limitations. Aspirational improvement targets are reported separately.
- Independent review for high-risk changes, release notes, known limitations, rollback instructions, source/license compliance and artifact hashes.

## Evidence record

Use [QA report template](qa/REPORT_TEMPLATE.md). Test status: NOT RUN, PASS, FAIL, BLOCKED or NOT APPLICABLE (with reason). CI green alone cannot certify in-game behavior.

## Skyrim-independent unit tests (current state)

Run from a built tree with `Tools/Scripts/run-unit-tests.ps1` (does not build). Results recorded on the `v1.8.4` baseline plus Everbound changes, toolset 14.44, `releasedbg` (see `docs/PROGRESS.md`, `docs/BASELINE.md`):

| Test | Expected | Reason when failing |
| --- | --- | --- |
| `TPTests` | pass | n/a |
| `Console_Tests` | pass | n/a |
| `Resources_Tests` | pass | n/a |
| `ESLoader_Tests` | **known fail** | needs a Skyrim `Data\` directory plus `loadorder.txt` next to the binary (`Code/components/es_loader/ESLoaderTest.cpp`) |
| `TiltedReverse_Tests` | **known fail** | loads `DLL.dll`/`DLL_r.dll`, which is not built, and calls `GetProcAddress` without a null check (access violation) |

The script never hides a state change: a known-fail test that starts passing exits with code 2. Known failures are not fixed; do not describe them as passing. No workflow result from GitHub-hosted CI exists yet.
