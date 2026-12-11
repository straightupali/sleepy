# Sleepy

ESP32 smart environment monitor: 2.4" ILI9341 touch display, SHT3x, DS3231, MQ135, LDR, NeoPixel strip, buzzer.

Pages: Clock | Sensors | 2-hour chart | Settings (time, sleep schedule, pomodoro, light presets, themes and tones, WiFi).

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

## Phone control
Sleepy serves a phone page: live readings, room score, sleep score, 2-hour chart, AI analysis, light strip, screen brightness, sleep schedule, pomodoro, theme, clock sync and WiFi setup.
- **Home WiFi:** open `http://sleepy.local` (or the IP on the WIFI screen).
- **No WiFi for 15 s:** Sleepy opens a hotspot `Sleepy` (default password `sleepy1234`, change it on the page under Settings). Join it and the page pops up, or open `http://192.168.4.1`. It keeps retrying the saved network and closes the hotspot when it connects. You can pick a network and enter its password from the page.
- **PIN:** the page asks for the 6-digit PIN shown on Sleepy under Settings > MORE (tap it there to change it). 5 wrong tries lock it for 30 s.
- **Install:** "Add to Home Screen" gives it an icon and full-screen mode.

## Scores
- **Room score (now):** temperature 40%, humidity 25%, CO2 35%. Ideal bands: 16-20 C, 40-60 %, under 800 ppm.
- **Sleep score:** the same, plus darkness (15%), averaged over the hourly log between bedtime and wake time of the latest night. It rates the room, not your sleep. The log keeps 48 hours in NVS.
- CO2 comes from the MQ135 and is only roughly calibrated.

## AI analysis
The page sends the readings (no personal info) straight from your phone to Groq (key starts `gsk_`) or the Claude API (any other key) and shows the answer. Paste the key into the page once; it is stored only in that phone's browser, never on Sleepy. Use a key with a spend limit. Needs internet on the phone, so it won't work while the phone is only on the Sleepy hotspot without mobile data. The models are `GROQ_PREF` (preference list; the page uses the first one your Groq key can access) and `MODEL` at the top of the script in `dashboard/base.html`.


## Phone dashboard source

`web_ui.h` is generated. The page lives in `dashboard/`: `base.html` (markup, CSS, the page's own script and its `/api` calls) plus small layer scripts (tabs, icons, chart, plain wording, night light, light mode, Arabic). Edit those, then run:

```
python3 dashboard/build.py          # rewrites web_ui.h
python3 dashboard/build.py --html   # also writes dashboard/out.html to open in a browser
```

Tabs: Home, Trends, Controls, Settings. Language (English/Arabic), light/dark mode, °C/°F and 12/24 h are per phone (stored in the browser).
