import importlib.util
from pathlib import Path

spec = importlib.util.spec_from_file_location(
    "saves_guard", Path(__file__).resolve().parents[1] / "scripts" / "saves_guard.py"
)
guard = importlib.util.module_from_spec(spec)
spec.loader.exec_module(guard)


def test_backup_validation_reports_same_size_changes_missing_and_new_files(tmp_path):
    live = tmp_path / "live"
    saves = live / "Saves"
    saves.mkdir(parents=True)
    original = saves / "alpha.ess"
    original.write_bytes(b"old")
    ini = live / "Skyrim.ini"
    ini.write_text("before", encoding="utf-8")

    copied = guard.backup(tmp_path / "backup", live)
    assert guard.verify(copied, False, live) == 0

    original.write_bytes(b"new")
    assert guard.verify(copied, False, live) == 1
    original.write_bytes(b"old")
    ini.write_text("change", encoding="utf-8")
    assert guard.verify(copied, False, live) == 1
    ini.write_text("before", encoding="utf-8")

    original.unlink()
    assert guard.verify(copied, False, live) == 1
    assert not original.exists()
    assert guard.verify(copied, True, live) == 0
    assert original.read_bytes() == b"old"

    (saves / "beta.ess").write_bytes(b"extra")
    assert guard.verify(copied, False, live) == 1
