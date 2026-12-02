# Sleepy

ESP32 environmental station — MQ135, SHT3x, DS3231, LDR, NeoPixel, 2.4" ILI9341 TFT + XPT2046 touch.

- **Sketch:** open `sleepy.ino` (Arduino IDE 2.3.9, ESP32 core 3.3.8). Pages live in `page_*.h`, shared state in `globals.h`.
- **TFT_eSPI:** replace the library's `User_Setup.h` with the one in this repo.
- **Wiring test:** uncomment `#define HARDWARE_TEST` in `sleepy.ino` (pins in `wiring_table.h` / `docs/wiring.txt`).
- **Touch calibration:** upload `calibration/calibration.ino`, copy the printed `calData` into `sleepy.ino` and `hardware_test.h`.
- **Libraries:** TFT_eSPI, Adafruit SHT31, RTClib, Adafruit NeoPixel.
