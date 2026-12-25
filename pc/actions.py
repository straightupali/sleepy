"""What a macro button does on this PC: keys, text, open, media, system, command, or several steps in a row."""
import ctypes
import hashlib
import os
import re
import shlex
import subprocess
import sys
import threading
import time
import webbrowser

WIN = sys.platform == "win32"

# ---------- key names -> Windows virtual key codes ----------
VK = {
    "ctrl": 0xA2, "control": 0xA2, "rctrl": 0xA3, "shift": 0xA0, "rshift": 0xA1, "alt": 0xA4, "altgr": 0xA5, "win": 0x5B,
    "enter": 0x0D, "return": 0x0D, "esc": 0x1B, "escape": 0x1B, "tab": 0x09, "space": 0x20, "backspace": 0x08,
    "delete": 0x2E, "del": 0x2E, "insert": 0x2D, "ins": 0x2D, "home": 0x24, "end": 0x23, "pageup": 0x21, "pagedown": 0x22,
    "up": 0x26, "down": 0x28, "left": 0x25, "right": 0x27, "printscreen": 0x2C, "pause": 0x13, "menu": 0x5D,
    "capslock": 0x14, "numlock": 0x90, "scrolllock": 0x91,
    ";": 0xBA, "=": 0xBB, "plus": 0xBB, ",": 0xBC, "-": 0xBD, ".": 0xBE, "/": 0xBF, "`": 0xC0, "[": 0xDB, "\\": 0xDC, "]": 0xDD, "'": 0xDE,
    "num*": 0x6A, "num+": 0x6B, "num-": 0x6D, "num.": 0x6E, "num/": 0x6F,
    "playpause": 0xB3, "next": 0xB0, "prev": 0xB1, "stop": 0xB2, "volup": 0xAF, "voldown": 0xAE, "mute": 0xAD,
}
VK.update({c: ord(c.upper()) for c in "abcdefghijklmnopqrstuvwxyz0123456789"})
VK.update({f"f{i}": 0x6F + i for i in range(1, 25)})
VK.update({f"num{i}": 0x60 + i for i in range(10)})
EXTENDED = {0xA3, 0xA5, 0x5B, 0x5D, 0x2D, 0x2E, 0x24, 0x23, 0x21, 0x22, 0x26, 0x28, 0x25, 0x27, 0x2C, 0x6F, 0x90, 0xB3, 0xB0, 0xB1, 0xB2, 0xAF, 0xAE, 0xAD}

MEDIA_KEYS = {"toggle": "playpause", "next": "next", "prev": "prev", "vol+": "volup", "vol-": "voldown", "mute": "mute"}


class Problem(Exception):
    """Shown on Sleepy's screen, so keep it under 26 characters."""


def parse_keys(combo):
    """'ctrl+shift+s' or several in a row: 'ctrl+k ctrl+s' -> [[vk, ...], ...]"""
    chords = []
    for word in combo.lower().split():
        names = ["plus" if n == "+" else n for n in re.split(r"\+(?=.)", word)]      # "ctrl++" is Ctrl and the plus key
        codes = []
        for n in names:
            if n not in VK:
                raise Problem(f"Unknown key: {n}"[:26])
            codes.append(VK[n])
        chords.append(codes)
    if not chords:
        raise Problem("No key set")
    return chords


# ---------- SendInput ----------
if WIN:
    from ctypes import wintypes

    class _Key(ctypes.Structure):
        _fields_ = [("vk", wintypes.WORD), ("scan", wintypes.WORD), ("flags", wintypes.DWORD), ("time", wintypes.DWORD), ("extra", ctypes.c_size_t)]

    class _Mouse(ctypes.Structure):                      # not used, but it sets the size of the union
        _fields_ = [("dx", wintypes.LONG), ("dy", wintypes.LONG), ("data", wintypes.DWORD), ("flags", wintypes.DWORD), ("time", wintypes.DWORD), ("extra", ctypes.c_size_t)]

    class _Union(ctypes.Union):
        _fields_ = [("key", _Key), ("mouse", _Mouse)]

    class _Input(ctypes.Structure):
        _fields_ = [("type", wintypes.DWORD), ("u", _Union)]

    _user32 = ctypes.WinDLL("user32", use_last_error=True)
    _user32.SendInput.argtypes = (wintypes.UINT, ctypes.POINTER(_Input), ctypes.c_int)
    _user32.SendInput.restype = wintypes.UINT

    def _event(vk=0, scan=0, up=False, char=False):
        flags = (2 if up else 0) | (4 if char else 0) | (1 if vk in EXTENDED else 0)
        if vk:
            scan = _user32.MapVirtualKeyW(vk, 0)         # games read the scan code
        return _Input(1, _Union(key=_Key(vk, scan, flags, 0, 0)))

    def _send(events):
        arr = (_Input * len(events))(*events)
        if _user32.SendInput(len(events), arr, ctypes.sizeof(_Input)) != len(events):
            raise Problem("Windows blocked the keys")
else:
    def _event(*_, **__):
        raise Problem("Keys need Windows")

    def _send(_):
        raise Problem("Keys need Windows")


def press(combo):
    for codes in parse_keys(combo):
        try:
            _send([_event(vk) for vk in codes])
            time.sleep(0.04)                             # some programs (OBS, games) look at the keyboard only every 25 ms
        finally:
            _send([_event(vk, up=True) for vk in reversed(codes)])      # never leave Ctrl or Win stuck
        time.sleep(0.02)


def type_text(text):
    for ch in text:
        if ch in "\n\t":
            press("enter" if ch == "\n" else "tab")
            continue
        raw = ch.encode("utf-16-le")
        units = [raw[i] | raw[i + 1] << 8 for i in range(0, len(raw), 2)]
        _send([_event(scan=u, char=True, up=up) for u in units for up in (False, True)])
        time.sleep(0.004)


# ---------- programs, files, links ----------
def open_target(target):
    """A link, a file or folder, or a program with arguments."""
    target = os.path.expandvars(target.strip())
    if not WIN:
        if "://" in target:
            webbrowser.open(target)
        else:
            subprocess.Popen(["xdg-open", target])
        return
    ole32 = ctypes.windll.ole32
    ole32.CoInitializeEx(None, 2)                        # the shell wants this on the calling thread
    try:
        try:
            os.startfile(target.strip('"'))
        except OSError:
            parts = [p.strip('"') for p in shlex.split(target, posix=False)]
            if len(parts) < 2:
                raise
            os.startfile(parts[0], "open", subprocess.list2cmdline(parts[1:]))
    except OSError:
        raise Problem("Could not open it") from None
    finally:
        ole32.CoUninitialize()


def run_command(cmd):
    p = subprocess.Popen(cmd, shell=True, cwd=os.path.expanduser("~"), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                         creationflags=subprocess.CREATE_NO_WINDOW if WIN else 0)
    try:
        if p.wait(1):
            raise Problem(f"Failed (code {p.returncode})")
    except subprocess.TimeoutExpired:
        pass                                             # still running is fine


def system(what, volume):
    if what == "mic":
        volume.toggle_mic()
        return
    if not WIN:
        raise Problem("Needs Windows")
    if what == "lock":
        _user32.LockWorkStation()
    elif what == "screenoff":
        _user32.PostMessageW(0xFFFF, 0x0112, 0xF170, 2)      # everyone: turn the monitor off
    elif what == "sleep":
        ctypes.windll.powrprof.SetSuspendState(0, 0, 0)
    else:
        raise Problem("Unknown action")


# ---------- running a button ----------
# Buttons Sleepy ships with. They never need a question.
SHIPPED = {("key", k) for k in ("ctrl+c", "ctrl+v", "ctrl+z", "win+shift+s", "win+e", "win+d", "ctrl+shift+esc")} | {
    ("open", u) for u in ("spotify:", "https://youtube.com", "https://claude.ai")}


def fingerprint(kind, value):
    return hashlib.sha256(f"{kind}\t{value}".encode()).hexdigest()[:24]


class Runner:
    """Runs buttons one after another. Anything that could start a program or type is confirmed once on this PC,
    because the buttons come over the network: someone who gets Sleepy's PIN must not get this PC with it."""

    def __init__(self, config, volume, ask):
        self.config, self.volume, self.ask = config, volume, ask
        self.lock = threading.Lock()
        self.asked = False                               # the last button needed a question

    def allowed(self, kind, value, label):
        if kind in ("media", "sys") or (kind, value) in SHIPPED or not self.config["ask"]:
            return True
        mark = fingerprint(kind, value)
        if mark in self.config["allowed"]:
            return True
        self.asked = True
        if not self.ask(kind, value, label):
            return False
        self.config.save(allowed=self.config["allowed"] + [mark])
        time.sleep(0.4)                                  # let the window you were in get the focus back
        return True

    def step(self, kind, value):
        if kind == "key":
            press(value)
        elif kind == "text":
            type_text(value)
        elif kind == "open":
            open_target(value)
        elif kind == "cmd":
            run_command(value)
        elif kind == "sys":
            system(value, self.volume)
        elif kind == "media":
            if value not in MEDIA_KEYS:
                raise Problem("Unknown action")
            press(MEDIA_KEYS[value])
        else:
            raise Problem("Unknown button type")

    def steps(self, text):
        """'key ctrl+c', 'wait 300', 'open https://...' ... one per line"""
        out, total = [], 0
        for line in text.split("\n"):
            kind, _, value = line.strip().partition(" ")
            if not kind:
                continue
            kind = kind.lower()
            if kind == "wait":
                ms = int(value) if value.strip().isdigit() else 0
                total += ms
                value = ms
            elif kind not in ("key", "text", "open", "cmd", "sys", "media"):
                raise Problem(f"Unknown step: {kind}"[:26])
            out.append((kind, value))
        if total > 30000:
            raise Problem("Waits over 30 seconds")
        return out

    def run(self, kind, value, label):
        """-> (ok, short message)"""
        try:
            with self.lock:
                self.asked = False
                if not self.allowed(kind, value, label):
                    return False, "Not allowed on the PC"
                if kind != "multi":
                    self.step(kind, value)
                    return True, ""
                for k, v in self.steps(value):
                    if k == "wait":
                        time.sleep(v / 1000)
                    else:
                        self.step(k, v)
                return True, ""
        except Problem as e:
            return False, str(e)
        except Exception as e:                           # a broken button must not stop the app
            return False, f"{type(e).__name__}"[:26]
