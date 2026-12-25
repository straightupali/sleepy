# Napkin Runbook

## Curation Rules
- Re-prioritize on every read.
- Keep recurring, high-value notes only.
- Max 10 items per category.
- Each item includes date + "Do instead".

## Execution & Validation (Highest Priority)
1. **[2026-12-04] Build and flash from the CLI, don't ask the user to**
   Do instead: `"D:/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app --libraries "g:/Projects/arduino ide/libraries" --build-path "$TEMP/sleepy_build" .` then `upload --fqbn <same> -p COM6 --input-dir "$TEMP/sleepy_build"`.
2. **[2026-12-11] Firmware no longer fits the default partition**
   Do instead: always compile AND upload with `PartitionScheme=huge_app` (42%). Only NVS is used, so settings survive.
3. **[2026-12-11] web_ui.h is generated from dashboard/**
   Do instead: edit `dashboard/*`, run `python dashboard/build.py`, never hand-edit web_ui.h. Syntax-check the page: extract each `<script>` from `--html` output and `node --check` it.
4. **[2026-12-04] Test the live device over HTTP, but never leave user data changed**
   Do instead: read-only calls first; anything you POST (`/api/set`, `/api/rem`) gets restored/deleted afterwards. Reminder test: add one 2 min out, poll `/api/state` `rm`, dismiss with `/api/rem?ok=1`.
5. **[2026-12-04] Get the boot log + PIN by pulsing RTS on COM6**
   Do instead: open System.IO.Ports.SerialPort, RtsEnable true 150ms then false, read 14s. Prints `web pin` and `online at <ip>`.
6. **[2026-12-12] Playwright browser keeps an old PIN in localStorage -> 401s reset the new one**
   Do instead: set `localStorage.sleepyPin` then reload, instead of typing the PIN right after load.
7. **[2026-12-10] Core 4.0.0 needs patched TFT_eSPI (VSPI_HOST/HSPI_HOST -> SPI3_HOST/SPI2_HOST)**
   Do instead: if the build errors on `VSPI_HOST`, patch `arduino ide/libraries/TFT_eSPI/Processors/TFT_eSPI_ESP32.c` (backup `.bak` beside it); a library update will overwrite it.

## Shell & Command Reliability
1. **[2026-12-04] Python heredocs in bash eat backslashes in C++ string edits**
   Do instead: use the Edit tool, or build `\n` with `chr(92)+'n'`; recompile at once to catch it.
2. **[2026-12-12] Git Bash curl turns non-ASCII (Arabic) args into `?`; Python print crashes on cp1252**
   Do instead: send UTF-8 test data with Python urllib, run with `PYTHONIOENCODING=utf-8`.

## Domain Behavior Guardrails
1. **[2026-12-04] TFT_eSPI hides `FS` from WebServer.h**
   Do instead: keep `#include <FS.h>` + `using fs::FS;` before `<WebServer.h>` in web_server.h.
2. **[2026-12-04] Single translation unit; include order matters**
   Do instead: new .h goes in sleepy.ino after its dependencies; forward-declare in globals.h if used earlier.
3. **[2026-12-04] Phone API needs the 6-digit PIN (MORE screen); empty-PIN requests must not count toward lockout**
   Do instead: keep that rule or stale open tabs lock the real user out.
4. **[2026-12-12] build.py patches `ask(SYS,data)` for Arabic answers (exact-match, one occurrence)**
   Do instead: keep the prompt parameter named `SYS`; new AI features call `ask()`/`aiDo()` rather than fetch directly.
5. **[2026-12-12] Full-screen overlays (reminder) get painted over by loop() page refresh and applySet() redraws**
   Do instead: gate those on `remShow` (or the new overlay's flag).
6. **[2026-12-12] base.html script runs before the layer scripts (PVT, PVIcon don't exist yet at load)**
   Do instead: call them as `window.PVT?PVT(s):s`; check new top-level names against existing ones (`num` is taken), and `node --check` catches duplicates.
7. **[2026-12-12] Sleepy chat changes go through the `ACT` whitelist in base.html**
   Do instead: test with a stubbed `fetch` that returns an ```actions block; restore every setting and delete every entry afterwards.
8. **[2026-12-25] PC link missing is usually the PC app not running, not the firmware**
   Do instead: check `%APPDATA%/Sleepy/log.txt` and the `SleepyPC` value in the HKCU Run key first; the app reconnects by itself about 6 s after Sleepy restarts.

## User Directives
1. **[2026-12-04] User wants things flashed by me; commit only when asked**
   Do instead: build, flash, verify on device; commit/push only on request.
