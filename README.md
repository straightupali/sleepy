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
Sleepy serves a small control page (readings, light strip, screen brightness, sleep schedule, pomodoro, theme, set clock).
- On your home WiFi: open `http://sleepy.local` (or the IP on the WIFI screen).
- No WiFi for 15 s: Sleepy opens a hotspot `Sleepy` (password in `web_server.h`, default `sleepy1234`). Join it and the page pops up, or open `http://192.168.4.1`. It keeps retrying the saved network and closes the hotspot when it connects.
- Add the page to your phone's home screen to use it like an app.
