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
