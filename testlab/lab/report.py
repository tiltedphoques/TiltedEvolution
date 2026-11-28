"""Structured reports. Status is exactly one of PASS FAIL BLOCKED NOT_RUN."""
from __future__ import annotations

import json
import time
from pathlib import Path

STATUSES = {"PASS", "FAIL", "BLOCKED", "NOT_RUN"}


class Report:
    def __init__(self, root: Path, name: str):
        self.dir = root / f"{time.strftime('%Y%m%d-%H%M%S')}-{name}"
        self.dir.mkdir(parents=True, exist_ok=True)
        self.data = {"name": name, "started": time.strftime("%Y-%m-%dT%H:%M:%S"), "results": []}

    def add(self, scenario: str, status: str, evidence: dict | None = None, note: str = ""):
        if status not in STATUSES:
            raise ValueError(f"invalid status {status!r}")
        self.data["results"].append({"scenario": scenario, "status": status, "note": note, "evidence": evidence or {}})

    def write(self) -> Path:
        (self.dir / "report.json").write_text(json.dumps(self.data, indent=2, ensure_ascii=False), "utf-8")
        md = [f"# TestLab {self.data['name']} ({self.data['started']})", "", "| Scenario | Status | Note |", "| --- | --- | --- |"]
        md += [f"| {r['scenario']} | {r['status']} | {r['note']} |" for r in self.data["results"]]
        (self.dir / "report.md").write_text("\n".join(md) + "\n", "utf-8")
        return self.dir
