#!/usr/bin/env python3
"""Claude usage for Sleepy, from Claude Code's status line.

Claude Code hands its status line command a JSON with your plan's limits (rate_limits: the 5-hour and 7-day windows,
for Pro, Max and Ultra). This script is that command: it saves the two numbers for the PC app and prints a short line.
No password or key is read. https://code.claude.com/docs/en/statusline

The tray menu switches it on and off. By hand:

  python pc/claude_usage.py install     add it to ~/.claude/settings.json (keeps a copy of the old file)
  python pc/claude_usage.py remove      take it out again
"""
import json
import shutil
import sys
import time
from pathlib import Path

import config

FILE = config.DIR / "claude.json"
SETTINGS = Path.home() / ".claude" / "settings.json"
WINDOWS = {"cl5": "five_hour", "cl7": "seven_day"}


def save(session):
    """Keep each window until a newer number comes: Claude Code sends them only after its first answer."""
    limits = session.get("rate_limits") or {}
    data = config.read_json(FILE)
    for name in WINDOWS.values():
        w = limits.get(name) or {}
        if isinstance(w.get("used_percentage"), (int, float)):
            data[name] = {"used": w["used_percentage"], "resets": w.get("resets_at") or 0}
    if limits:
        config.write_json(FILE, data)
    return data


def read(now=None):
    """-> {"cl5": (percent, "resets 14:30"), "cl7": (percent, "resets Mon")}"""
    now, out = now or time.time(), {}
    data = config.read_json(FILE)
    for key, name in WINDOWS.items():
        w = data.get(name)
        if not w:
            continue
        if w["resets"] and w["resets"] <= now:
            out[key] = (0, "")                            # the window is over and nothing newer was reported
            continue
        t = time.localtime(w["resets"])
        out[key] = (w["used"], "" if not w["resets"] else "resets " + time.strftime("%H:%M" if key == "cl5" else "%a", t))
    return out


def status_line():
    try:
        session = json.load(sys.stdin)
    except ValueError:
        return
    data, parts = save(session), []
    model = (session.get("model") or {}).get("display_name")
    if model:
        parts.append(model)
    context = (session.get("context_window") or {}).get("used_percentage")
    if context is not None:
        parts.append(f"context {context:.0f}%")
    for label, name in (("5h", "five_hour"), ("week", "seven_day")):
        if name in data and (not data[name]["resets"] or data[name]["resets"] > time.time()):
            parts.append(f"{label} {data[name]['used']:.0f}%")
    print(" | ".join(parts))


class Refused(Exception):
    pass


def command():
    # A bare program name works in cmd, PowerShell and Git Bash alike; a quoted path in front doesn't.
    # Forward slashes: Git Bash eats backslashes. WindowsApps holds a "python" that only opens the Microsoft Store.
    names = ("python", "py") if sys.platform == "win32" else ("python3", "python")
    found = [n for n in names if "WindowsApps" not in (shutil.which(n) or "WindowsApps")]
    return f'{(found or names)[0]} "{Path(__file__).resolve().as_posix()}"'


def installed():
    return "claude_usage.py" in str((config.read_json(SETTINGS).get("statusLine") or {}).get("command"))


def install():
    settings = config.read_json(SETTINGS)
    if SETTINGS.exists() and not settings:
        raise Refused(f"Could not read {SETTINGS}. Nothing changed.")
    old = settings.get("statusLine")
    if old and "claude_usage.py" not in str(old.get("command")):
        raise Refused("You already have a status line in Claude Code, so nothing was changed.\n"
                      f"To use both, let your script also send its input to:\n  {command()}")
    if SETTINGS.exists():
        SETTINGS.with_suffix(".json.before-sleepy").write_bytes(SETTINGS.read_bytes())
    settings["statusLine"] = {"type": "command", "command": command()}
    config.write_json(SETTINGS, settings)
    return "Done. Claude usage reaches Sleepy after your next message in Claude Code."


def remove():
    if not installed():
        return "It was not there."
    settings = config.read_json(SETTINGS)
    del settings["statusLine"]
    config.write_json(SETTINGS, settings)
    return "Claude usage is off."


if __name__ == "__main__":
    todo = {"install": install, "remove": remove}.get(sys.argv[1] if len(sys.argv) > 1 else "")
    try:
        print(todo()) if todo else status_line()
    except Refused as e:
        sys.exit(str(e))
