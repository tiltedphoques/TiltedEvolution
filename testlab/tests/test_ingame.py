"""In-game scenarios. Skipped (BLOCKED) unless EVB_INGAME=1 on an owner-supervised desktop.

They drive the real game with real input, so they are never run unattended by default:
launching Skyrim takes over keyboard/mouse and writes to the user's Documents\\My Games.
"""
import pytest


@pytest.mark.ingame
def test_client_launches_and_loads_ui(env):
    pytest.skip("NOT_RUN: scenario not implemented yet; see testlab/README.md 'In-game roadmap'")


@pytest.mark.twoclient
def test_two_clients_connect_party_and_move(env):
    pytest.skip("NOT_RUN: scenario not implemented yet (EVB-004 gate)")
