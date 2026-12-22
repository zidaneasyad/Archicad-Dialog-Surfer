"""Looks at Archicad's dialogs from outside its process (Windows): which are open, press a button, cancel a stuck one.

Independent of Dialog Surfer on purpose: it is the second witness in the live tests and the way out when the add-on fails.
Only posts to dialogs of the Archicad behind the given port. It cannot read controls that Archicad draws itself.
"""
from __future__ import annotations

import ctypes
import subprocess
import time
from ctypes import wintypes as W

WM_CLOSE, WM_GETTEXT, WM_SETTEXT, WM_COMMAND, GWL_STYLE, GW_OWNER, IDCANCEL = 0x10, 0x0D, 0x0C, 0x111, -16, 4, 2
DIALOG_CLASSES = ("DGModalDlgClass", "#32770")

_u = ctypes.WinDLL("user32", use_last_error=True)
_PROC = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
_u.EnumWindows.argtypes = [_PROC, W.LPARAM]
_u.EnumChildWindows.argtypes = [W.HWND, _PROC, W.LPARAM]
_u.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
_u.GetClassNameW.argtypes = [W.HWND, W.LPWSTR, ctypes.c_int]
_u.GetWindow.argtypes, _u.GetWindow.restype = [W.HWND, W.UINT], W.HWND
_u.GetParent.argtypes, _u.GetParent.restype = [W.HWND], W.HWND
_u.GetDlgCtrlID.argtypes = [W.HWND]
_u.IsWindow.argtypes = _u.IsWindowVisible.argtypes = _u.IsWindowEnabled.argtypes = [W.HWND]
_u.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
_u.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, ctypes.POINTER(ctypes.c_size_t)]


def pid_of_port(port: int) -> int:
    out = subprocess.run(["netstat", "-ano", "-p", "TCP"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 5 and p[1].endswith(f":{port}") and p[2].endswith(":0"):
            return int(p[-1])
    raise RuntimeError(f"nothing listens on port {port}")


def _class(h: int) -> str:
    b = ctypes.create_unicode_buffer(256)
    _u.GetClassNameW(h, b, 256)
    return b.value


def _text(h: int) -> str:
    b, got = ctypes.create_unicode_buffer(1024), ctypes.c_size_t()
    _u.SendMessageTimeoutW(h, WM_GETTEXT, 1024, ctypes.addressof(b), 2, 500, ctypes.byref(got))
    return b.value


def dialogs(pid: int) -> list[dict]:
    """The open dialogs, front to back: {"hwnd", "title", "class", "enabled"}. The enabled one is the one waiting."""
    found = []

    def each(h, _):
        p = W.DWORD()
        _u.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and _u.IsWindowVisible(h) and _class(h) in DIALOG_CLASSES:
            found.append({"hwnd": int(h), "title": _text(h), "class": _class(h), "enabled": bool(_u.IsWindowEnabled(h))})
        return True
    _u.EnumWindows(_PROC(each), 0)
    return found


def controls(hwnd: int) -> list[dict]:
    kids: list[int] = []
    _u.EnumChildWindows(hwnd, _PROC(lambda h, _: kids.append(int(h)) or True), 0)
    return [{"hwnd": h, "class": _class(h), "id": _u.GetDlgCtrlID(h), "text": _text(h), "visible": bool(_u.IsWindowVisible(h)),
             "enabled": bool(_u.IsWindowEnabled(h))} for h in kids]


def press(hwnd: int, text: str | None = None, control_id: int | None = None) -> bool:
    """Presses the one enabled button with this text or id (also inside tab pages). False when it is not there exactly once."""
    hits = [c for c in controls(hwnd) if c["class"] == "Button" and c["visible"] and c["enabled"]
            and (c["id"] == control_id if control_id is not None else c["text"].replace("&", "") == text)]
    if control_id is not None:
        hits = [c for c in hits if _u.GetParent(c["hwnd"]) == hwnd]
    if len(hits) != 1:
        return False
    b = hits[0]
    return bool(_u.PostMessageW(_u.GetParent(b["hwnd"]), WM_COMMAND, b["id"] & 0xFFFF, b["hwnd"]))


def set_first_edit(hwnd: int, text: str) -> bool:
    edits = [c for c in controls(hwnd) if c["class"] == "Edit" and c["visible"] and c["enabled"]]
    if not edits:
        return False
    b, got = ctypes.create_unicode_buffer(text), ctypes.c_size_t()
    _u.SendMessageTimeoutW(edits[0]["hwnd"], WM_SETTEXT, 0, ctypes.addressof(b), 2, 500, ctypes.byref(got))
    return _text(edits[0]["hwnd"]) == text


def wait(pid: int, test, timeout: float = 8) -> list[dict] | None:
    """The open dialogs as soon as test(dialogs) is true, or None."""
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        now = dialogs(pid)
        if test(now):
            return now
        time.sleep(0.05)
    return None


def cancel(dialog: dict) -> None:
    """Cancel, else the window's close box. OK only on a warning whose single button it is: that one ignores the close box."""
    if press(dialog["hwnd"], control_id=IDCANCEL):
        return
    buttons = [c for c in controls(dialog["hwnd"]) if c["class"] == "Button" and c["visible"] and c["enabled"]]
    if dialog["class"] == "#32770" and len(buttons) == 1 and press(dialog["hwnd"], control_id=buttons[0]["id"]):
        return
    _u.PostMessageW(dialog["hwnd"], WM_CLOSE, 0, 0)


def windows(pid: int, cls: str) -> list[dict]:
    """The visible top-level windows of this class: "DGFrameWindow" = Archicad itself, "DGTopPaletteClass" = floating palettes.
    Never close a palette with WM_CLOSE: opening it again then crashed Archicad (Property Objects, 2026-12-22)."""
    found = []

    def each(h, _):
        owner = W.DWORD()
        _u.GetWindowThreadProcessId(h, ctypes.byref(owner))
        if owner.value == pid and _u.IsWindowVisible(h) and _class(h) == cls:
            found.append({"hwnd": int(h), "title": _text(h)})
        return True
    _u.EnumWindows(_PROC(each), 0)
    return found


def escape(pid: int) -> None:
    """Esc to Archicad: ends a command that waits for a click in the model ("ongoing user input" blocks the JSON interface)."""
    for w in windows(pid, "DGFrameWindow"):
        _u.PostMessageW(w["hwnd"], 0x100, 0x1B, 0x00010001)
        _u.PostMessageW(w["hwnd"], 0x101, 0x1B, 0xC0010001)


def popups(pid: int) -> list[int]:
    """The small lists a picker button opens (reference line, anchor level). While one is open its dialog does not react."""
    found = []

    def each(h, _):
        owner = W.DWORD()
        _u.GetWindowThreadProcessId(h, ctypes.byref(owner))
        if owner.value == pid and _u.IsWindowVisible(h) and _class(h) in ("UC257", "UC263PALETTE"):
            found.append(int(h))
        return True
    _u.EnumWindows(_PROC(each), 0)
    return found


def close_popups(pid: int) -> list[str]:
    done = []
    for h in popups(pid):
        for c in [c for c in controls(h) if c["class"] == "ListBox"][:1]:
            for message in (0x100, 0x101):                    # Escape, down and up
                _u.PostMessageW(c["hwnd"], message, 0x1B, 1)
            done.append("pop-up")
            time.sleep(0.3)
    return done


def rescue(pid: int, tries: int = 8) -> list[str]:
    """Cancels every open dialog, the waiting one first. Returns the titles it cancelled; look at dialogs() for what is left."""
    done = close_popups(pid)
    for _ in range(tries):
        waiting = [d for d in dialogs(pid) if d["enabled"]]
        if not waiting:
            break
        d = waiting[0]
        done.append(d["title"])
        cancel(d)
        wait(pid, lambda now: all(x["hwnd"] != d["hwnd"] for x in now), 3)
    return done
