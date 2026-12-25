"""Numbers for Sleepy's PC page. Only what the page shows is measured."""
import ctypes
import json
import logging
import re
import shutil
import socket
import sys
import threading
import time
import urllib.request

import psutil

import claude_usage

log = logging.getLogger("sleepy")
WIN = sys.platform == "win32"

# cheap enough to keep going while the page is not on the screen. The GPU is not in here on purpose:
# asking a laptop's graphics chip for its load keeps it awake and costs battery.
LIGHT = {"cpu", "ram", "disk", "bat", "cl5", "cl7"}


class Nvidia:
    """GPU numbers from the NVIDIA driver"""

    def __init__(self):
        self.gpu, self.nv, self.retry = None, None, 0

    def read(self):
        if self.gpu is None:
            if time.monotonic() < self.retry:
                return {}
            try:
                import pynvml
                pynvml.nvmlInit()
                self.nv, self.gpu = pynvml, pynvml.nvmlDeviceGetHandleByIndex(0)
                name = pynvml.nvmlDeviceGetName(self.gpu)
                self.name = re.sub(r"NVIDIA|GeForce|Laptop GPU", "", name if isinstance(name, str) else name.decode()).strip()
            except Exception:                             # no NVIDIA card, or its driver is just being updated
                self.retry = time.monotonic() + 60
                return {}
        nv, g, out = self.nv, self.gpu, {}
        try:
            out["gpu"] = (nv.nvmlDeviceGetUtilizationRates(g).gpu, self.name)
            out["gput"] = (nv.nvmlDeviceGetTemperature(g, nv.NVML_TEMPERATURE_GPU), self.name)
            m = nv.nvmlDeviceGetMemoryInfo(g)
            out["vram"] = (100 * m.used / m.total, f"{m.used / 2**30:.1f}/{m.total / 2**30:.1f} GB")
            out["gpuw"] = (nv.nvmlDeviceGetPowerUsage(g) / 1000, self.name)
        except Exception:
            if not out:
                self.close()
        return out

    def close(self):
        """Lets the graphics chip go back to sleep"""
        if self.gpu is not None:
            self.gpu = None
            try:
                self.nv.nvmlShutdown()
            except Exception:
                pass


class HardwareMonitor:
    """LibreHardwareMonitor with Options > Remote web server > Run"""

    def __init__(self, url):
        self.url, self.retry = url, 0

    def read(self):
        """-> {metric: value} for what it knows: cput, and gpu/gput for cards that are not NVIDIA"""
        if time.monotonic() < self.retry:
            return {}
        try:
            with urllib.request.urlopen(self.url, timeout=1.5) as r:
                tree = json.load(r)
        except (OSError, ValueError):
            self.retry = time.monotonic() + 15
            return {}
        found = {}
        self._walk(tree, "", "", found)
        out, cpu = {}, found.get("cpu temp", {})
        for name in ("CPU Package", "Core (Tctl/Tdie)", "Core (Tdie)", "Core (Tctl)", "Core Average", "Core Max"):
            if name in cpu:
                out["cput"] = cpu[name]
                break
        else:
            if cpu:
                out["cput"] = max(cpu.values())
        for key, kind in (("gpu", "gpu load"), ("gput", "gpu temp")):
            if "GPU Core" in found.get(kind, {}):
                out[key] = found[kind]["GPU Core"]
        return out

    def _walk(self, node, chip, group, found):
        image = node.get("ImageURL", "")
        if "cpu" in image:
            chip = "cpu"
        elif re.search(r"nvidia|amd|ati|gpu|intel", image) and "HardwareId" in node or "gpu" in node.get("HardwareId", ""):
            chip = "gpu"
        elif "HardwareId" in node:
            chip = ""
        text = node.get("Text", "")
        if text in ("Temperatures", "Load"):
            group = "temp" if text == "Temperatures" else "load"
        elif node.get("Children"):
            group = ""
        kids = node.get("Children") or []
        if not kids and chip and group:
            v = node.get("RawValue")
            if not isinstance(v, (int, float)):
                m = re.search(r"-?\d+(?:[.,]\d+)?", str(node.get("Value", "")))
                v = float(m.group().replace(",", ".")) if m else None
            if v is not None and v == v:
                found.setdefault(f"{chip} {group}", {}).setdefault(text, float(v))
        for k in kids:
            self._walk(k, chip, group, found)


class ThermalZone:
    """Windows' own temperature counter: no extra program, but not every laptop has a useful one"""

    def __init__(self):
        self.query = None

    def read(self):
        if not WIN or self.query is False:
            return None
        pdh = ctypes.WinDLL("pdh")
        if self.query is None:
            q, c = ctypes.c_void_p(), ctypes.c_void_p()
            if pdh.PdhOpenQueryW(None, None, ctypes.byref(q)) or pdh.PdhAddEnglishCounterW(q, "\\Thermal Zone Information(*)\\High Precision Temperature", None, ctypes.byref(c)):
                self.query = False
                return None
            self.query, self.counter = q, c
        if pdh.PdhCollectQueryData(self.query):
            return None
        size, count = ctypes.c_ulong(0), ctypes.c_ulong(0)
        pdh.PdhGetFormattedCounterArrayW(self.counter, 0x200, ctypes.byref(size), ctypes.byref(count), None)
        if not size.value:
            return None

        class Item(ctypes.Structure):
            _fields_ = [("name", ctypes.c_wchar_p), ("status", ctypes.c_ulong), ("value", ctypes.c_double)]

        buf = ctypes.create_string_buffer(size.value)
        if pdh.PdhGetFormattedCounterArrayW(self.counter, 0x200, ctypes.byref(size), ctypes.byref(count), buf):
            return None
        items = ctypes.cast(buf, ctypes.POINTER(Item))
        temps = [items[i].value / 10 - 273.15 for i in range(count.value) if items[i].status < 2]
        return max((t for t in temps if 15 < t < 115), default=None)


class FrameRate:
    """FPS from RivaTuner Statistics Server (comes with MSI Afterburner), through the memory it shares"""

    def read(self):
        """-> (fps, program) or None"""
        if not WIN:
            return None
        k = ctypes.WinDLL("kernel32", use_last_error=True)
        k.OpenFileMappingW.restype = k.MapViewOfFile.restype = ctypes.c_void_p
        k.MapViewOfFile.argtypes = (ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_size_t)
        k.UnmapViewOfFile.argtypes = k.CloseHandle.argtypes = (ctypes.c_void_p,)
        h = k.OpenFileMappingW(4, False, "RTSSSharedMemoryV2")       # opens it, never creates it
        if not h:
            return None
        view = k.MapViewOfFile(h, 4, 0, 0, 0)
        try:
            if not view:
                return None
            sig, ver, entry, offset, count = (ctypes.c_uint32 * 5).from_address(view)
            if sig != 0x52545353 or ver < 0x20000 or not 280 < entry < 100000 or count > 4096:
                return None
            now, best = k.GetTickCount() & 0xFFFFFFFF, None
            pid = ctypes.c_ulong(0)
            u = ctypes.WinDLL("user32")
            u.GetWindowThreadProcessId(ctypes.c_void_p(u.GetForegroundWindow()), ctypes.byref(pid))
            for i in range(count):
                base = view + offset + i * entry
                app = ctypes.c_uint32.from_address(base).value
                if not app:
                    continue
                t0, t1, frames = (ctypes.c_uint32 * 3).from_address(base + 268)      # after the process id, its name and the flags
                span, age = (t1 - t0) & 0xFFFFFFFF, (now - t1) & 0xFFFFFFFF
                if not span or age > 2000:
                    continue
                name = ctypes.string_at(base + 4, 260).split(b"\0")[0].decode("mbcs", "replace").split("\\")[-1]
                rank = (app == pid.value, -age)
                if best is None or rank > best[0]:
                    best = (rank, 1000 * frames / span, name.removesuffix(".exe"))
            return best and best[1:]
        finally:
            if view:
                k.UnmapViewOfFile(view)
            k.CloseHandle(h)


class Ping:
    """Time to open a connection to the internet, measured in the background"""

    def __init__(self, host):
        self.host, self.value, self.wanted, self.thread = host, None, 0, None

    def read(self):
        self.wanted = time.monotonic()
        if not self.thread or not self.thread.is_alive():
            self.thread = threading.Thread(target=self._run, daemon=True)
            self.thread.start()
        return self.value

    def _run(self):
        while time.monotonic() - self.wanted < 10:
            t = time.perf_counter()
            try:
                socket.create_connection((self.host, 443), 2).close()
                self.value = (time.perf_counter() - t) * 1000
            except OSError:
                self.value = None
            time.sleep(3)
        self.value = None


class Stats:
    def __init__(self, config):
        self.nvidia, self.monitor, self.zone = Nvidia(), HardwareMonitor(config["lhm_url"]), ThermalZone()
        self.frames, self.ping = FrameRate(), Ping(config["ping_host"])
        self.net = None
        psutil.cpu_percent()                              # the first call only starts the measurement

    def rest(self):
        """The page is not on the screen any more"""
        self.nvidia.close()
        self.net = None

    def read(self, keys):
        """-> {key: (number, small print)} for the keys that can be measured on this PC"""
        out = {}
        for group in (self._system, self._gpu, self._temperature, self._network, self._claude):
            try:
                group(keys, out)
            except Exception as e:                        # one broken sensor must not hide the others
                log.debug("%s: %s", group.__name__, e)
        return {k: v for k, v in out.items() if k in keys and v[0] is not None}

    def _system(self, keys, out):
        if "cpu" in keys:
            f = psutil.cpu_freq()
            out["cpu"] = (psutil.cpu_percent(), f"{f.current / 1000:.1f} GHz" if f and f.current else "")
        if "ram" in keys:
            m = psutil.virtual_memory()
            out["ram"] = (m.percent, f"{(m.total - m.available) / 2**30:.1f}/{m.total / 2**30:.1f} GB")
        if "disk" in keys:
            d = shutil.disk_usage("C:\\" if WIN else "/")
            out["disk"] = (100 * d.used / d.total, f"{d.free / 2**30:.0f} GB free")
        if "bat" in keys and (b := psutil.sensors_battery()):
            s = b.secsleft
            out["bat"] = (b.percent, "charging" if b.power_plugged else f"{s // 3600}:{s // 60 % 60:02d} left" if 0 < s < 360000 else "")
        if "fps" in keys and (f := self.frames.read()):
            out["fps"] = f
        if "ping" in keys:
            out["ping"] = (self.ping.read(), "")

    def _gpu(self, keys, out):
        if keys & {"gpu", "gput", "vram", "gpuw"}:
            out.update(self.nvidia.read())

    def _temperature(self, keys, out):
        if "cput" in keys or keys & {"gpu", "gput"} - out.keys():
            for k, v in self.monitor.read().items():
                out.setdefault(k, (v, ""))
            if "cput" in keys and "cput" not in out and (t := self.zone.read()):
                out["cput"] = (t, "")

    def _network(self, keys, out):
        if not keys & {"down", "up"}:
            return
        n, now = psutil.net_io_counters(), time.monotonic()
        if self.net and now > self.net[2]:
            dt = now - self.net[2]
            out["down"] = (max(0, n.bytes_recv - self.net[0]) / dt / 1e6, "")
            out["up"] = (max(0, n.bytes_sent - self.net[1]) / dt / 1e6, "")
        self.net = (n.bytes_recv, n.bytes_sent, now)

    def _claude(self, keys, out):
        if keys & {"cl5", "cl7"}:
            out.update(claude_usage.read())
