/*
  Smart Environment Monitor  —  ESP32 + ILI9341 320x240
  Pages: Clock | Sensors | Chart | Macro deck | Now playing | PC stats | Settings  (PG_... in config.h)

  Modular layout (include order matters — globals.h must come first):
    config.h          pins, constants, calibration flags
    globals.h         objects, shared state, tables, prototypes
    ui.h              palette + shared drawing helpers
    sensors.h         sensor reads + 2h history sampling
    storage.h         NVS persistence (sleep / pomodoro / light)
    page_clock.h      page 0
    page_sensors.h    page 1
    page_chart.h      page 2
    page_settings.h   settings page (time / sleep / pomodoro / light)
    input.h           touch routing + page dispatch
    customize.h       themes + buzzer tones + Customize screen
    wifi_page.h       WiFi scan / on-screen keyboard / connect
    reminders.h       reminders from the phone: ring, show, NEXT line on the clock
    pc_link.h         WiFi link to the app in pc/: buttons out, media + PC numbers in
    page_deck.h       macro deck: 4 layers of 12 buttons
    page_media.h      now playing: cover, title, progress, controls
    page_pc.h         PC stats: up to 6 tiles of your choice
    page_windy.h      Windy, the voice assistant on the PC, while you talk to her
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
#include "pc_link.h"
#include "page_deck.h"
#include "page_media.h"
#include "page_pc.h"
#include "page_windy.h"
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
  deckLoad();
  tilesLoad();
  Serial.printf("web pin %s\n", webPin);
  applyTheme(currentTheme);
  applyLight();

  WiFi.mode(WIFI_STA);                       // auto-connect to saved network; modem sleep stays on, full power would warm the board and the room reading
  if (strlen(wifiSSID)) WiFi.begin(wifiSSID, wifiPass);

  webBegin();

  pushSample(); pcRoom(); lastSampleMs = millis();
  showPage();
}

void loop() {
  handleTouch();
  pcTick();
  webTick();

  unsigned long ms = millis();
  updateBacklight();
  if (ms - lastTouchMs > 3000) flushStorage();   // autosave once idle (no-op unless something changed)

  // history sampling (runs on every page)
  if (ms - lastSampleMs >= SAMPLE_MS) {
    pushSample(); lastSampleMs = ms; checkAlerts(); pcRoom();
    if (currentPage == PG_CHART && !covered()) drawChartPlot();
    if (currentPage == PG_PC && !covered()) pcTiles(false);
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
    if (currentPage == PG_SETTINGS && settingsView == 3 && !covered()) drawPomoAlert();
  }
  if (pomoRinging) playTone(alertTone);     // rings until a touch dismisses it

  mediaAuto();

  // per-page live refresh (not while a reminder or Windy covers the screen)
  if (covered()) {
    windyTick();
  } else if (currentPage == PG_CLOCK) {
    DateTime now = rtc.now();
    if (now.second() != lastSecond) { drawSeconds(now); lastSecond = now.second(); }
    if (now.minute() != lastMinute) { drawTime(now);    lastMinute = now.minute(); }
    int dow = now.dayOfTheWeek();
    if (dow != lastDay) { drawDate(now, dow); lastDay = dow; }
  } else if (currentPage == PG_SENSORS) {
    if (ms - lastSensorMs > 2000) { updateSensors(); lastSensorMs = ms; }
  } else if (currentPage == PG_DECK) {
    deckTick();
  } else if (currentPage == PG_MEDIA) {
    mediaTick();
  } else if (currentPage == PG_SETTINGS && settingsView == 3 && pomoActive && !pomoRinging) {
    int s = (int)((pomoEndMs - ms) / 1000);
    if (s != lastPomoSec) { pomoTick(); lastPomoSec = s; }
  }

  delay(currentPage == PG_DECK || currentPage == PG_MEDIA || windyOn ? 5 : 40);   // quick where buttons should feel instant, relaxed elsewhere
}
