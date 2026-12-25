"""What is playing on this PC (Spotify, browsers, any player Windows shows in its media controls) and the volume."""
import logging
import sys
from datetime import datetime, timezone

log = logging.getLogger("sleepy")
WIN = sys.platform == "win32"

APPS = [("spotify", "Spotify"), ("chrome", "Chrome"), ("msedge", "Edge"), ("firefox", "Firefox"), ("308046b0af4a39cb", "Firefox"), ("brave", "Brave"),
        ("opera", "Opera"), ("vlc", "VLC"), ("applemusic", "Apple Music"), ("zunemusic", "Media Player"), ("tidal", "Tidal"), ("deezer", "Deezer")]


def app_name(app_id):
    low = app_id.lower()
    for part, name in APPS:
        if part in low:
            return name
    return app_id.split("!")[-1].split("\\")[-1].removesuffix(".exe")[:18]


class Player:
    """Reads and controls the Windows media session. Everything returns None where there is none."""

    def __init__(self):
        self.manager = None
        self.failed = not WIN

    async def _session(self):
        """The session Windows calls current, but one that plays wins over one that is paused."""
        if self.failed:
            return None
        if self.manager is None:
            try:
                from winrt.windows.media.control import GlobalSystemMediaTransportControlsSessionManager as Manager
                self.manager = await Manager.request_async()
            except Exception as e:
                log.warning("No media information: %s", e)
                self.failed = True
                return None
        current = self.manager.get_current_session()
        if current and self._state(current) == 1:
            return current
        for s in self.manager.get_sessions():
            if self._state(s) == 1:
                return s
        return current

    @staticmethod
    def _state(session):
        """1 playing, 2 paused, 0 nothing"""
        info = session.get_playback_info()
        status = int(info.playback_status) if info else 0
        return 1 if status == 4 else 2 if status == 5 else 0

    async def read(self):
        """-> dict(state, pos, len, app, app_id, title, artist, album) or None. pos -1 = this player doesn't say where it is"""
        s = await self._session()
        if not s:
            return None
        state = self._state(s)
        props = await s.try_get_media_properties_async() if state else None
        if not props or not (props.title or props.artist):
            return None
        t = s.get_timeline_properties()
        start = t.start_time.total_seconds()
        length, pos = t.end_time.total_seconds() - start, t.position.total_seconds() - start
        known = t.last_updated_time.year > 1700           # 1601 = never set
        if state == 1:                                    # Chrome and others report the position only on play, pause and seek
            age = (datetime.now(timezone.utc) - t.last_updated_time).total_seconds()
            if 0 < age < 6 * 3600:
                pos += age * (s.get_playback_info().playback_rate or 1)
        length = length if 0 < length < 360_000 else 0   # over 100 hours = a live stream
        return {"state": state, "pos": max(0, min(pos, length) if length else pos) if known else -1, "len": length if known else 0, "app": app_name(s.source_app_user_model_id),
                "app_id": s.source_app_user_model_id, "title": props.title or "", "artist": props.artist or props.album_artist or "", "album": props.album_title or ""}

    async def thumbnail(self):
        """The cover as image bytes, or None"""
        s = await self._session()
        props = await s.try_get_media_properties_async() if s else None
        if not props or not props.thumbnail:
            return None
        from winrt.windows.storage.streams import Buffer, InputStreamOptions
        stream = await props.thumbnail.open_read_async()
        try:
            if not 0 < stream.size < 8_000_000:
                return None
            buf = Buffer(stream.size)
            await stream.read_async(buf, buf.capacity, InputStreamOptions.READ_AHEAD)
            return bytes(buf)
        finally:
            stream.close()

    async def command(self, what, value=0):
        """toggle, next, prev, seek <seconds>. False = could not do it"""
        s = await self._session()
        if not s:
            return False
        if what == "toggle":
            return await s.try_toggle_play_pause_async()
        if what == "next":
            return await s.try_skip_next_async()
        if what == "prev":
            return await s.try_skip_previous_async()
        if what == "seek":
            start = s.get_timeline_properties().start_time.total_seconds()
            return await s.try_change_playback_position_async(int((start + value) * 10_000_000))
        return False


class Volume:
    """Volume of the speakers and mute of the microphone (Windows)."""

    def __init__(self):
        self.failed = not WIN

    def _endpoint(self, mic=False):
        from pycaw.pycaw import AudioUtilities
        if mic:
            return AudioUtilities.CreateDevice(AudioUtilities.GetMicrophone()).EndpointVolume
        return AudioUtilities.GetSpeakers().EndpointVolume

    def read(self):
        """-> (0-100 or -1 if unknown, muted)"""
        if self.failed:
            return -1, False
        try:
            v = self._endpoint()                          # looked up every time: headphones come and go
            return round(v.GetMasterVolumeLevelScalar() * 100), bool(v.GetMute())
        except ImportError as e:
            log.warning("No volume information: %s", e)
            self.failed = True
        except Exception:                                 # no sound device right now
            pass
        return -1, False

    def muted(self):
        """-> (microphone, speakers): is it muted? False if there is none"""
        out = []
        for mic in (True, False):
            try:
                out.append(not self.failed and bool(self._endpoint(mic).GetMute()))
            except Exception:                             # not plugged in right now
                out.append(False)
        return tuple(out)

    def toggle_mic(self):
        from actions import Problem
        if self.failed:
            raise Problem("Needs Windows")
        try:
            v = self._endpoint(mic=True)
            v.SetMute(not v.GetMute(), None)
        except Exception:
            raise Problem("No microphone found") from None
