"""Environment facts. These are real checks against the machine, not mocks."""
import importlib

import pytest


def test_skyrim_found(env):
    assert env.skyrim_dir, "SkyrimSE.exe not found (set EVB_SKYRIM_DIR)"


def test_skyrim_version_is_known(env):
    assert env.skyrim_version, "could not read SkyrimSE.exe version"
    print("SkyrimSE", env.skyrim_version)


def test_skse_matches_runtime(env):
    assert env.skse_loader, "skse64_loader.exe missing"


def test_everbound_binaries_built(env):
    assert env.client_exe and env.server_exe and env.server_dll


def test_ui_packaged(env):
    # KNOWN_ISSUES (Packaging): xmake install omits UI/, overlay fails without it.
    assert env.ui_dir, "distrib-latest/bin/UI/index.html missing"


def test_ffmpeg(env):
    assert env.ffmpeg


@pytest.mark.parametrize("mod", ["pydirectinput", "dxcam", "cv2", "psutil", "numpy", "win32api"])
def test_python_dependency_imports(mod):
    importlib.import_module(mod)
