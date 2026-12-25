#!/usr/bin/env python3
"""Sleepy on your PC: runs the macro buttons and sends what is playing and the PC's numbers to Sleepy, over WiFi.

  python sleepy_pc.py            start (asks for the PIN the first time), then lives in the tray
  python sleepy_pc.py --host 192.168.1.50 --pin 123456

It connects to Sleepy; nothing on this PC can be reached from the network. The protocol is described at the top of pc_link.h.
"""
import argparse
import asyncio
import logging
import logging.handlers
import os
import socket
import sys
import time
import zlib

sys.coinit_flags = 0                 # COM threads: volume (comtypes) and media (winrt) have to agree; read by comtypes on import

import actions
import art
import claude_usage
import config
import media
import stats
import windy

PORT = 7420
VERSION = 1
WIN = sys.platform == "win32"
log = logging.getLogger("sleepy")


class Refused(Exception):
    """Sleepy said no: "pin" or "locked" """


def line(*fields):
    return ("\t".join(str(f).replace("\t", " ").replace("\n", " ") for f in fields) + "\n").encode()


async def poke_or(event, seconds):
    """Wait until something happened, but not longer than this"""
    try:
        await asyncio.wait_for(event.wait(), seconds)
    except (asyncio.TimeoutError, TimeoutError):
        pass
    event.clear()


class App:
    def __init__(self, cfg, ui):
        self.cfg, self.ui = cfg, ui
        self.player, self.volume = media.Player(), media.Volume()
        self.runner = actions.Runner(cfg, self.volume, ui.confirm)
        self.stats = stats.Stats(cfg)
        self.windy = windy.Windy()
        self.page, self.keys = "", set()             # what is on Sleepy's screen
        self.new_pin = asyncio.Event()
        self.replaced = False

    # ---------- connection ----------
    async def run(self):
        await self.windy.listen()
        pause = 2
        while True:
            if not self.cfg["pin"]:
                await self.ask_pin("The 6 digits on Sleepy: Settings > MORE")
            try:
                await self.session()
            except Refused as e:
                if str(e) == "pin":
                    self.ui.status("Wrong PIN")
                    self.cfg.save(pin="")
                    continue
                if str(e) == "other":                # stay off until asked, or two PCs would take turns forever
                    self.ui.status("Another PC is linked now")
                    self.replaced = True
                    await self.new_pin.wait()
                    self.new_pin.clear()
                    self.replaced = False
                    continue
                self.ui.status("Too many wrong PINs, waiting")
                pause = 30
            except (OSError, asyncio.TimeoutError, TimeoutError, EOFError) as e:
                log.info("not connected: %s", e or type(e).__name__)
                self.ui.status("Looking for Sleepy")
            except Exception:                        # anything else: keep trying, or the app would be gone without a word
                log.exception("the link broke")
                self.ui.status("Looking for Sleepy")
            else:
                pause = 2
            await asyncio.sleep(pause)
            pause = min(pause * 1.5, 15)

    async def ask_pin(self, hint):
        pin = await asyncio.to_thread(self.ui.ask_pin, hint)
        if pin:
            self.cfg.save(pin=pin)
            return
        self.ui.status("No PIN. Use the tray menu")      # they closed the window: wait for the menu
        await self.new_pin.wait()
        self.new_pin.clear()

    async def connect(self):
        """By name; if the name does not resolve, where Sleepy was last time"""
        error = None
        for host in dict.fromkeys(h for h in (self.cfg["host"], self.cfg["last_ip"]) if h):
            try:
                return await asyncio.wait_for(asyncio.open_connection(host, PORT, family=socket.AF_INET), 6)
            except (OSError, asyncio.TimeoutError, TimeoutError) as e:
                error = e
        raise error or OSError("no address")

    async def session(self):
        reader, writer = await self.connect()
        try:
            writer.write(line("HI", self.cfg["pin"], socket.gethostname(), VERSION))
            answer = (await asyncio.wait_for(reader.readline(), 6)).decode("utf-8", "replace").strip().split("\t")
            if answer[0] == "NO":
                raise Refused(answer[-1])
            if answer[0] != "OK":
                raise EOFError("no answer")
            ip = writer.get_extra_info("peername")[0]
            if ip != self.cfg["last_ip"]:
                self.cfg.save(last_ip=ip)
            log.info("connected to Sleepy at %s", ip)
            self.ui.status("Connected")
            self.writer, self.page, self.keys = writer, "", set()
            self.look, self.measure, self.mutes, self.buttons = asyncio.Event(), asyncio.Event(), asyncio.Event(), asyncio.Queue(20)
            jobs = [asyncio.ensure_future(j) for j in (self.listen(reader), self.keep_alive(), self.press_loop(), self.mute_loop(),
                                                       self.media_loop(), self.stats_loop(), self.windy_loop())]
            try:
                done, _ = await asyncio.wait(jobs, return_when=asyncio.FIRST_COMPLETED)
                for j in done:
                    j.result()                       # raises what ended the session
            finally:
                for j in jobs:
                    j.cancel()
                await asyncio.gather(*jobs, return_exceptions=True)
        finally:
            writer.close()

    async def send(self, data):
        self.writer.write(data)
        await asyncio.wait_for(self.writer.drain(), 10)

    async def keep_alive(self):
        while True:
            await asyncio.sleep(5)
            await self.send(b".\n")

    async def listen(self, reader):
        while True:
            raw = await asyncio.wait_for(reader.readline(), 16)      # Sleepy says something every 5 s
            if not raw:
                raise EOFError("Sleepy closed the connection")
            f = raw.decode("utf-8", "replace").rstrip("\n").split("\t")
            if f[0] == "NO":
                raise Refused(f[-1])
            if f[0] == "RU" and len(f) == 5:
                if self.buttons.full():
                    await self.send(line("RE", f[1], 0, "The PC is busy"))
                else:
                    self.buttons.put_nowait((f[1], f[2], f[3].replace("\x1f", "\n"), f[4]))
            elif f[0] == "MC" and len(f) == 3:
                await self.media_command(f[1], int(f[2]))
            elif f[0] == "WA" and len(f) == 3:
                self.page, self.keys = f[1], set(filter(None, f[2].split(",")))
                self.look.set()
                self.measure.set()
                self.mutes.set()

    # ---------- buttons ----------
    async def press_loop(self):
        while True:
            number, kind, value, label = await self.buttons.get()
            ok, message = await asyncio.to_thread(self.runner.run, kind, value, label)
            log.info("button %s (%s): %s", label or "-", kind, "ok" if ok else message)
            await self.send(line("RE", number, int(ok), message))
            while self.runner.asked and not self.buttons.empty():    # taps that piled up behind the question
                await self.send(line("RE", self.buttons.get_nowait()[0], 0, "Tap again"))
            if kind == "media":
                self.look.set()
            self.mutes.set()

    async def media_command(self, what, value):
        done = False
        if what in ("toggle", "next", "prev", "seek"):
            try:
                done = await asyncio.wait_for(self.player.command(what, value), 3)
            except Exception as e:
                log.info("media %s: %s", what, e)
        if not done and what in actions.MEDIA_KEYS:  # volume, or a player that only knows the media keys
            await asyncio.to_thread(self.runner.run, "media", what, "")
        self.look.set()

    async def mute_loop(self):
        """Is the microphone or the sound muted, also by something else? Those buttons are red then."""
        shown = (False, False)
        while True:
            if self.page == "deck":
                now = await asyncio.to_thread(self.volume.muted)
                if now != shown:
                    await self.send(line("MU", *map(int, now)))
                    shown = now
            await poke_or(self.mutes, 1 if self.page == "deck" else 3600)

    # ---------- Windy ----------
    async def windy_loop(self):
        """Her orb, what you said and what she answers"""
        state, heard, answer = 0, "", None
        while True:
            new_state, new_heard, new_answer = self.windy.view()
            if new_state and not state:                  # Sleepy forgets the last conversation when she comes up
                heard, answer = "", None
            if new_state != state and (new_state == 0 or state == 0):
                await self.send(line("WY", new_state))
            if new_state:
                if new_heard != heard:
                    w, h, data, rtl = art.text_mask(new_heard, 14, 20, False, windy.WIDTH) if new_heard else (0, 0, b"", 0)
                    await self.send(line("IM", 3, w, h, len(data), int(rtl)) + data)
                if new_answer is not answer:
                    w, h, data, _ = new_answer or (0, 0, b"", 0)
                    await self.send(line("IM", 4, w, h, len(data), 0) + data)
                if new_state != state and state:
                    await self.send(line("WY", new_state))
                heard, answer = new_heard, new_answer
            state = new_state
            await poke_or(self.windy.changed, self.windy.wait())
            self.windy.tick()

    # ---------- now playing ----------
    async def media_loop(self):
        track, song, shown, sent_at = 0, None, None, 0.0
        cover_sum, cover_until, names_sent = None, 0.0, 0
        color, vol, mute, gone = 0, -1, False, 0.0
        while True:
            visible = self.page == "media"
            try:
                now = await asyncio.wait_for(self.player.read(), 4)
            except Exception as e:
                log.info("media: %s", e or type(e).__name__)
                now = None
            if visible:
                vol, mute = await asyncio.to_thread(self.volume.read)
            t = time.monotonic()

            if now:
                gone = 0.0
                key = (now["app_id"], now["title"], now["artist"], now["album"])
                if key != song:                      # a new song
                    song, color, cover_sum = key, 0, None
                    track = track % 30000 + 1
                    cover_until = t + 5              # players change the cover a moment after the title
                state = (track, now["state"], round(now["len"]), vol, mute, color)
                expected = shown and shown[1] + (t - sent_at if now["state"] == 1 and now["pos"] >= 0 else 0)
                if not shown or shown[0] != state or abs(now["pos"] - expected) > 1.5 or t - sent_at > 20:
                    await self.send(line("MD", now["state"], int(now["pos"]), round(now["len"]), vol, int(mute), color, track, now["app"], now["title"][:80], now["artist"][:60]))
                    shown, sent_at = (state, now["pos"]), t
                if visible:
                    if names_sent != track:
                        for slot, text, size, height, bold in ((0, now["title"], 19, 26, True), (1, now["artist"], 14, 20, False)):
                            w, h, data, rtl = await asyncio.to_thread(art.text_mask, text, size, height, bold)
                            await self.send(line("IM", slot, w, h, len(data), int(rtl)) + data)
                        names_sent = track
                    if t < cover_until or cover_sum is None:
                        color, cover_sum = await self.send_cover(now["app_id"], color, cover_sum, t > cover_until - 3.5)
            elif shown and shown[0] and not gone:        # browsers have nothing for a moment between two videos
                gone = t
            elif (shown is None or shown[0] is not None) and t - gone > 2:
                await self.send(line("MD", 0, 0, 0, vol, int(mute), 0, 0, "", "", ""))
                shown, song = (None, 0), None
            await poke_or(self.look, 0.5 if visible else 1)      # music that starts opens the page, so look often

    async def send_cover(self, app_id, color, old_sum, late):
        """Sends the cover if it changed. Returns its accent colour and checksum."""
        try:
            data = await asyncio.wait_for(self.player.thumbnail(), 4)
        except Exception as e:
            log.info("cover: %s", e or type(e).__name__)
            data = None
        new_sum = zlib.crc32(data) if data else 0
        if new_sum == old_sum or (not data and not late):    # nothing new, or it may still come
            return color, old_sum
        im = await asyncio.to_thread(art.load_cover, data, app_id) if data else None
        if not im:
            await self.send(line("IM", 2, 0, 0, 0, 0))
            return 0, new_sum
        raw, color = await asyncio.to_thread(lambda: (art.to_565(im), art.accent(im)))
        await self.send(line("IM", 2, art.COVER, art.COVER, len(raw), 0) + raw)
        self.look.set()                              # the colour goes out with the next MD
        return color, new_sum

    # ---------- numbers ----------
    async def stats_loop(self):
        was_visible = False
        while True:
            visible = self.page == "pc"
            if was_visible and not visible:
                await asyncio.to_thread(self.stats.rest)
            was_visible = visible
            keys = self.keys if visible else self.keys & stats.LIGHT
            if keys:
                values = await asyncio.to_thread(self.stats.read, keys)
                if values:
                    await self.send(line("ST", *(f"{k}={v:.1f}" + (f"|{d}" if d else "") for k, (v, d) in values.items())))
            await poke_or(self.measure, 1 if visible else 10)


# ---------- windows, tray ----------
class Ui:
    """Tray icon and the few questions. Without a desktop it falls back to the console."""

    def __init__(self, cfg):
        self.cfg, self.text, self.icon, self.app, self.loop = cfg, "Starting", None, None, None

    def status(self, text):
        self.text = text
        log.info("status: %s", text)
        if self.icon:
            self.icon.title = f"Sleepy: {text}"
            self.icon.update_menu()

    def ask_pin(self, hint):
        try:
            import tkinter
            from tkinter import simpledialog
            root = tkinter.Tk()
            root.withdraw()
            root.attributes("-topmost", True)
            pin = simpledialog.askstring("Sleepy", f"Sleepy's PIN\n{hint}", parent=root)
            root.destroy()
        except Exception:                            # no desktop
            if not sys.stdin or not sys.stdin.isatty():
                return ""
            pin = input(f"Sleepy's PIN ({hint}): ")
        pin = (pin or "").strip()
        return pin if len(pin) == 6 and pin.isdigit() else ""

    def confirm(self, kind, value, label):
        """Asked once per button that starts, types or presses something"""
        what = {"key": "press", "text": "type", "open": "open", "cmd": "run the command", "multi": "do these steps:"}.get(kind, kind)
        text = f'The button "{label or "?"}" on Sleepy wants to {what}\n\n{value[:600]}\n\nAllow it from now on?'
        if WIN:
            import ctypes                            # yes/no, question mark, "No" preselected, in front of everything
            return ctypes.windll.user32.MessageBoxW(None, text, "Sleepy", 0x4 | 0x20 | 0x100 | 0x40000 | 0x10000) == 6
        return bool(sys.stdin and sys.stdin.isatty()) and input(text + " [y/N] ").strip().lower() == "y"

    def tell(self, text):
        if WIN:
            import ctypes
            ctypes.windll.user32.MessageBoxW(None, text, "Sleepy", 0x40 | 0x40000 | 0x10000)

    # ---- tray ----
    def start_tray(self):
        try:
            import pystray
            from PIL import Image, ImageDraw
        except Exception as e:
            log.info("no tray icon: %s", e)
            return
        big = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        d.ellipse((20, 20, 236, 236), fill=(91, 155, 213, 255))
        d.ellipse((92, -4, 268, 172), fill=(0, 0, 0, 0))
        item, sep = pystray.MenuItem, pystray.Menu.SEPARATOR
        menu = pystray.Menu(
            item(lambda _: self.text, None, enabled=False),
            item("Link this PC", lambda: self.wake(), visible=lambda _: bool(self.app and self.app.replaced)),
            item("Open the Sleepy page", lambda: self.open_page(), default=True),
            sep,
            item("Ask before new buttons", lambda: self.cfg.save(ask=not self.cfg["ask"]), checked=lambda _: self.cfg["ask"]),
            item("Forget allowed buttons", lambda: self.cfg.save(allowed=[])),
            item("Claude usage from Claude Code", lambda: self.claude(), checked=lambda _: claude_usage.installed()),
            item("Start with Windows", lambda: autostart(not autostart()), checked=lambda _: autostart(), visible=WIN),
            item("Change PIN", lambda: self.change_pin()),
            sep,
            item("Quit", lambda: self.quit()))
        self.icon = pystray.Icon("sleepy", big.resize((64, 64), Image.Resampling.LANCZOS), "Sleepy", menu)
        self.icon.run_detached()

    def open_page(self):
        import webbrowser
        webbrowser.open(f"http://{self.cfg['last_ip'] or self.cfg['host']}")

    def claude(self):
        try:
            self.tell(claude_usage.remove() if claude_usage.installed() else claude_usage.install())
        except claude_usage.Refused as e:
            self.tell(str(e))

    def change_pin(self):
        pin = self.ask_pin("The 6 digits on Sleepy: Settings > MORE")
        if pin:
            self.cfg.save(pin=pin)
            self.wake()

    def wake(self):
        self.loop.call_soon_threadsafe(self.app.new_pin.set)

    def quit(self):
        self.icon.stop()
        os._exit(0)


RUN_KEY = r"Software\Microsoft\Windows\CurrentVersion\Run"


def autostart(on=None):
    """Read (no argument) or change "Start with Windows" """
    if not WIN:
        return False
    import winreg
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, RUN_KEY, 0, winreg.KEY_READ | winreg.KEY_WRITE) as k:
        if on:
            exe = os.path.join(os.path.dirname(sys.executable), "pythonw.exe")
            winreg.SetValueEx(k, "SleepyPC", 0, winreg.REG_SZ, f'"{exe}" "{os.path.abspath(__file__)}"')
        elif on is False:
            try:
                winreg.DeleteValue(k, "SleepyPC")
            except FileNotFoundError:
                pass
        try:
            winreg.QueryValueEx(k, "SleepyPC")
            return True
        except FileNotFoundError:
            return False


def already_running():
    if not WIN:
        return False
    import ctypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateMutexW(None, False, "SleepyPC")          # held until this process ends
    return ctypes.get_last_error() == 183


async def main(cfg, ui):
    ui.loop, ui.app = asyncio.get_running_loop(), App(cfg, ui)
    await ui.app.run()


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description="Connects this PC to Sleepy")
    ap.add_argument("--host", help="Sleepy's name or IP address (default sleepy.local)")
    ap.add_argument("--pin", help="the 6 digits on Sleepy: Settings > MORE")
    ap.add_argument("--no-tray", action="store_true")
    args = ap.parse_args()

    config.DIR.mkdir(parents=True, exist_ok=True)
    handlers = [logging.handlers.RotatingFileHandler(config.DIR / "log.txt", maxBytes=200_000, backupCount=1, encoding="utf-8")]
    if sys.stderr:                                   # there is none under pythonw
        sys.stderr.reconfigure(errors="replace")     # the old Windows console can't print every song title
        handlers.append(logging.StreamHandler())
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(message)s", datefmt="%H:%M:%S", handlers=handlers)

    if already_running():
        sys.exit("The Sleepy app is already running (look in the tray).")
    settings = config.Config()
    given = {k: v for k, v in (("host", args.host), ("pin", args.pin)) if v}
    if given:
        settings.save(**given)
    window = Ui(settings)
    if not args.no_tray:
        window.start_tray()
    try:
        asyncio.run(main(settings, window))
    except KeyboardInterrupt:
        pass
