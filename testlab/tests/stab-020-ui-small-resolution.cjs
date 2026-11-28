// STAB-020: integration entry point for the standalone UI regression check.
const { spawnSync } = require('node:child_process');
const path = require('node:path');
const script = path.join(__dirname, '..', 'ui', 'stab-020-small-resolution.cjs');
const result = spawnSync(process.execPath, [script], { stdio: 'inherit', env: process.env });
process.exit(result.status ?? 1);