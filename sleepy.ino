// ============================================================
//  sleepy.ino
//  ESP32 Environmental Station — Sleepy
//  Arduino IDE 2.3.9  |  ESP32 Core 3.3.8
// ============================================================

#include "globals.h"
#include "page_clock.h"
#include "page_sensors.h"
#include "page_charts.h"
#include "page_settings.h"

// Uncomment to run hardware test instead of main app
// #define HARDWARE_TEST
#ifdef HARDWARE_TEST
#include "hardware_test.h"
#endif

// ── Global definitions ────────────────────────────────────────
TFT_eSPI          tft;
Adafruit_SHT31    sht31;
RTC_DS3231        rtc;
Adafruit_NeoPixel pixel(NEOPIXEL_COUNT, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
SensorData        sensorData;
ChartBuffers      chartBuffers;
Settings          settings;
uint8_t           currentPage     = PAGE_CLOCK;
bool              needsRedraw     = true;
uint8_t           settingsSubPage = SETTINGS_MENU;

// ── Timing ───────────────────────────────────────────────────
uint32_t lastSensorRead  = 0;
uint32_t lastChartSample = 0;
uint32_t lastClockTick   = 0;
DateTime prevDateTime;

// ── Default settings ─────────────────────────────────────────
void loadDefaultSettings() {
  settings.brightness          = 200;
  settings.neoPixelBrightness  = 80;
  settings.neoPixelColor       = 0x0000FF;
  settings.neoPixelEnabled     = false;
  settings.alarmHour           = 7;
  settings.alarmMinute         = 0;
  settings.alarmEnabled        = false;
  settings.sleepHour           = 23;
  settings.sleepMinute         = 0;
  settings.wakeHour            = 7;
  settings.wakeMinute          = 0;
  settings.sleepEnabled        = false;
  settings.wifiSSID[0]         = '\0';
  settings.wifiPass[0]         = '\0';
  settings.tempUnitCelsius     = true;
  memset(&chartBuffers, 0, sizeof(chartBuffers));
}

// ── Sensor reads ─────────────────────────────────────────────
void readSensors() {
  sensorData.temperature = sht31.readTemperature();
  sensorData.humidity    = sht31.readHumidity();
  sensorData.airQuality  = mq135ToPpm(analogRead(PIN_MQ135));
  sensorData.light       = adcToPercent(analogRead(PIN_LDR));
  sensorData.rtcTemp     = sensorData.rtc_ok ? rtc.getTemperature() : 0;
}

void sampleChartData() {
  int i = chartBuffers.head;
  chartBuffers.temperature[i] = isnan(sensorData.temperature) ? 0 : sensorData.temperature;
  chartBuffers.humidity[i]    = isnan(sensorData.humidity)    ? 0 : sensorData.humidity;
  chartBuffers.airQuality[i]  = sensorData.airQuality;
  chartBuffers.light[i]       = sensorData.light;
  chartBuffers.head  = (i + 1) % CHART_POINTS;
  if (chartBuffers.count < CHART_POINTS) chartBuffers.count++;
}

// ── Page navigation ──────────────────────────────────────────
void goToPage(uint8_t page) {
  currentPage     = page % PAGE_COUNT;
  settingsSubPage = SETTINGS_MENU;
  needsRedraw     = true;
}

void drawCurrentPage() {
  DateTime now = rtc.now();
  switch (currentPage) {
    case PAGE_CLOCK:    drawClockPage(now);          break;
    case PAGE_SENSORS:  drawSensorsPage(sensorData);  break;
    case PAGE_CHARTS:   drawChartsPage();             break;
    case PAGE_SETTINGS: drawSettingsPage();           break;
  }
  needsRedraw = false;
}

// ── Touch handler ────────────────────────────────────────────
void handleTouch() {
  uint16_t tx, ty;
  if (!tft.getTouch(&tx, &ty)) return;

  // Settings: route internally unless nav arrow
  if (currentPage == PAGE_SETTINGS) {
    if (handleSettingsTouch(tx, ty)) { delay(200); return; }
  }

  // Nav arrows — page navigation only
  if (isTouchLeftArrow(tx, ty)) {
    goToPage((currentPage - 1 + PAGE_COUNT) % PAGE_COUNT);
  } else if (isTouchRightArrow(tx, ty)) {
    goToPage((currentPage + 1) % PAGE_COUNT);
  }

  delay(200);
}

// ── Alarm ────────────────────────────────────────────────────
void checkAlarm(DateTime now) {
  if (!settings.alarmEnabled) return;
  if (now.hour()   == settings.alarmHour   &&
      now.minute() == settings.alarmMinute &&
      now.second() == 0) {
    for (int i = 0; i < 5; i++) {
      pixel.setPixelColor(0, pixel.Color(255, 0, 0));
      pixel.show(); delay(300);
      pixel.clear();
      pixel.show(); delay(300);
    }
  }
}

// ── Sleep schedule ───────────────────────────────────────────
void checkSleepSchedule(DateTime now) {
  if (!settings.sleepEnabled) return;
  if (now.hour() == settings.sleepHour &&
      now.minute() == settings.sleepMinute && now.second() == 0) {
    ledcWrite(PIN_TFT_BL, 0);
    pixel.clear(); pixel.show();
  }
  if (now.hour() == settings.wakeHour &&
      now.minute() == settings.wakeMinute && now.second() == 0) {
    ledcWrite(PIN_TFT_BL, settings.brightness);
    needsRedraw = true;
  }
}

// ── Setup ────────────────────────────────────────────────────
void setup() {
#ifdef HARDWARE_TEST
  HARDWARE_TEST_SETUP(); return;
#endif

  Serial.begin(115200);
  loadDefaultSettings();

  // Backlight — ESP32 core v3.x API
  ledcAttach(PIN_TFT_BL, BL_FREQ, BL_RESOLUTION);
  ledcWrite(PIN_TFT_BL, settings.brightness);

  // TFT
  tft.init();
  tft.setRotation(3);
  uint16_t calData[5] = { 698, 895, 2968, 248, 6 };   // from calibration sketch
  tft.setTouch(calData);
  tft.fillScreen(C_BG);

  // Boot splash
  tft.setTextColor(C_PRIMARY, C_BG);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SLEEPY", SCREEN_W / 2, SCREEN_H / 2 - 14);
  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.drawString("ESP32 Environmental Station", SCREEN_W / 2, SCREEN_H / 2 + 10);
  tft.drawString("Starting up...", SCREEN_W / 2, SCREEN_H / 2 + 26);

  // I2C
  Wire.begin(21, 22);
  sensorData.sht31_ok = sht31.begin(0x44);
  sensorData.rtc_ok   = rtc.begin();
  if (sensorData.rtc_ok && rtc.lostPower())
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  pinMode(PIN_MQ135, INPUT);
  pinMode(PIN_LDR,   INPUT);

  // NeoPixel
  pixel.begin();
  pixel.setBrightness(settings.neoPixelBrightness);
  pixel.clear();
  pixel.show();

  readSensors();
  prevDateTime = rtc.now();

  delay(1200);
  needsRedraw = true;
}

// ── Loop ─────────────────────────────────────────────────────
void loop() {
#ifdef HARDWARE_TEST
  HARDWARE_TEST_LOOP(); return;
#endif

  uint32_t now = millis();

  handleTouch();

  // Clock tick every second
  if (now - lastClockTick >= 1000) {
    lastClockTick = now;
    DateTime dt = rtc.now();
    if (currentPage == PAGE_CLOCK) {
      if (needsRedraw) drawClockPage(dt);
      else             updateClockPage(dt, prevDateTime);
    }
    checkAlarm(dt);
    checkSleepSchedule(dt);
    prevDateTime = dt;
  }

  // Sensor read every 2 seconds
  if (now - lastSensorRead >= 2000) {
    lastSensorRead = now;
    readSensors();
    if (currentPage == PAGE_SENSORS) {
      if (needsRedraw) drawSensorsPage(sensorData);
      else             updateSensorsPage(sensorData);
    }
    if (currentPage == PAGE_CHARTS) {
      updateChartsPage();
    }
  }

  // Chart sample every 1 minute
  if (now - lastChartSample >= CHART_INTERVAL) {
    lastChartSample = now;
    sampleChartData();
  }

  if (needsRedraw) drawCurrentPage();
}
