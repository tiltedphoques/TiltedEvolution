"""Helper: type a command + Enter into a test server console. Usage: console_quit.py <pid> [command]."""
import ctypes
import ctypes.wintypes as w
import sys


class KEY(ctypes.Structure):
    _fields_ = [("bKeyDown", w.BOOL), ("wRepeatCount", w.WORD), ("wVirtualKeyCode", w.WORD),
                ("wVirtualScanCode", w.WORD), ("uChar", w.WCHAR), ("dwControlKeyState", w.DWORD)]


class REC(ctypes.Structure):
    _fields_ = [("EventType", w.WORD), ("pad", w.WORD), ("Event", KEY)]


def main(pid: int, command: str = "/quit") -> int:
    k = ctypes.windll.kernel32
    k.FreeConsole()
    if not k.AttachConsole(pid):
        print("attach failed", ctypes.GetLastError())
        return 2
    h = k.CreateFileW("CONIN$", 0xC0000000, 3, None, 3, 0, None)
    recs = []
    for ch in command + "\r":
        for down in (True, False):
            r = REC()
            r.EventType = 1  # KEY_EVENT
            r.Event = KEY(down, 1, 0, 0, ch, 0)
            recs.append(r)
    arr = (REC * len(recs))(*recs)
    n = w.DWORD()
    ok = k.WriteConsoleInputW(h, arr, len(recs), ctypes.byref(n))
    k.FreeConsole()
    print("written", bool(ok), n.value)
    return 0 if ok else 3


if __name__ == "__main__":
    sys.exit(main(int(sys.argv[1]), *sys.argv[2:]))
