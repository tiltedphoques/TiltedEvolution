"""Turn client/server logs into counted, timestamped evidence. It reports what the logs say; it never
decides PASS/FAIL (that stays with the gate review). Usage:

  python -m lab.logscan --since 13:32 --until 13:45 A=path/tp_client.log B=path/tp_client_instance_2.log

Use --start-at and --end-at with ISO local timestamps for rounds that cross midnight.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from datetime import datetime
from pathlib import Path

LINE = re.compile(r"^\[(\d{4}-\d{2}-\d{2}) (\d{2}:\d{2}:\d{2})(\.\d+)\] \[(\w+)\](?: \[tid \d+\])?\s+(.*)$")

# name -> regex on the message. Order does not matter; every matching pattern counts.
EVENTS = {
    "connect": re.compile(r"^connect$"),
    "launch_party": re.compile(r"^launchParty$"),
    "remote_quest": re.compile(r"^Remote quest (started|updated|stopped)"),
    "teleport_ok": re.compile(r"^Successfully teleported actor"),
    "ownership_transfer": re.compile(r"^Transferring ownership of local actor"),
    "death_sent": re.compile(r"^Sending death state (true|false) for local actor (\w+)"),
    "kill_to_match": re.compile(r"^Killing actor (\w+) to match server state"),
    "respawn_to_match": re.compile(r"^Respawning actor (\w+) to match server state"),
    "item_request": re.compile(r"^Sending (item|equipment) request"),
    "inventory_request": re.compile(r"^Sending item request"),
    "equipment_request": re.compile(r"^Sending equipment request"),
    "server_player_authenticated": re.compile(r"^New player '.*' \[[0-9a-f]+\] connected with \d+ mods$"),
    "server_player_disconnected": re.compile(r"^Connection ended [0-9a-f]+ - '(?!NULL').*' disconnected$"),
    "server_shutdown_requested": re.compile(r"^Server shutdown requested$"),
    "spawn_request_dup": re.compile(r"already has a spawn request in progress"),
    "remote_already_spawned": re.compile(r"already spawned"),
    "object_created": re.compile(r"^Created object entity"),
}
# STAB-010 probes emit the first sample of each result per site and process.
# Preserve legacy v02a warnings separately: its inventory probe also covered non-actors.
for site, label in (("EquipManager", "equipment"), ("TESObjectREFR.actor_inventory", "actor_inventory")):
    for result in ("before_update", "on_update", "off_update"):
        EVENTS[f"thread_check_{label}_{result}"] = re.compile(
            rf"^thread_check site={re.escape(site)} thread=\d+ update_thread=\d+ result={result}$"
        )
EVENTS["thread_check_legacy_off_update"] = re.compile(
    r"^thread_check site=(EquipManager|TESObjectREFR\.inventory) thread=\d+ update_thread=\d+ "
    r"\(registry accessed off the update thread\)$"
)
for result, fields in (
    ("first_update", ""),
    ("thread_changed", r" previous_thread=\d+"),
    ("reentered", r" depth=\d+"),
    ("overlap", r" active=\d+ depth=\d+"),
):
    EVENTS[f"world_update_{result}"] = re.compile(
        rf"^world_update_context result={result} thread=\d+{fields}$"
    )
for result, fields in (
    ("dispatched", ""),
    ("stale", ""),
    ("queue_full", r" limit=\d+"),
    ("world_update_busy", r" thread=\d+"),
):
    EVENTS[f"enginebridge_equipment_{result}"] = re.compile(
        rf"^enginebridge_equipment result={result}{fields}$"
    )
# Error/warning messages are grouped after masking hex ids and numbers so repeats collapse.
MASK = re.compile(r"\b[0-9A-Fa-f]{4,}\b|\d+")


def parse(
    path: Path,
    date: str | None,
    since: str | None,
    until: str | None,
    *,
    start_at: datetime | None = None,
    end_at: datetime | None = None,
):
    for raw in path.read_text("utf-8", "replace").splitlines():
        m = LINE.match(raw)
        if not m:
            continue
        d, t, fraction, level, msg = m.groups()
        if date and d != date:
            continue
        if since and t < since:
            continue
        if until and t > until:
            continue
        if start_at is not None or end_at is not None:
            stamp = datetime.fromisoformat(f"{d} {t}{fraction}")
            if start_at is not None and stamp < start_at:
                continue
            if end_at is not None and stamp > end_at:
                continue
            t = f"{d} {t}{fraction}"
        yield d, t, level.lower(), msg


def scan(path: Path, date=None, since=None, until=None, *, start_at=None, end_at=None) -> dict:
    counts: Counter = Counter()
    first: dict[str, str] = {}
    last: dict[str, str] = {}
    problems: dict[str, dict] = defaultdict(lambda: {"count": 0, "first": None, "last": None, "example": None})
    samples: dict[str, list] = defaultdict(list)
    for d, t, level, msg in parse(path, date, since, until, start_at=start_at, end_at=end_at):
        for name, rx in EVENTS.items():
            if rx.search(msg):
                counts[name] += 1
                first.setdefault(name, t)
                last[name] = t
                if len(samples[name]) < 3:
                    samples[name].append(f"{t} {msg[:140]}")
        if level in ("error", "warning", "critical"):
            key = f"{level}: {MASK.sub('#', msg)[:120]}"
            p = problems[key]
            p["count"] += 1
            p["first"] = p["first"] or t
            p["last"] = t
            p["example"] = p["example"] or msg[:160]
    return {
        "file": path.name,
        "events": {k: {"count": counts[k], "first": first.get(k), "last": last.get(k), "samples": samples[k]} for k in EVENTS if counts[k]},
        "problems": dict(sorted(problems.items(), key=lambda kv: -kv[1]["count"])),
    }


def to_markdown(results: dict[str, dict]) -> str:
    out = ["# Log scan (evidência bruta; sem veredito)", ""]
    for label, r in results.items():
        out += [f"## {label} · `{r['file']}`", "", "| Evento | Qtd | Primeiro | Último |", "| --- | ---: | --- | --- |"]
        out += [f"| {k} | {v['count']} | {v['first']} | {v['last']} |" for k, v in r["events"].items()] or ["| (nenhum) | 0 | | |"]
        out += ["", "| Problema (ids mascarados) | Qtd | Primeiro | Último |", "| --- | ---: | --- | --- |"]
        out += [f"| {k} | {v['count']} | {v['first']} | {v['last']} |" for k, v in r["problems"].items()] or ["| (nenhum) | 0 | | |"]
        out.append("")
    return "\n".join(out)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--date")
    ap.add_argument("--since")
    ap.add_argument("--until")
    ap.add_argument("--start-at", type=datetime.fromisoformat, help="ISO timestamp in log-local time")
    ap.add_argument("--end-at", type=datetime.fromisoformat, help="ISO timestamp in log-local time")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("logs", nargs="+", help="LABEL=path")
    a = ap.parse_args(argv)
    for bound in (a.start_at, a.end_at):
        if bound is not None and bound.tzinfo is not None:
            ap.error("Timestamp bounds must use the local log clock without a timezone offset")
    if a.start_at is not None and a.end_at is not None and a.start_at > a.end_at:
        ap.error("--start-at must be at or before --end-at")
    res = {}
    for item in a.logs:
        label, _, p = item.partition("=")
        res[label] = scan(Path(p), a.date, a.since, a.until, start_at=a.start_at, end_at=a.end_at)
    print(json.dumps(res, indent=1, ensure_ascii=False) if a.json else to_markdown(res))
    return 0


if __name__ == "__main__":
    sys.exit(main())
