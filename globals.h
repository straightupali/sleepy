// ============================================================
//  globals.h
//  Shared objects, pins, constants, structs, helpers
// ============================================================

#ifndef GLOBALS_H
#define GLOBALS_H

#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// ── Pins ─────────────────────────────────────────────────────
#define PIN_MQ135        34
#define PIN_LDR          32
#define PIN_NEOPIXEL      4
#define PIN_TFT_BL       27
#define NEOPIXEL_COUNT    1

// ── PWM backlight ────────────────────────────────────────────
#define BL_FREQ        5000
#define BL_RESOLUTION     8

// ── Display ──────────────────────────────────────────────────
#define SCREEN_W        320
#define SCREEN_H        240

// ── Color palette (RGB565) ───────────────────────────────────
#define C_BLACK         0x0000
#define C_WHITE         0xFFFF
#define C_CYAN          0x07FF
#define C_TEAL          0x0438
#define C_DARK_TEAL     0x0220
#define C_GRAY          0x7BEF
#define C_DARK_GRAY     0x2945
#define C_GREEN         0x07E0
#define C_RED           0xF800
#define C_ORANGE        0xFD20
#define C_MAGENTA       0xF81F
#define C_YELLOW        0xFFE0
#define C_NAVY          0x000F
#define C_BG            C_BLACK
#define C_PRIMARY       C_CYAN
#define C_SECONDARY     C_TEAL
#define C_MUTED         C_GRAY
#define C_DIVIDER       C_DARK_GRAY

// ── Sensor unique colors ──────────────────────────────────────
#define C_TEMP          C_ORANGE
#define C_HUMIDITY      C_CYAN
#define C_AIR           C_MAGENTA
#define C_LIGHT         C_YELLOW

// ── Pages ────────────────────────────────────────────────────
#define PAGE_CLOCK      0
#define PAGE_SENSORS    1
#define PAGE_CHARTS     2
#define PAGE_SETTINGS   3
#define PAGE_COUNT      4

// ── Chart config ─────────────────────────────────────────────
#define CHART_POINTS    180
#define CHART_INTERVAL  60000

// ── Navigation arrows ────────────────────────────────────────
#define NAV_ARROW_W     44
#define NAV_ARROW_H     30
#define NAV_Y           (SCREEN_H - NAV_ARROW_H)

// ── Sensor data ──────────────────────────────────────────────
struct SensorData {
  float temperature;
  float humidity;
  float airQuality;
  float light;
  float rtcTemp;
  bool  sht31_ok;
  bool  rtc_ok;
};

// ── Chart buffers ────────────────────────────────────────────
struct ChartBuffers {
  float temperature[CHART_POINTS];
  float humidity[CHART_POINTS];
  float airQuality[CHART_POINTS];
  float light[CHART_POINTS];
  int   head;
  int   count;
};

// ── Settings ─────────────────────────────────────────────────
struct Settings {
  uint8_t  brightness;
  uint8_t  neoPixelBrightness;
  uint32_t neoPixelColor;
  bool     neoPixelEnabled;
  uint8_t  alarmHour;
  uint8_t  alarmMinute;
  bool     alarmEnabled;
  uint8_t  sleepHour;
  uint8_t  sleepMinute;
  uint8_t  wakeHour;
  uint8_t  wakeMinute;
  bool     sleepEnabled;
  char     wifiSSID[32];
  char     wifiPass[32];
  bool     tempUnitCelsius;
};

// ── Extern declarations ───────────────────────────────────────
extern TFT_eSPI          tft;
extern Adafruit_SHT31    sht31;
extern RTC_DS3231        rtc;
extern Adafruit_NeoPixel pixel;
extern SensorData        sensorData;
extern ChartBuffers      chartBuffers;
extern Settings          settings;
extern uint8_t           currentPage;
extern bool              needsRedraw;
extern uint8_t           settingsSubPage;

// ── Inline helpers ────────────────────────────────────────────
inline float mq135ToPpm(int raw) {
  return (raw * (3.3f / 4095.0f)) * 200.0f;
}

inline float adcToPercent(int raw) {
  return (raw / 4095.0f) * 100.0f;
}

inline float toFahrenheit(float c) {
  return (c * 9.0f / 5.0f) + 32.0f;
}

inline uint16_t aqColor(float ppm) {
  if (ppm < 200) return C_GREEN;
  if (ppm < 400) return C_ORANGE;
  return C_RED;
}

inline uint16_t humColor(float h) {
  return (h >= 30 && h <= 70) ? C_GREEN : C_ORANGE;
}

// ── Nav arrows + page dots ────────────────────────────────────
inline void drawNavArrows(uint8_t current) {
  tft.fillRect(0, NAV_Y, NAV_ARROW_W, NAV_ARROW_H, C_DARK_TEAL);
  tft.setTextColor(C_PRIMARY, C_DARK_TEAL);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("<", NAV_ARROW_W / 2, NAV_Y + NAV_ARROW_H / 2);

  tft.fillRect(SCREEN_W - NAV_ARROW_W, NAV_Y, NAV_ARROW_W, NAV_ARROW_H, C_DARK_TEAL);
  tft.setTextColor(C_PRIMARY, C_DARK_TEAL);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(">", SCREEN_W - NAV_ARROW_W / 2, NAV_Y + NAV_ARROW_H / 2);

  int dotSpacing = 16;
  int startX = (SCREEN_W - (PAGE_COUNT - 1) * dotSpacing) / 2;
  int dotY   = NAV_Y + NAV_ARROW_H / 2;
  tft.fillRect(NAV_ARROW_W, NAV_Y, SCREEN_W - NAV_ARROW_W * 2, NAV_ARROW_H, C_BG);
  for (int i = 0; i < PAGE_COUNT; i++) {
    if (i == current)
      tft.fillCircle(startX + i * dotSpacing, dotY, 3, C_PRIMARY);
    else
      tft.drawCircle(startX + i * dotSpacing, dotY, 3, C_MUTED);
  }
}

inline bool isTouchLeftArrow(uint16_t x, uint16_t y) {
  return (x < NAV_ARROW_W && y >= NAV_Y);
}

inline bool isTouchRightArrow(uint16_t x, uint16_t y) {
  return (x >= SCREEN_W - NAV_ARROW_W && y >= NAV_Y);
}

inline bool isTouchNavArrow(uint16_t x, uint16_t y) {
  return isTouchLeftArrow(x, y) || isTouchRightArrow(x, y);
}

inline void drawPageHeader(const char* title) {
  tft.fillRect(0, 0, SCREEN_W, 28, C_DARK_TEAL);
  tft.setTextColor(C_PRIMARY, C_DARK_TEAL);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(title, SCREEN_W / 2, 14);
}

#endif // GLOBALS_H
