# Sleepy

ESP32 smart environment monitor: 2.4" ILI9341 touch display, SHT3x, DS3231, MQ135, LDR, NeoPixel strip, buzzer.

Pages: Clock | Sensors | 2-hour chart | Macro deck | Now playing | PC numbers | Settings (time, sleep schedule, pomodoro, light presets, themes and tones, WiFi). The arrows wrap around, so Settings is one tap left of the clock.

## Build
- Arduino IDE 2.3.9, ESP32 core 3.3.8
- Libraries: TFT_eSPI, RTClib, Adafruit SHT31, Adafruit NeoPixel (+ BusIO)
- Replace the library's `User_Setup.h` with the one in this repo
- Open `sleepy.ino`, pick your ESP32 board and upload

## Calibration
- Touch: uncomment `RUN_TOUCH_CAL` in `config.h`, upload, copy the printed `calData` into `globals.h`
- MQ135: uncomment `RUN_MQ_CAL` in `config.h` to print a calibrated R0 (let the sensor warm up first)

Settings (sleep schedule, pomodoro, light, theme, WiFi) are saved in NVS under the `envmon` namespace.

Wiring: see `docs/wiring.txt`.

Presentation: `docs/Sleepy.pptx` (10 slides: features, how to use them, how they work).

## Phone control
Sleepy serves a phone page: live readings, room score, sleep score, 2-hour chart, AI analysis, light strip, screen brightness, sleep schedule, pomodoro, theme, clock sync and WiFi setup.
- **Home WiFi:** open `http://sleepy.local` (or the IP on the WIFI screen).
- **No WiFi for 15 s:** Sleepy opens a hotspot `Sleepy` (default password `sleepy1234`, change it on the page under Settings). Join it and the page pops up, or open `http://192.168.4.1`. It keeps retrying the saved network and closes the hotspot when it connects. You can pick a network and enter its password from the page.
- **PIN:** the page asks for the 6-digit PIN shown on Sleepy under Settings > MORE (tap it there to change it). 5 wrong tries lock it for 30 s.
- **Install:** "Add to Home Screen" gives it an icon and full-screen mode.

## Your PC
Three pages work with a Windows PC on the same WiFi. A small app in `pc/` does the work there; nothing is plugged in.

- **Macro deck:** 48 buttons on 4 layers. A button can press keys, type text, open an app or website, control music, lock the PC, run a command, do several steps in a row, or control Sleepy itself. Hold the volume buttons to keep going. The Mic and Mute buttons are red while the microphone or the sound is muted, also when something else muted it.
- **Now playing:** cover, title, artist, progress and volume for whatever Windows is playing (Spotify, YouTube in Chrome, any player), in any language. Tap to pause or skip, tap the bar to jump. The page opens by itself when something starts to play, and goes back to the page before after a minute of silence. It never interrupts Settings.
- **PC numbers:** up to 6 of CPU, GPU and RAM load, temperatures, FPS, ping, network speed, disk, battery, Claude usage and the room's own readings, as ring, bar, graph or plain number.
- **Windy:** while you talk to Windy, the voice assistant on the PC (a separate project), she takes over Sleepy's screen: her orb, what you said and what she answers. Tap to send her away.

**Set up:** double-click `pc/setup.bat` on the PC and type the PIN shown on Sleepy under Settings > MORE. Then choose the buttons and numbers on the phone page, in the PC tab. Two switches there turn off the page that opens by itself and Windy. You can open that page on the PC too, where **Record** picks up real key presses. More in [`pc/README.md`](pc/README.md).

**Safety:** the first time a new button wants to press keys, type, open or run something, the PC asks if that is allowed.

## Reminders
Add occasions on the phone page (Home > Reminders): text, date, time, repeat (once, daily, weekly, monthly, yearly) and how early to ring (at the time up to 1 week before). Sleepy keeps up to 16 and remembers them through restarts. When one is due, it beeps for a minute and shows the reminder until you tap the screen or tap the blue reminder pill at the top of the phone page. The next one is shown under the date on the clock page. One-time reminders delete themselves after they pass. Sleepy's screen can only show English letters, so other text appears there as "Reminder (see phone)".

## Scores
- **Room score (now):** temperature 40%, humidity 25%, CO2 35%. Ideal bands: 16-20 C, 40-60 %, under 800 ppm.
- **Sleep score:** the same, plus darkness (15%), averaged over the hourly log between bedtime and wake time of the latest night. It rates the room, not your sleep. The log keeps 48 hours in NVS.
- CO2 comes from the MQ135 and is only roughly calibrated.

## AI analysis
**Sleepy tab:** a full-page chat with Sleepy, the assistant. Every message sends a fresh snapshot of Sleepy's data (readings, scores, 7-day history, settings, reminders, light schedule, device status) along with your question. Sleepy can also propose changes: night light, light schedule, reminders, bedtime and wake-up, focus timer, screen, wake-up light and warnings. The page checks each change, shows exactly what will happen, and applies it only when you tap **Do it**. It cannot change the PIN, WiFi, hotspot password or clock, or reset Sleepy. It also sees the PC link and can fill macro buttons, pick the PC numbers, control the music and switch pages. The conversation is kept on the phone; **New chat** clears it.

**Light schedule** (Controls): switch the night light on or off at set times on chosen days (up to 8). A manual change holds until the next scheduled time. Times missed while Sleepy is off are skipped.

Three buttons: **Analyze my room**, **Predict tonight's score** (an estimate for tonight plus the steps and time needed to reach 90-100) and **Summarize my schedule** (your reminders, today and the coming days). The page sends the readings or reminders straight from your phone to Groq (key starts `gsk_`) or the Claude API (any other key) and shows the answer. Paste the key into the page once; it is stored only in that phone's browser, never on Sleepy. Use a key with a spend limit. Needs internet on the phone, so it won't work while the phone is only on the Sleepy hotspot without mobile data. The models are `GROQ_PREF` (preference list; the page uses the first one your Groq key can access) and `MODEL` at the top of the script in `dashboard/base.html`.


## Phone dashboard source

`web_ui.h` is generated. The page lives in `dashboard/`: `base.html` (markup, CSS, the page's own script and its `/api` calls) plus small layer scripts (tabs, icons, chart, plain wording, night light, light mode, Arabic). Edit those, then run:

```
python3 dashboard/build.py          # rewrites web_ui.h
python3 dashboard/build.py --html   # also writes dashboard/out.html to open in a browser
```

The button icons (from [Lucide](https://lucide.dev), see `docs/lucide-license.txt`) are in `dashboard/deck_icons.json`. After adding one at the end of that list, run `python3 dashboard/icons_tft.py` (needs `pip install resvg-py pillow`) to draw them for Sleepy's screen, then `build.py`.

Tabs: Home, Trends, Sleepy, PC, Controls, Settings. Language (English/Arabic), light/dark mode, °C/°F and 12/24 h are per phone (stored in the browser).
