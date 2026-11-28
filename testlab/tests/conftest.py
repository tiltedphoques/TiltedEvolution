import os
import sys
import time
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from lab.discover import discover  # noqa: E402
from lab.report import Report  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


@pytest.fixture(scope="session")
def env():
    return discover()


@pytest.fixture(scope="session")
def report():
    r = Report(ROOT / "reports", "session")
    yield r
    r.write()


@pytest.fixture
def run_dir(tmp_path_factory):
    return ROOT / "runs" / time.strftime("%Y%m%d-%H%M%S")


def pytest_collection_modifyitems(config, items):
    ingame = os.environ.get("EVB_INGAME") == "1"
    two = ingame and os.environ.get("EVB_TWO_CLIENTS") == "1"
    for it in items:
        if "twoclient" in it.keywords and not two:
            it.add_marker(pytest.mark.skip(reason="BLOCKED: needs EVB_INGAME=1 EVB_TWO_CLIENTS=1 and an owner-supervised desktop"))
        elif "ingame" in it.keywords and not ingame:
            it.add_marker(pytest.mark.skip(reason="BLOCKED: needs EVB_INGAME=1 and an interactive desktop"))
