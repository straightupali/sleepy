/*
  Smart Environment Monitor  —  ESP32 + ILI9341 320x240
  Page 0 Clock | 1 Sensors | 2 Chart | 3 Settings

  Modular layout (include order matters — globals.h must come first):
    config.h          pins, constants, calibration flags
    globals.h         objects, shared state, tables, prototypes
    ui.h              palette + shared drawing helpers
    sensors.h         sensor reads + 2h history sampling
    storage.h         NVS persistence (sleep / pomodoro / light)
    page_clock.h      page 0
    page_sensors.h    page 1
    page_chart.h      page 2
    page_settings.h   page 3 (time / sleep / pomodoro / light)
    input.h           touch routing + page dispatch
    customize.h       themes + buzzer tones + Customize screen
    wifi_page.h       WiFi scan / on-screen keyboard / connect
    reminders.h       reminders from the phone: ring, show, NEXT line on the clock
    web_server.h      phone control (web page + API), hotspot fallback; web_ui.h = the page
    calibrate.h       optional touch + MQ135 calibration

  Libs: TFT_eSPI, RTClib, Adafruit SHT31, Adafruit NeoPixel (+ BusIO)
*/

#include "config.h"
#include "globals.h"
#include "ui.h"
#include "sensors.h"
#include "storage.h"
#include "page_clock.h"
#include "page_sensors.h"
#include "page_chart.h"
#include "page_settings.h"
#include "input.h"
#include "customize.h"
#include "wifi_page.h"
#include "scores.h"
#include "automations.h"
#include "reminders.h"
#include "web_server.h"
#include "calibrate.h"

void setup() {
  Serial.begin(115200);
  ledcAttach(TFT_BL, 5000, 8); ledcWrite(TFT_BL, 255);   // PWM backlight
  pinMode(BUZZER, OUTPUT); digitalWrite(BUZZER, LOW);

  Wire.begin(21, 22);
  analogSetAttenuation(ADC_11db);

  tft.init(); tft.setRotation(3); tft.setTouch(calData);
  strip.begin(); strip.show();

  initPalette();

  if (!rtc.begin()) fatal("DS3231 not found");
  if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  if (!sht.begin(0x44)) Serial.println("SHT3x not found");

#ifdef RUN_TOUCH_CAL
  touchCalibrate();
#endif
#ifdef RUN_MQ_CAL
  mqCalibrate();
#endif

  loadSettings();
  if (!webPin[0]) newWebPin();
  logLoad();
  remLoad();
  lschLoad();
  Serial.printf("web pin %s\n", webPin);
  applyTheme(currentTheme);
  applyLight();

  WiFi.mode(WIFI_STA);                       // auto-connect to saved network
  if (strlen(wifiSSID)) WiFi.begin(wifiSSID, wifiPass);

  webBegin();

  pushSample(); lastSampleMs = millis();
  showPage();
}

void loop() {
  handleTouch();
  webTick();

  unsigned long ms = millis();
  updateBacklight();
  if (ms - lastTouchMs > 3000) flushStorage();   // autosave once idle (no-op unless something changed)

  // history sampling (runs on every page)
  if (ms - lastSampleMs >= SAMPLE_MS) {
    pushSample(); lastSampleMs = ms; checkAlerts();
    if (currentPage == 2 && !remShow) drawChartPlot();
  }

  // sleep-schedule chimes (1 Hz check)
  if (ms - lastClkChk >= 1000) {
    lastClkChk = ms;
    DateTime n = rtc.now();
    wakeLightTick(n);
    remTick(n);
    lschTick(n);
    if (schedOn && n.hour() == wakeH && n.minute() == wakeM) {
      if (!wakeFired) { playTone(alertTone); wakeFired = true; }
    } else wakeFired = false;
    if (schedOn && n.hour() == bedH && n.minute() == bedM) {
      if (!bedFired) { playTone(TONE_SOFT); bedFired = true; }   // gentle bedtime cue
    } else bedFired = false;
  }
  if (pomoActive && !pomoRinging && ms >= pomoEndMs) {
    pomoRinging = true;
    if (currentPage == 3 && settingsView == 3 && !remShow) drawPomoAlert();
  }
  if (pomoRinging) playTone(alertTone);     // rings until a touch dismisses it

  // per-page live refresh (not while a reminder covers the screen)
  if (remShow) {
  } else if (currentPage == 0) {
    DateTime now = rtc.now();
    if (now.second() != lastSecond) { drawSeconds(now); lastSecond = now.second(); }
    if (now.minute() != lastMinute) { drawTime(now);    lastMinute = now.minute(); }
    int dow = now.dayOfTheWeek();
    if (dow != lastDay) { drawDate(now, dow); lastDay = dow; }
  } else if (currentPage == 1) {
    if (ms - lastSensorMs > 2000) { updateSensors(); lastSensorMs = ms; }
  } else if (currentPage == 3 && settingsView == 3 && pomoActive && !pomoRinging) {
    int s = (int)((pomoEndMs - ms) / 1000);
    if (s != lastPomoSec) { pomoTick(); lastPomoSec = s; }
  }

  delay(40);
}
