"""Short server soak test (Item 8, 4 clients for 15s with hold + churn and graceful /quit)."""
from pathlib import Path
import sys

import pytest

TESTLAB_ROOT = Path(__file__).resolve().parents[1]
if str(TESTLAB_ROOT) not in sys.path:
    sys.path.insert(0, str(TESTLAB_ROOT))

from scripts.server_soak import HEADLESS, run_soak  # noqa: E402


@pytest.mark.server
def test_server_soak_4_clients_15s(env, run_dir, report):
    if not env.server_exe:
        pytest.skip("BLOCKED: server not built")
    if not HEADLESS.exists():
        pytest.skip("BLOCKED: headless client not built")

    result = run_soak(
        clients=4,
        duration=15.0,
        interval=1.0,
        max_rss_growth_mib=64.0,
        max_threads=64,
        run_dir=run_dir / "soak-4x15s",
    )
    report.add(
        "server-soak-4x15s",
        result["status"],
        {
            "cycles_ok": result["cycles"]["ok"],
            "cycles_failed": result["cycles"]["failed"],
            "shutdown_notices_grace_500": result["hold_clients"]["shutdown_notices_grace_500"],
            "parse_errors": result["server"]["parse_errors"],
            "rss_growth_mib": result["resources"]["rss_growth_mib"],
            "threads_max": result["resources"]["threads_max"],
            "quit_exit_code": result["server"]["quit_exit_code"],
        },
        f"4 clients (2 hold + 2 churn) for 15s: {result['status']}",
    )
    assert result["status"] == "PASS", f"soak failed: {result['failures']}"
