#!/usr/bin/env python3
"""Windy, the voice assistant on this PC: shows her on Sleepy while she listens, thinks and talks.

Windy (core/src/sleepy.rs in her own repo) writes one line per event into the local pipe \\\\.\\pipe\\sleepy.
Only programs of this Windows user can write there, and all it can do is show text on Sleepy. UTF-8, a TAB after the first word:
  voice <state>     listening, thinking, speaking; anything else = done
  heard <text>      what you said
  reply <text>      her answer
  working <text>    what she is doing on a longer task
  ask <text>        something she wants a yes or no for
  answered          she has it, and goes on

  python pc/windy.py      plays a short example on Sleepy (the Sleepy app has to be running)
"""
import asyncio
import logging
import re
import sys
import time

import art

log = logging.getLogger("sleepy")
PIPE = r"\\.\pipe\sleepy"
STATES = {"listening": 1, "thinking": 2, "speaking": 3}
WIDTH, LINES = 304, 4                                    # room for her answer on Sleepy
STAY = 4                                                 # seconds an answer stays after she is done
CHARS = 14                                               # a second, about as fast as she talks: turns the pages of a long answer


class Windy:
    """What Sleepy should show of her. `changed` is set whenever that is something new."""

    def __init__(self):
        self.state, self.heard, self.pages, self.page = 0, "", [], 0
        self.until = 0                                   # when to turn the page, or to go away (0 = nothing planned)
        self.leaving = False
        self.reply_at = 0
        self.changed = asyncio.Event()

    def line(self, text):
        what, _, value = text.rstrip("\r\n").partition("\t")
        if what == "voice":
            self._voice(STATES.get(value.strip(), 0))
        elif what == "heard":
            self.heard = value.strip()
            self._say("")
        elif what in ("reply", "working", "ask"):
            self._say(value)
            if what == "ask" and self.state:             # she waits for your answer
                self.state = 1
        elif what == "answered":
            self._say("")
            self.state = 2 if self.state else 0
        else:
            return
        self.changed.set()

    def _voice(self, state):
        fresh = self.state == 0 and not self.leaving
        if state == 0:
            if self.state and self.pages:                # leave time to read
                self.leaving, self.until = True, self.until or time.monotonic() + STAY
            else:
                self.forget()
            return
        if state == 2 or fresh and time.monotonic() - self.reply_at > 2:     # a new question; a reminder's text comes just before she says it
            self.heard, self.pages, self.page, self.until = "", [], 0, 0
        self.state, self.leaving = state, False

    def _say(self, text):
        text = text[:1500]
        text = re.sub(r"\*\*|__|`|^\s*#+\s*|^\s*[-*]\s+", "", text, flags=re.M)      # marks that only make sense in a chat window
        self.pages = art.text_pages(text, 17, 22, WIDTH, LINES) if text.strip() else []
        self.page, self.reply_at = 0, time.monotonic()
        self._plan()

    def _plan(self):
        more = self.page + 1 < len(self.pages)
        self.until = time.monotonic() + max(2.5, self.pages[self.page][3] / CHARS) if more else 0

    def forget(self):
        self.state, self.heard, self.pages, self.page, self.until, self.leaving = 0, "", [], 0, 0, False

    def wait(self):
        """Seconds until something changes by itself"""
        return max(0.05, self.until - time.monotonic()) if self.until else 3600

    def tick(self):
        """Turns the page of a long answer; away when it was read"""
        if not self.until or time.monotonic() < self.until:
            return
        if self.page + 1 < len(self.pages):
            self.page += 1
            self._plan()
            if self.leaving and not self.until:          # the last page of an answer she is already done with
                self.until = time.monotonic() + STAY
        elif self.leaving:
            self.forget()
        else:
            self.until = 0

    def view(self):
        """-> (state, what you said, her answer as a picture or None)"""
        return self.state, self.heard, self.pages[self.page] if self.pages else None

    # ---- the pipe ----
    async def listen(self):
        if sys.platform != "win32":
            return
        try:
            self.server = await asyncio.get_running_loop().start_serving_pipe(lambda: _Reader(self), PIPE)
        except OSError as e:
            log.info("Windy can't reach this app: %s", e)


class _Reader(asyncio.Protocol):
    def __init__(self, windy):
        self.windy, self.rest = windy, b""

    def data_received(self, data):
        *lines, self.rest = (self.rest + data)[-65536:].split(b"\n")
        for raw in lines:
            try:
                self.windy.line(raw.decode("utf-8", "replace"))
            except Exception as e:
                log.info("Windy: %s", e)

    def connection_lost(self, exc):                      # she was closed, maybe in the middle of a sentence
        if self.windy.state:
            self.windy.line("voice\tidle")


if __name__ == "__main__":
    with open(PIPE, "wb", buffering=0) as pipe:
        for pause, text in ((2.5, "voice\tlistening"), (0.7, "voice\tthinking"), (1.5, "heard\tWhat's the weather tomorrow?"),
                            (0.1, "reply\tTomorrow will be sunny, around 19 degrees. A light jacket is enough in the morning."),
                            (6, "voice\tspeaking"), (3, "voice\tlistening"), (1, "voice\tidle")):
            pipe.write((text + "\n").encode())
            time.sleep(pause)
