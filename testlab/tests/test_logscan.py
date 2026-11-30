from datetime import datetime

from lab.logscan import scan


def test_reports_thread_check_evidence_by_site_and_result(tmp_path):
    log = tmp_path / "client.log"
    log.write_text(
        "[2026-11-28 20:00:00.001] [debug] thread_check site=EquipManager thread=10 update_thread=0 result=before_update\n"
        "[2026-11-28 20:00:01.001] [debug] thread_check site=EquipManager thread=10 update_thread=10 result=on_update\n"
        "[2026-11-28 20:00:02.001] [warning] [tid 12] thread_check site=TESObjectREFR.actor_inventory thread=12 update_thread=10 result=off_update\n"
        "[2026-11-28 20:00:03.001] [warning] thread_check site=TESObjectREFR.inventory thread=12 update_thread=10 (registry accessed off the update thread)\n",
        encoding="utf-8",
    )

    events = scan(log)["events"]

    assert {key: value["count"] for key, value in events.items()} == {
        "thread_check_equipment_before_update": 1,
        "thread_check_equipment_on_update": 1,
        "thread_check_actor_inventory_off_update": 1,
        "thread_check_legacy_off_update": 1,
    }
    assert events["thread_check_actor_inventory_off_update"]["first"] == "20:00:02"
    assert "thread_check_actor_inventory_on_update" not in events


def test_distinguishes_world_update_migration_reentry_and_overlap(tmp_path):
    log = tmp_path / "client.log"
    log.write_text(
        "[2026-11-28 20:00:00.001] [debug] world_update_context result=first_update thread=10\n"
        "[2026-11-28 20:00:01.001] [debug] world_update_context result=thread_changed thread=12 previous_thread=10\n"
        "[2026-11-28 20:00:02.001] [warning] world_update_context result=reentered thread=12 depth=2\n"
        "[2026-11-28 20:00:03.001] [warning] world_update_context result=overlap thread=14 active=2 depth=1\n",
        encoding="utf-8",
    )

    events = scan(log, since="20:00:01", until="20:00:03")["events"]
    assert {key: value["first"] for key, value in events.items()} == {
        "world_update_thread_changed": "20:00:01",
        "world_update_reentered": "20:00:02",
        "world_update_overlap": "20:00:03",
    }


def test_records_enginebridge_pilot_outcomes(tmp_path):
    log = tmp_path / "client.log"
    log.write_text(
        "[2026-11-28 20:00:00.001] [debug] enginebridge_equipment result=dispatched\n"
        "[2026-11-28 20:00:01.001] [debug] enginebridge_equipment result=stale\n"
        "[2026-11-28 20:00:02.001] [warning] enginebridge_equipment result=queue_full limit=1024\n"
        "[2026-11-28 20:00:03.001] [warning] enginebridge_equipment result=world_update_busy thread=12\n",
        encoding="utf-8",
    )

    assert {key: value["count"] for key, value in scan(log)["events"].items()} == {
        "enginebridge_equipment_dispatched": 1,
        "enginebridge_equipment_stale": 1,
        "enginebridge_equipment_queue_full": 1,
        "enginebridge_equipment_world_update_busy": 1,
    }


def test_scan_preserves_authenticated_session_events_across_midnight(tmp_path):
    log = tmp_path / "server.log"
    log.write_text(
        "[2026-11-28 23:59:59.099] [info] New player 'Before' [abc] connected with 7 mods\n"
        "[2026-11-28 23:59:59.100] [info] New player 'Player' [bcd] connected with 7 mods\n"
        "[2026-11-29 00:00:02.000] [info] Connection ended bcd - 'Player' disconnected\n"
        "[2026-11-29 00:00:03.000] [info] Connection ended cde - 'NULL' disconnected\n"
        "[2026-11-29 00:00:05.222] [info] New player 'Player' [def] connected with 7 mods\n"
        "[2026-11-29 00:00:06.000] [info] Server shutdown requested\n"
        "[2026-11-29 00:00:06.001] [info] New player 'After' [efa] connected with 7 mods\n",
        encoding="utf-8",
    )

    events = scan(
        log,
        start_at=datetime(2026, 11, 28, 23, 59, 59, 100000),
        end_at=datetime(2026, 11, 29, 0, 0, 6),
    )["events"]

    assert {key: value["count"] for key, value in events.items()} == {
        "server_player_authenticated": 2,
        "server_player_disconnected": 1,
        "server_shutdown_requested": 1,
    }
    assert events["server_player_authenticated"]["first"] == "2026-11-28 23:59:59.100"
    assert events["server_player_authenticated"]["last"] == "2026-11-29 00:00:05.222"
