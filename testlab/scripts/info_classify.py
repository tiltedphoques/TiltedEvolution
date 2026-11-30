"""Offline classifier for dialogue INFO fragments (Protagonist Controller research).

For every TIF__<INFOID> script decompiled with Champollion it records what the fragment does:
  quest    - changes quest state (SetStage, SetCurrentStageID, Start/Stop, objectives, CompleteQuest, SendStoryEvent)
  service  - opens a merchant or service UI (ShowBarterMenu, training, gift, repair)
  other    - anything else (items, spells, reputation...)
The result is a table INFO form id -> classes; it is DERIVED metadata from the player's own installation and is
written outside the repository. Never redistribute decompiled scripts.

Usage: python info_classify.py <decompiled psc dir> <out.json>
"""
import json
import re
import sys
from pathlib import Path

QUEST = re.compile(r"\.(SetStage|SetCurrentStageID|SetObjectiveDisplayed|SetObjectiveCompleted|SetObjectiveFailed|CompleteQuest|CompleteAllObjectives|FailAllObjectives|SendStoryEvent)\(|\.(Start|Stop)\(\)|\.Reset\(\)", re.I)
SERVICE = re.compile(r"ShowBarterMenu|ShowTrainingMenu|ShowGiftMenu|ShowRepairMenu|ShowRepair|OpenInventory|ShowEnchant|ShowAlchemy", re.I)
ID = re.compile(r"tif__([0-9a-f]{8})\.psc$", re.I)


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2])
    table, counts = {}, {"quest": 0, "service": 0, "both": 0, "other": 0}
    for path in src.rglob("tif__*.psc"):
        m = ID.search(path.name)
        if not m:
            continue
        text = path.read_text("latin1")
        quest, service = bool(QUEST.search(text)), bool(SERVICE.search(text))
        kind = "both" if quest and service else "quest" if quest else "service" if service else "other"
        counts[kind] += 1
        table[m.group(1).upper()] = kind
    out.write_text(json.dumps(table, indent=0, sort_keys=True), "utf-8")
    print(json.dumps(counts))


if __name__ == "__main__":
    main()
