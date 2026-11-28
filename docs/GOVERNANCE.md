# Project governance

Everbound is proposed as an independent open-source project. Maintainers and subsystem owners are not yet assigned. Decisions are recorded in issues, PRs and architecture decision records (ADRs), with evidence and tradeoffs. Keep upstream attribution and welcome upstreamable fixes.

## Branch policy

`everbound-dev`: integration branch and PR target. `main`: stable release line, to be established after preserving existing upstream branches. `upstream-sync/*`: upstream review branches. `fix/*`, `feature/*`, `research/*`, `docs/*`: short-lived work. `release/*`: release stabilization. Do not delete upstream branches or tags during setup. Set default branch and branch protection after the fork owner approves.

Require review and passing relevant checks for protected branches; prevent force-push and deletion. For high-risk engine, network, security or save changes, require independent review before stable release. If a solo maintainer cannot obtain review, publish only clearly marked experimental builds until review is available. Avoid placeholder CODEOWNERS accounts; create ownership rules once maintainers agree.

## Issue lifecycle

New → Needs reproduction → Confirmed → Planned → In progress → Review → QA → Done. Other outcomes: duplicate, upstream fixed, cannot reproduce, out of scope. Use labels `priority:P0`–`priority:P3`, `area:engine`, `area:network`, `area:quests`, `area:world`, `area:inventory`, `area:combat`, `area:ui`, `area:build`, `area:security`, `needs-repro`, `regression`, `good-first-issue`; create them before using them. Keep priority distinct from severity and document release blockers.

## Decision-making

Small fixes use normal PR review. Changes to wire format, dependencies, hook strategy, persistence, platform support, naming of game assets or data migration need ADR and explicit approval. Resolve disagreements through reproducible tests where possible. Maintain a public roadmap, known limitations and release evidence. Avoid promising delivery dates without assigned owners and capacity.
