"""Settings of the PC app: one JSON file in %APPDATA%\\Sleepy (on Linux ~/.config/Sleepy)."""
import json
import os
import threading
from pathlib import Path

DIR = Path(os.environ.get("APPDATA") or Path.home() / ".config") / "Sleepy"
FILE = DIR / "config.json"

DEFAULTS = {
    "host": "sleepy.local",      # or Sleepy's IP address
    "last_ip": "",               # where it was last time, in case the name does not resolve
    "pin": "",                   # the phone PIN: Settings > MORE on Sleepy
    "ask": True,                 # ask on this PC before a button runs something for the first time
    "allowed": [],               # buttons you said yes to
    "lhm_url": "http://localhost:8085/data.json",    # LibreHardwareMonitor's web server (CPU temperature)
    "ping_host": "1.1.1.1",
}


def write_json(path, data):
    """Write to a second file first, so a crash never leaves half a file."""
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding="utf-8")
    os.replace(tmp, path)


def read_json(path):
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}


class Config(dict):
    def __init__(self, file=FILE):
        super().__init__(DEFAULTS, allowed=[])
        self.file, self.lock = file, threading.Lock()
        self.update(read_json(file))

    def save(self, **changes):
        with self.lock:                                  # the tray and the button threads save too
            self.update(changes)
            write_json(self.file, self)
