# Napkin Runbook

## Curation Rules
- Re-prioritize on every read.
- Keep recurring, high-value notes only.
- Max 10 items per category.
- Each item includes date + "Do instead".

## Execution & Validation (Highest Priority)
1. **[2026-12-04] Build and flash from the CLI, don't ask the user to**
   Do instead: `"D:/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32 --libraries "g:/Projects/arduino ide/libraries" --build-path "$TEMP/sleepy_build" .` then `upload -p COM6 ... --input-dir "$TEMP/sleepy_build"`.
2. **[2026-12-04] Flash is ~89% full on the default partition**
   Do instead: check the "Sketch uses" line after every feature; if >95%, build with `esp32:esp32:esp32:PartitionScheme=huge_app`.
3. **[2026-12-04] Test the live device over HTTP, but never change user settings while testing**
   Do instead: read-only calls (`/api/state`, `/api/history`); if you must POST `/api/set`, read the old value first and restore it.
4. **[2026-12-04] Get the boot log + PIN by pulsing RTS on COM6**
   Do instead: open System.IO.Ports.SerialPort, RtsEnable true 150ms then false, read 14s. Prints `web pin` and `online at <ip>`.

5. **[2026-12-10] Core 4.0.0 needs patched TFT_eSPI (VSPI_HOST/HSPI_HOST -> SPI3_HOST/SPI2_HOST)**
   Do instead: if the build errors on `VSPI_HOST`, patch `arduino ide/libraries/TFT_eSPI/Processors/TFT_eSPI_ESP32.c` (backup `.bak` beside it); a library update will overwrite it. Flash is now 93%.

## Shell & Command Reliability
1. **[2026-12-04] Python heredocs in bash eat backslashes in C++ string edits**
   Do instead: use the Edit tool, or build `\n` with `chr(92)+'n'`; recompile at once to catch it.

## Domain Behavior Guardrails
1. **[2026-12-04] TFT_eSPI hides `FS` from WebServer.h**
   Do instead: keep `#include <FS.h>` + `using fs::FS;` before `<WebServer.h>` in web_server.h.
2. **[2026-12-04] Single translation unit; include order matters**
   Do instead: new .h goes in sleepy.ino after its dependencies; forward-declare in globals.h if used earlier.
3. **[2026-12-04] Phone API needs the 6-digit PIN (MORE screen); empty-PIN requests must not count toward lockout**
   Do instead: keep that rule or stale open tabs lock the real user out.

## User Directives
1. **[2026-12-04] User wants things flashed and pushed by me; commit only when asked**
   Do instead: build, flash, verify on device, then commit; push only on request.
