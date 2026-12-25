# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Sleepy: ESP32 bedside environment monitor (ILI9341 320x240 touch TFT, SHT3x, DS3231, MQ135, LDR, NeoPixel, buzzer) with a phone dashboard served over WiFi and a link to a Windows PC (macro deck, now playing, PC numbers; the PC side is the Python app in `pc/`). See `README.md` for features and `config.h` and `User_Setup.h` for pins.

## Build and flash

No tests or linter. "Testing" = compile, flash, check on the device. Build and flash yourself with arduino-cli; don't ask the user to.

```
CLI="D:/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
FQBN=esp32:esp32:esp32:PartitionScheme=huge_app      # default partition is too small (firmware ~100%)
"$CLI" compile --fqbn $FQBN --libraries "g:/Projects/arduino ide/libraries" --build-path "$TEMP/sleepy_build" .
"$CLI" upload  --fqbn $FQBN -p COM6 --input-dir "$TEMP/sleepy_build"
```

- Use `huge_app` for both compile and upload. Settings live only in NVS (namespace `envmon`), so they survive the partition change.
- Errors about `VSPI_HOST`/`HSPI_HOST` mean ESP32 core 4.x and an unpatched TFT_eSPI. Patch `g:/Projects/arduino ide/libraries/TFT_eSPI/Processors/TFT_eSPI_ESP32.c` to `SPI3_HOST`/`SPI2_HOST` and keep a `.bak` beside it. A library update undoes the patch.
- `User_Setup.h` here is the TFT_eSPI config. It has to replace the library's own copy.
- Boot log: pulse RTS on COM6 (open the port, set RTS high 150 ms, then low), then read ~14 s. It prints `web pin <PIN>` and `online at <ip>`.

## Phone dashboard (`web_ui.h` is generated)

Never hand-edit `web_ui.h`. Edit `dashboard/` and rebuild:

```
python dashboard/build.py          # rewrites web_ui.h
python dashboard/build.py --html   # also writes dashboard/out.html (gitignored) to open in a browser
```

- `base.html` is the original page: markup, CSS, its script and the `/api` calls.
- The layer scripts (`layout, icons, chart, copy, friendly, about, nightlight, theme, i18n`, injected in that order) only move, restyle or relabel elements that already exist, by id. When you add UI, put the element and its API call in `base.html` and do the presentation in a layer.
- `build.py` also makes a few exact-match text patches to `base.html`. It fails unless each target string occurs exactly once, so keep those strings intact when editing `base.html`.
- Macro button icons: `dashboard/deck_icons.json` is the one list. Buttons store an icon's position in it, so only add at the end. `python dashboard/icons_tft.py` draws it into `deck_icons.h` (never hand-edit), and `build.py` puts it in the page.
- `WEB_ETAG` (a hash of the page) lets a phone skip downloading a page it already has. While the page is sent, `loop()` stands still.
- `preview/` is an older standalone mock of the dashboard. It answers `/api/*` from a simulated device (`device.js`) and uses PIN `123456`. `dashboard/` is the source of truth.

## Firmware architecture

- **Single translation unit.** `sleepy.ino` includes every `.h` in order, and the headers hold the definitions, not just declarations. A new file goes into the `#include` list after its dependencies. Anything used earlier needs a forward declaration in `globals.h`.
- **`globals.h` holds all shared state:** hardware objects, settings variables, the 2 h history ring buffers (`HIST`=240 samples every `SAMPLE_MS`=30 s) and prototypes. Pins and constants are in `config.h`.
- **Screen navigation** has two parts. `currentPage` is a `PG_*` value from `config.h` (clock, sensors, chart, deck, media, pc, settings; `/api/set?pg=` uses the same order). Inside settings, `settingsView` is 0 menu, 1 time, 2 sleep, 3 pomodoro, 4 light, 5 customize, 6 wifi or 7 more. `input.h` routes touches: `touchDown`, `touchHeld` (deck repeat, dragging the song bar) and `touchUp`. `loop()` refreshes only the visible page. Touch X is mirrored (`x = 320 - x`).
- **PC link (`pc_link.h`, protocol at the top of the file):** the PC app connects out to Sleepy on port 7420 and says the PIN first; Sleepy never connects to the PC. `pcTick()` reads at most 12 KB per loop. Sleepy tells the PC which page is open (`WA`), so covers and numbers are only sent when they can be seen. The PC draws titles and artists as 4-bit masks, so any language works.
- **Macro deck (`page_deck.h`):** 4 layers of 12 buttons. Each button is one NVS string `d<layer><button in hex>` = type, icon, colour, label, value with tabs between; the value stays in NVS until the button is used. `sleepy` buttons run on the device, everything else goes to the PC. **Now playing** is `page_media.h`; `mediaAuto()` in it opens that page when something starts to play and goes back after a minute of silence (`autoFrom` = where it came from; any page change by hand clears it). `MU` from the PC makes the mic and mute buttons red (`DeckKey.live`). **PC numbers** is `page_pc.h` (`METRICS` in `pc_link.h`, tiles in the NVS string `tiles`). A new metric goes into `METRICS` before the three room ones, `stats.py` and `PMX` in `base.html`.
- **Windy (`page_windy.h`):** the voice assistant on the PC covers the screen while the user talks to her (`windyOn`). Windy writes events into the pipe `\\.\pipe\sleepy` (`core/src/sleepy.rs` in her own repo), `pc/windy.py` turns them into what to show, and Sleepy gets `WY` and the texts as pictures. Like a reminder she covers the page, so anything that draws has to check `covered()`.
- **Persistence (`storage.h`)** uses dirty flags (`schedDirty`, `lightDirty`, `custDirty`, `wifiDirty`…). `loop()` calls `flushStorage()` after 3 s without a touch. Set the flag; don't write NVS straight from UI code.
- **Web (`web_server.h`)** runs a `WebServer` on port 80 and advertises mDNS `sleepy.local`. After 15 s without WiFi it opens the hotspot `Sleepy` with a captive-portal DNS, keeps retrying the saved network, and drops the hotspot once that connects. `webTick()` runs every loop.
- **API:** `GET /api/state|history|info|scan|rem|lsch` and `POST /api/set|wifi|reset|rem|lsch`, and `GET/POST /api/deck` (`ly`, `k` + `t,i,c,l,v`, `del`, `to`, `run`) and `/api/pc` (`tiles`, `mc`). `/api/set` goes through `applySet()`. `sendState` writes into a fixed `char b[1300]` and answers 500 if it overflows, so put lists in their own endpoint.
- **Reminders (`reminders.h`):** up to 16 rules (date, time, repeat, alert-early minutes), saved as the NVS blob `rem`. `remTick()` matches them each minute. While `remShow` is set, the reminder covers the screen, and `loop()` and `applySet()` must not redraw over it (`covered()`). Times travel as Sleepy's local time in seconds, which the page reads as UTC. TFT fonts are ASCII-only, so non-ASCII text shows as "Reminder (see phone)".
- **PIN:** every `/api` call needs `pin=<6-digit PIN>`. Five wrong tries lock the API for 30 s. A request with an empty PIN gets a 401 but must not count as a wrong try, or stale open tabs would lock out the real user. The phone page and the PC link count wrong tries separately (`PinGate`). A PIN change drops the linked PC.
- **Scores (`scores.h`):** the room score weights temperature 40%, humidity 25% and CO2 35%. The sleep score adds darkness at 15% over the bedtime-to-wake window of the hourly log (48 h, kept in NVS). `automations.h` handles alerts and the wake light. `preview/device.js` and `nightScore()` in `dashboard/base.html` (the tonight prediction) copy these formulas, so a change here has to be made there too.
- **AI** (room analysis, tonight's score prediction, schedule summary, Assistant chat) runs entirely in the phone browser through `ask(SYS,data)` in `base.html`. `build.py` patches that function to add Arabic, so keep the prompt parameter named `SYS`. `ask()` takes one JSON user turn or an array of chat turns. Sleepy (the chat) proposes changes in a fenced `actions` JSON block. `parseActs()` checks each one against the `ACT` whitelist (it mirrors `applySet` ranges, never the PIN, WiFi, clock or reset), and the confirmation card text comes from the checked values, never from the model's prose. A new controllable setting needs an `ACT` entry plus a line in the `CHAT` prompt.
- **Light schedule (`automations.h`):** up to 8 on/off events (`days` bitmask, bit 0 = Sunday), saved as the NVS blob `lsch`. `lschTick()` fires them on the minute, and while the wake light runs it only sets the values. The Assistant chat puts `sleepyNow()` (a snapshot of every state field, history, reminders and `/api/info`) into its system prompt on every message, so add new device data there. The AI (Groq or the Claude API, using a key kept in localStorage). The firmware never sees the key. The models are `GROQ_PREF` and `MODEL` at the top of the script in `dashboard/base.html`.

## PC app (`pc/`, Windows, Python 3.10+)

- `sleepy_pc.py` (link, tray, questions), `actions.py` (what buttons do), `media.py` (Windows media session, volume), `stats.py` (numbers), `art.py` (titles and covers as pixels), `windy.py` (what Windy says and does, for Sleepy), `claude_usage.py` (Claude Code status line that saves the plan limits), `config.py` (`%APPDATA%\Sleepy`).
- Buttons of type `key`, `text`, `open`, `cmd` and `multi` ask once on the PC before they run. `SHIPPED` in `actions.py` lists the default deck, which doesn't ask: keep it equal to `DECK_DEFAULT` in `page_deck.h`.
- Key names: `VK` in `actions.py` and `KN` in `base.html` have to match.

## Gotchas

- TFT_eSPI hides `FS` from WebServer.h. Keep `#include <FS.h>` and `using fs::FS;` before `<WebServer.h>`.
- C++ string edits made through Python heredocs in bash lose their backslashes. Use the Edit tool.
- Calibration: uncomment `RUN_TOUCH_CAL` or `RUN_MQ_CAL` in `config.h`, flash, then copy the printed values into `globals.h` (`calData`, `R0`).

## Working on the live device

- Test over HTTP with read-only calls (`/api/state`, `/api/history`). If you must `POST /api/set`, read the old value first and restore it afterwards. Never leave the user's settings changed.
- Build, flash and verify on the device. Commit only when asked, and push only when asked.
