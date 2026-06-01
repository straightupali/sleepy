// ============================================================
//  wiring_test.h
//  Full wiring test for:
//    - SHT3x  (temp & humidity)
//    - DS3231 (RTC)
//    - MQ135  (air quality)
//    - LDR    (light intensity)
//    - NeoPixel (RGB blink)
//    - ILI9341 TFT (display + touch quadrants)
//
//  HOW TO USE:
//    1. In your main .ino add:  #define HARDWARE_TEST
//    2. Include this file:      #include "hardware_test.h"
//    3. In setup() add:         HARDWARE_TEST_SETUP();
//    4. In loop() add:          HARDWARE_TEST_LOOP();

// so your .ino file should look like this:
// #define HARDWARE_TEST
// #include "hardware_test.h"

// void setup() {
//   HARDWARE_TEST_SETUP();
// }

// void loop() {
//   HARDWARE_TEST_LOOP();
// }

//    5. Flash and open Serial Monitor at 115200 baud
//    6. Comment out #define WIRING_TEST when done
// ============================================================

#ifndef HARDWARE_TEST_H
#define HARDWARE_TEST_H

#ifdef WIRING_TEST

#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// ── Pins ─────────────────────────────────────────────────────
#define WT_MQ135_PIN       34
#define WT_LDR_PIN         32
#define WT_NEOPIXEL_PIN     4
#define WT_NEOPIXEL_COUNT   1
#define WT_TFT_BL_PIN      27

// ── Objects ──────────────────────────────────────────────────
Adafruit_SHT31    wt_sht31;
RTC_DS3231        wt_rtc;
Adafruit_NeoPixel wt_pixel(WT_NEOPIXEL_COUNT, WT_NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
TFT_eSPI          wt_tft = TFT_eSPI();

// ── State ────────────────────────────────────────────────────
enum WT_PixelColor { WT_RED, WT_GREEN, WT_BLUE };
WT_PixelColor wt_currentColor    = WT_RED;
uint32_t      wt_lastPixelChange = 0;
uint32_t      wt_lastSensorRead  = 0;
uint32_t      wt_touchDisplayEnd = 0;
String        wt_lastTouched     = "";

const uint16_t WT_PIXEL_INTERVAL  = 600;
const uint16_t WT_SENSOR_INTERVAL = 2000;
const uint16_t WT_TOUCH_MS        = 2000;

// ── Status flags ─────────────────────────────────────────────
bool wt_sht31_ok  = false;
bool wt_rtc_ok    = false;

// ── Colors ───────────────────────────────────────────────────
#define WT_C_BG     TFT_BLACK
#define WT_C_TITLE  TFT_CYAN
#define WT_C_LABEL  0x7BEF
#define WT_C_VALUE  TFT_WHITE
#define WT_C_GOOD   TFT_GREEN
#define WT_C_WARN   TFT_ORANGE
#define WT_C_FAIL   TFT_RED
#define WT_C_LINE   0x2945

const char* WT_DAYS[] = {
  "Sunday","Monday","Tuesday","Wednesday",
  "Thursday","Friday","Saturday"
};

// ── Helpers ──────────────────────────────────────────────────
float wt_mq135ToPpm(int raw) {
  return (raw * (3.3f / 4095.0f)) * 200.0f;
}

float wt_adcToPercent(int raw) {
  return (raw / 4095.0f) * 100.0f;
}

String wt_getQuadrant(uint16_t x, uint16_t y) {
  bool left = (x < 160);
  bool top  = (y < 120);
  if (top  &&  left) return "Top Left";
  if (top  && !left) return "Top Right";
  if (!top &&  left) return "Bottom Left";
  return "Bottom Right";
}

uint16_t wt_aqColor(float ppm) {
  if (ppm < 200) return WT_C_GOOD;
  if (ppm < 400) return WT_C_WARN;
  return WT_C_FAIL;
}

uint16_t wt_humColor(float h) {
  return (h >= 30 && h <= 70) ? WT_C_GOOD : WT_C_WARN;
}

// ── TFT draw functions ───────────────────────────────────────
void wt_drawHeader() {
  wt_tft.fillRect(0, 0, 320, 36, TFT_NAVY);
  wt_tft.setTextColor(WT_C_TITLE, TFT_NAVY);
  wt_tft.setTextSize(2);
  wt_tft.setTextDatum(MC_DATUM);
  wt_tft.drawString("Wiring Test", 160, 18);
}

void wt_drawRow(int y, int rowH,
                const char* label,
                float value, int decimals,
                const char* unit,
                uint16_t valueColor = WT_C_VALUE) {

  int midY = y + rowH / 2;
  wt_tft.fillRect(0, y, 320, rowH, WT_C_BG);

  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(ML_DATUM);
  wt_tft.drawString(label, 8, midY);

  wt_tft.setTextColor(valueColor, WT_C_BG);
  wt_tft.setTextSize(2);
  wt_tft.setTextDatum(MR_DATUM);

  char buf[16];
  if      (decimals == 0) snprintf(buf, sizeof(buf), "%.0f", value);
  else if (decimals == 1) snprintf(buf, sizeof(buf), "%.1f", value);
  else                    snprintf(buf, sizeof(buf), "%.2f", value);
  wt_tft.drawString(buf, 270, midY);

  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(ML_DATUM);
  wt_tft.drawString(unit, 275, midY);

  wt_tft.drawFastHLine(0, y + rowH - 1, 320, WT_C_LINE);
}

void wt_drawStatusRow(int y, int rowH, const char* label, bool ok) {
  int midY = y + rowH / 2;
  wt_tft.fillRect(0, y, 320, rowH, WT_C_BG);

  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(ML_DATUM);
  wt_tft.drawString(label, 8, midY);

  wt_tft.setTextColor(ok ? WT_C_GOOD : WT_C_FAIL, WT_C_BG);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(MR_DATUM);
  wt_tft.drawString(ok ? "OK" : "FAILED", 312, midY);

  wt_tft.drawFastHLine(0, y + rowH - 1, 320, WT_C_LINE);
}

void wt_drawTimeBar(DateTime dt) {
  char buf[40];
  snprintf(buf, sizeof(buf), "%s  %02d:%02d:%02d  %02d/%02d/%04d",
           WT_DAYS[dt.dayOfTheWeek()],
           dt.hour(), dt.minute(), dt.second(),
           dt.day(), dt.month(), dt.year());

  wt_tft.fillRect(0, 220, 320, 20, 0x1082);
  wt_tft.setTextColor(WT_C_LABEL, 0x1082);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(MC_DATUM);
  wt_tft.drawString(buf, 160, 230);
}

void wt_drawTouchBar(String quadrant) {
  wt_tft.fillRect(0, 220, 320, 20, TFT_DARKGREEN);
  wt_tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(MC_DATUM);
  String msg = "Touched: " + quadrant;
  wt_tft.drawString(msg.c_str(), 160, 230);
}

// ── Boot status screen ───────────────────────────────────────
// Shows pass/fail for each sensor before entering the main loop
void wt_drawBootScreen() {
  wt_tft.fillScreen(WT_C_BG);
  wt_tft.fillRect(0, 0, 320, 36, TFT_NAVY);
  wt_tft.setTextColor(WT_C_TITLE, TFT_NAVY);
  wt_tft.setTextSize(2);
  wt_tft.setTextDatum(MC_DATUM);
  wt_tft.drawString("Wiring Test", 160, 18);

  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.setTextSize(1);
  wt_tft.setTextDatum(ML_DATUM);
  wt_tft.drawString("Checking sensors...", 8, 55);

  int y = 75;
  const int rh = 28;

  wt_drawStatusRow(y,      rh, "SHT3x  (0x44)",  wt_sht31_ok);
  wt_drawStatusRow(y + rh, rh, "DS3231 (0x68)",  wt_rtc_ok);

  // MQ135 and LDR are always analog — just check they're not stuck at 0
  int mq = analogRead(WT_MQ135_PIN);
  int ldr = analogRead(WT_LDR_PIN);
  wt_drawStatusRow(y + rh*2, rh, "MQ135  (GPIO 34)", mq > 0);
  wt_drawStatusRow(y + rh*3, rh, "LDR    (GPIO 32)", ldr > 0);

  // NeoPixel — flash all 3 colors as visual confirmation
  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.drawString("NeoPixel — watch for RGB blink", 8, y + rh*4 + 14);

  wt_pixel.setPixelColor(0, wt_pixel.Color(255, 0, 0)); wt_pixel.show(); delay(400);
  wt_pixel.setPixelColor(0, wt_pixel.Color(0, 255, 0)); wt_pixel.show(); delay(400);
  wt_pixel.setPixelColor(0, wt_pixel.Color(0, 0, 255)); wt_pixel.show(); delay(400);
  wt_pixel.clear(); wt_pixel.show();

  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG);
  wt_tft.drawString("Touch screen to test quadrants", 8, y + rh*4 + 28);

  delay(2500);  // let user read the boot screen

  // Switch to main test screen
  wt_tft.fillScreen(WT_C_BG);
  wt_drawHeader();
}

// ── Setup ────────────────────────────────────────────────────
#define WIRING_TEST_SETUP() do { \
  Serial.begin(115200); \
  \
  ledcAttach(WT_TFT_BL_PIN, 5000, 8); \
  ledcWrite(WT_TFT_BL_PIN, 200); \
  \
  wt_tft.init(); \
  wt_tft.setRotation(1); \
  wt_tft.fillScreen(WT_C_BG); \
  wt_tft.setTextColor(WT_C_TITLE, WT_C_BG); \
  wt_tft.setTextSize(2); \
  wt_tft.setTextDatum(MC_DATUM); \
  wt_tft.drawString("Wiring Test", 160, 100); \
  wt_tft.setTextSize(1); \
  wt_tft.setTextColor(WT_C_LABEL, WT_C_BG); \
  wt_tft.drawString("Initializing...", 160, 130); \
  \
  Wire.begin(21, 22); \
  wt_sht31_ok = wt_sht31.begin(0x44); \
  wt_rtc_ok   = wt_rtc.begin(); \
  if (wt_rtc_ok && wt_rtc.lostPower()) \
    wt_rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); \
  \
  pinMode(WT_MQ135_PIN, INPUT); \
  pinMode(WT_LDR_PIN,   INPUT); \
  \
  wt_pixel.begin(); \
  wt_pixel.setBrightness(80); \
  wt_pixel.clear(); \
  wt_pixel.show(); \
  \
  wt_drawBootScreen(); \
  \
  Serial.println("========================================="); \
  Serial.println("         ESP32 Wiring Test               "); \
  Serial.println("========================================="); \
  Serial.print("SHT3x  : "); Serial.println(wt_sht31_ok ? "OK" : "FAILED"); \
  Serial.print("DS3231 : "); Serial.println(wt_rtc_ok   ? "OK" : "FAILED"); \
  Serial.println("-----------------------------------------"); \
} while(0)

// ── Loop ─────────────────────────────────────────────────────
#define WIRING_TEST_LOOP() do { \
  uint32_t now = millis(); \
  \
  /* NeoPixel cycling */ \
  if (now - wt_lastPixelChange >= WT_PIXEL_INTERVAL) { \
    wt_lastPixelChange = now; \
    switch (wt_currentColor) { \
      case WT_RED:   wt_pixel.setPixelColor(0, wt_pixel.Color(255,0,0)); wt_currentColor = WT_GREEN; break; \
      case WT_GREEN: wt_pixel.setPixelColor(0, wt_pixel.Color(0,255,0)); wt_currentColor = WT_BLUE;  break; \
      case WT_BLUE:  wt_pixel.setPixelColor(0, wt_pixel.Color(0,0,255)); wt_currentColor = WT_RED;   break; \
    } \
    wt_pixel.show(); \
  } \
  \
  /* Touch */ \
  uint16_t tx, ty; \
  if (wt_tft.getTouch(&tx, &ty)) { \
    String quad = wt_getQuadrant(tx, ty); \
    if (quad != wt_lastTouched) { \
      wt_lastTouched = quad; \
      Serial.print("Touched: "); Serial.println(quad); \
    } \
    wt_touchDisplayEnd = now + WT_TOUCH_MS; \
    wt_drawTouchBar(quad); \
  } \
  if (wt_lastTouched != "" && now >= wt_touchDisplayEnd) { \
    wt_lastTouched = ""; \
    if (wt_rtc_ok) wt_drawTimeBar(wt_rtc.now()); \
  } \
  \
  /* Sensor reads */ \
  if (now - wt_lastSensorRead >= WT_SENSOR_INTERVAL) { \
    wt_lastSensorRead = now; \
    float temp     = wt_sht31.readTemperature(); \
    float hum      = wt_sht31.readHumidity(); \
    int   mq135Raw = analogRead(WT_MQ135_PIN); \
    float mq135ppm = wt_mq135ToPpm(mq135Raw); \
    int   ldrRaw   = analogRead(WT_LDR_PIN); \
    float ldrPct   = wt_adcToPercent(ldrRaw); \
    float rtcTemp  = wt_rtc_ok ? wt_rtc.getTemperature() : 0; \
    \
    wt_drawRow(40,  36, "Temperature", isnan(temp)?0:temp, 1, "C",   isnan(temp)?WT_C_FAIL:WT_C_VALUE); \
    wt_drawRow(76,  36, "Humidity",    isnan(hum)?0:hum,   1, "%RH", isnan(hum)?WT_C_FAIL:wt_humColor(hum)); \
    wt_drawRow(112, 36, "Air Quality", mq135ppm, 0, "ppm", wt_aqColor(mq135ppm)); \
    wt_drawRow(148, 36, "Light",       ldrPct,   1, "%",   WT_C_VALUE); \
    wt_drawRow(184, 36, "RTC Temp",    rtcTemp,  2, "C",   WT_C_LABEL); \
    \
    if (wt_lastTouched == "" && wt_rtc_ok) wt_drawTimeBar(wt_rtc.now()); \
    \
    Serial.printf("Temp: %.1f C | Hum: %.1f%% | AQ: %.0f ppm | Light: %.1f%% | RTC: %.2f C\n", \
                  temp, hum, mq135ppm, ldrPct, rtcTemp); \
  } \
} while(0)

#endif  // HARDWARE_TEST_H
#endif  // HARDWARE_TEST_H