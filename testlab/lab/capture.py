"""Screenshots (dxcam) and video (ffmpeg gdigrab). Both need an interactive desktop."""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path


def screenshot(path: Path) -> Path:
    import cv2
    import dxcam

    cam = dxcam.create(output_color="BGR")
    try:
        frame = cam.grab()
        if frame is None:  # dxcam returns None when the screen has not changed
            cam.start(target_fps=5)
            frame = cam.get_latest_frame()
            cam.stop()
        if frame is None:
            raise RuntimeError("dxcam returned no frame")
        path.parent.mkdir(parents=True, exist_ok=True)
        if not cv2.imwrite(str(path), frame):
            raise RuntimeError(f"imwrite failed: {path}")
        return path
    finally:
        del cam


class VideoRecorder:
    def __init__(self, path: Path, fps: int = 20):
        self.path, self.fps = path, fps
        self.proc: subprocess.Popen | None = None

    def __enter__(self):
        exe = shutil.which("ffmpeg")
        if not exe:
            raise RuntimeError("ffmpeg not found")
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.proc = subprocess.Popen(
            [exe, "-y", "-loglevel", "error", "-f", "gdigrab", "-framerate", str(self.fps), "-i", "desktop",
             "-c:v", "libx264", "-preset", "ultrafast", "-pix_fmt", "yuv420p", str(self.path)],
            stdin=subprocess.PIPE,
        )
        return self

    def __exit__(self, *exc):
        try:
            self.proc.stdin.write(b"q")
            self.proc.stdin.flush()
            self.proc.wait(15)
        except Exception:
            self.proc.kill()
