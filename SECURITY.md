# Security policy

## Supported versions

Everbound is pre-alpha; no production release or security support window exists yet. Once stable, the latest stable line will receive fixes subject to available maintainers; any other supported lines must be explicitly documented here.

## Reporting vulnerabilities

Use GitHub Security Advisories private vulnerability reporting once maintainers enable it in the fork's settings. **Maintainers: enable and verify this channel before public launch.** Until it is configured, do not publish exploit details in issues; contact a maintainer privately through a verified channel if one is available. No unverified contact address is provided.

Include affected build/commit, environment, impact, safe reproduction, relevant redacted logs and whether exploitation requires authentication. Do not test against third-party servers without authorization. Avoid sending saves, credentials, IP addresses or full dumps unless necessary and explicitly agreed through a private channel.

## Handling

Triage severity, establish affected versions, reproduce in isolation, develop and review a patch, run regression/fuzz tests, coordinate disclosure with upstream if affected, publish advisory and remediation. Aim to acknowledge within seven days when staffed; this is a target, not a guarantee. Never expose reporter identity without permission.

## Engineering requirements

Treat network data as untrusted; enforce bounds before allocation, authorization per operation, session isolation, rate limits and safe failure. Do not rely on client claims for shared-state permissions. Audit dependency provenance and secret handling. Diagnostics default to local storage; remote submission is opt-in. No promise of cheat-proof or internet-hardened operation until independently validated.
