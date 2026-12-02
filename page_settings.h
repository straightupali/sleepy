// ============================================================
//  page_settings.h
//  Settings menu + sub-pages
//  Nav arrows handle page navigation — not intercepted here
//  Back button (bottom-left) returns to menu from sub-pages
// ============================================================

#ifndef PAGE_SETTINGS_H
#define PAGE_SETTINGS_H

#include "globals.h"

// ── Sub-page IDs ─────────────────────────────────────────────
#define SETTINGS_MENU       0
#define SETTINGS_TIME       1
#define SETTINGS_ALARM      2
#define SETTINGS_SLEEP      3
#define SETTINGS_BRIGHTNESS 4
#define SETTINGS_NEOPIXEL   5
#define SETTINGS_WIFI       6

extern uint8_t settingsSubPage;

const char* SETTINGS_ITEMS[] = {
  "Set Time & Date",
  "Alarms",
  "Sleep Schedule",
  "Brightness",
  "NeoPixel",
  "WiFi Credentials"
};
const uint8_t SETTINGS_ITEM_COUNT = 6;
const int S_ITEM_H     = 30;
const int S_ITEM_START = 30;

// ── Shared UI helpers ────────────────────────────────────────

void drawSubPageHeader(const char* title) {
  tft.fillRect(0, 0, SCREEN_W, 26, 0x0A18);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(title, SCREEN_W / 2, 13);
}

void drawBackButton() {
  tft.fillRect(0, NAV_Y, NAV_ARROW_W, NAV_ARROW_H, 0x0A18);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("BCK", NAV_ARROW_W / 2, NAV_Y + NAV_ARROW_H / 2);
  tft.fillRect(NAV_ARROW_W, NAV_Y, SCREEN_W - NAV_ARROW_W * 2, NAV_ARROW_H, C_BG);
  tft.fillRect(SCREEN_W - NAV_ARROW_W, NAV_Y, NAV_ARROW_W, NAV_ARROW_H, C_BG);
}

void drawSaveButton() {
  tft.fillRect(SCREEN_W - NAV_ARROW_W, NAV_Y, NAV_ARROW_W, NAV_ARROW_H, 0x0438);
  tft.setTextColor(C_PRIMARY, 0x0438);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SAV", SCREEN_W - NAV_ARROW_W / 2, NAV_Y + NAV_ARROW_H / 2);
}

bool isTouchOnBack(uint16_t x, uint16_t y) {
  return (x < NAV_ARROW_W && y >= NAV_Y);
}

bool isTouchOnSave(uint16_t x, uint16_t y) {
  return (x >= SCREEN_W - NAV_ARROW_W && y >= NAV_Y);
}

void drawAdjustRow(int y, const char* label, int value, const char* unit) {
  tft.fillRect(0, y, SCREEN_W, 32, C_BG);

  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(label, 10, y + 16);

  tft.fillRoundRect(148, y + 4, 32, 24, 4, 0x0A18);
  tft.drawRoundRect(148, y + 4, 32, 24, 4, 0x1428);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("-", 164, y + 16);

  char buf[20];
  snprintf(buf, sizeof(buf), "%d%s", value, unit);
  tft.setTextColor(C_WHITE, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(buf, 222, y + 16);

  tft.fillRoundRect(278, y + 4, 32, 24, 4, 0x0A18);
  tft.drawRoundRect(278, y + 4, 32, 24, 4, 0x1428);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("+", 294, y + 16);

  tft.drawFastHLine(0, y + 31, SCREEN_W, C_DIVIDER);
}

int getAdjustTouch(uint16_t tx, uint16_t ty, int rowY) {
  if (ty >= rowY + 4 && ty <= rowY + 28) {
    if (tx >= 148 && tx <= 180) return -1;
    if (tx >= 278 && tx <= 310) return  1;
  }
  return 0;
}

void drawToggle(int x, int y, bool state) {
  uint16_t bg = state ? 0x0438 : C_DARK_GRAY;
  tft.fillRoundRect(x, y, 56, 22, 11, bg);
  tft.setTextColor(state ? C_PRIMARY : C_MUTED, bg);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(state ? "ON" : "OFF", x + 28, y + 11);
}

// ── Settings menu ────────────────────────────────────────────
void drawSettingsMenu() {
  tft.fillScreen(C_BG);

  tft.fillRect(0, 0, SCREEN_W, 26, 0x0A18);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("SETTINGS", SCREEN_W / 2, 13);

  for (int i = 0; i < SETTINGS_ITEM_COUNT; i++) {
    int y = S_ITEM_START + i * S_ITEM_H;
    tft.fillRoundRect(10, y + 2, SCREEN_W - 20, S_ITEM_H - 4, 4, 0x0D1515);
    tft.drawRoundRect(10, y + 2, SCREEN_W - 20, S_ITEM_H - 4, 4, 0x0F6E);
    tft.setTextColor(0xC0D0, C_BG);
    tft.setTextSize(1);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(SETTINGS_ITEMS[i], 22, y + S_ITEM_H / 2);
    tft.setTextColor(0x0F6E, C_BG);
    tft.setTextDatum(MR_DATUM);
    tft.drawString(">", SCREEN_W - 18, y + S_ITEM_H / 2);
  }

  drawNavArrows(PAGE_SETTINGS);
}

// ── Set Time ─────────────────────────────────────────────────
int8_t  st_hour = 0, st_minute = 0, st_second = 0;
int16_t st_day  = 1, st_month  = 1, st_year   = 2024;

void drawSetTimePage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("SET TIME & DATE");
  drawAdjustRow(30,  "Hour",   st_hour,   "h");
  drawAdjustRow(62,  "Minute", st_minute, "m");
  drawAdjustRow(94,  "Second", st_second, "s");
  drawAdjustRow(126, "Day",    st_day,    "");
  drawAdjustRow(158, "Month",  st_month,  "");
  drawBackButton();
  drawSaveButton();
}

void handleSetTimeTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  if (isTouchOnSave(x, y)) {
    rtc.adjust(DateTime(st_year, st_month, st_day,
                        st_hour, st_minute, st_second));
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  st_hour   = constrain(st_hour   + getAdjustTouch(x,y,30),  0, 23);
  st_minute = constrain(st_minute + getAdjustTouch(x,y,62),  0, 59);
  st_second = constrain(st_second + getAdjustTouch(x,y,94),  0, 59);
  st_day    = constrain(st_day    + getAdjustTouch(x,y,126), 1, 31);
  st_month  = constrain(st_month  + getAdjustTouch(x,y,158), 1, 12);
  drawSetTimePage();
}

// ── Alarm ────────────────────────────────────────────────────
void drawAlarmPage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("ALARM");
  drawAdjustRow(30, "Hour",   settings.alarmHour,   "h");
  drawAdjustRow(62, "Minute", settings.alarmMinute, "m");

  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("Alarm Enabled", 10, 108);
  drawToggle(250, 97, settings.alarmEnabled);
  tft.drawFastHLine(0, 122, SCREEN_W, C_DIVIDER);

  drawBackButton();
}

void handleAlarmTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  settings.alarmHour   = constrain(settings.alarmHour   + getAdjustTouch(x,y,30), 0, 23);
  settings.alarmMinute = constrain(settings.alarmMinute + getAdjustTouch(x,y,62), 0, 59);
  if (y >= 97 && y <= 119 && x >= 250)
    settings.alarmEnabled = !settings.alarmEnabled;
  drawAlarmPage();
}

// ── Sleep ────────────────────────────────────────────────────
void drawSleepPage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("SLEEP SCHEDULE");
  drawAdjustRow(30,  "Sleep Hour",   settings.sleepHour,   "h");
  drawAdjustRow(62,  "Sleep Minute", settings.sleepMinute, "m");
  drawAdjustRow(94,  "Wake Hour",    settings.wakeHour,    "h");
  drawAdjustRow(126, "Wake Minute",  settings.wakeMinute,  "m");

  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("Schedule Enabled", 10, 172);
  drawToggle(250, 161, settings.sleepEnabled);
  tft.drawFastHLine(0, 186, SCREEN_W, C_DIVIDER);

  drawBackButton();
}

void handleSleepTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  settings.sleepHour   = constrain(settings.sleepHour   + getAdjustTouch(x,y,30),  0, 23);
  settings.sleepMinute = constrain(settings.sleepMinute + getAdjustTouch(x,y,62),  0, 59);
  settings.wakeHour    = constrain(settings.wakeHour    + getAdjustTouch(x,y,94),  0, 23);
  settings.wakeMinute  = constrain(settings.wakeMinute  + getAdjustTouch(x,y,126), 0, 59);
  if (y >= 161 && y <= 183 && x >= 250)
    settings.sleepEnabled = !settings.sleepEnabled;
  drawSleepPage();
}

// ── Brightness ───────────────────────────────────────────────
void drawBrightnessPage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("BRIGHTNESS");
  drawAdjustRow(50, "Display", settings.brightness, "");

  tft.fillRoundRect(28, 96, 264, 14, 3, C_DARK_GRAY);
  int barW = map(settings.brightness, 10, 255, 0, 264);
  if (barW > 0) tft.fillRoundRect(28, 96, barW, 14, 3, C_TEAL);

  drawBackButton();
}

void handleBrightnessTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  int d = getAdjustTouch(x, y, 50);
  if (d != 0) {
    settings.brightness = constrain(settings.brightness + d * 15, 10, 255);
    ledcWrite(PIN_TFT_BL, settings.brightness);
    drawBrightnessPage();
  }
}

// ── NeoPixel ─────────────────────────────────────────────────
void drawNeoPixelPage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("NEOPIXEL");

  uint8_t r = (settings.neoPixelColor >> 16) & 0xFF;
  uint8_t g = (settings.neoPixelColor >> 8)  & 0xFF;
  uint8_t b =  settings.neoPixelColor        & 0xFF;

  drawAdjustRow(30,  "Brightness", settings.neoPixelBrightness, "");
  drawAdjustRow(62,  "Red",        r,  "");
  drawAdjustRow(94,  "Green",      g,  "");
  drawAdjustRow(126, "Blue",       b,  "");

  uint16_t rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
  tft.fillCircle(SCREEN_W / 2, 174, 18, rgb565);
  tft.drawCircle(SCREEN_W / 2, 174, 19, C_MUTED);

  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("Enabled", 10, 34);
  drawToggle(250, 24, settings.neoPixelEnabled);

  drawBackButton();
}

void handleNeoPixelTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu(); return;
  }
  uint8_t r = (settings.neoPixelColor >> 16) & 0xFF;
  uint8_t g = (settings.neoPixelColor >> 8)  & 0xFF;
  uint8_t b =  settings.neoPixelColor        & 0xFF;

  settings.neoPixelBrightness = constrain(
    settings.neoPixelBrightness + getAdjustTouch(x,y,30) * 15, 0, 255);
  r = constrain(r + getAdjustTouch(x,y,62)  * 15, 0, 255);
  g = constrain(g + getAdjustTouch(x,y,94)  * 15, 0, 255);
  b = constrain(b + getAdjustTouch(x,y,126) * 15, 0, 255);

  if (y >= 24 && y <= 46 && x >= 250)
    settings.neoPixelEnabled = !settings.neoPixelEnabled;

  settings.neoPixelColor = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  pixel.setBrightness(settings.neoPixelBrightness);
  if (settings.neoPixelEnabled)
    pixel.setPixelColor(0, settings.neoPixelColor);
  else
    pixel.clear();
  pixel.show();

  drawNeoPixelPage();
}

// ── WiFi ─────────────────────────────────────────────────────
void drawWiFiPage() {
  tft.fillScreen(C_BG);
  drawSubPageHeader("WIFI CREDENTIALS");

  tft.fillRoundRect(10, 34, SCREEN_W - 20, 34, 4, 0x0D1515);
  tft.drawRoundRect(10, 34, SCREEN_W - 20, 34, 4, 0x0F6E);
  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("SSID", 20, 47);
  tft.setTextColor(C_WHITE, C_BG);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(settings.wifiSSID[0] ? settings.wifiSSID : "not set", SCREEN_W - 20, 47);

  tft.fillRoundRect(10, 74, SCREEN_W - 20, 34, 4, 0x0D1515);
  tft.drawRoundRect(10, 74, SCREEN_W - 20, 34, 4, 0x0F6E);
  tft.setTextColor(C_MUTED, C_BG);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("PASS", 20, 87);
  tft.setTextColor(C_WHITE, C_BG);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(settings.wifiPass[0] ? "********" : "not set", SCREEN_W - 20, 87);

  tft.setTextColor(C_DARK_GRAY, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("keyboard coming soon", SCREEN_W / 2, 148);

  drawBackButton();
}

void handleWiFiTouch(uint16_t x, uint16_t y) {
  if (isTouchOnBack(x, y)) {
    settingsSubPage = SETTINGS_MENU;
    drawSettingsMenu();
  }
}

// ── Main draw & touch ────────────────────────────────────────
void drawSettingsPage() {
  switch (settingsSubPage) {
    case SETTINGS_MENU:       drawSettingsMenu();    break;
    case SETTINGS_TIME:       drawSetTimePage();     break;
    case SETTINGS_ALARM:      drawAlarmPage();       break;
    case SETTINGS_SLEEP:      drawSleepPage();       break;
    case SETTINGS_BRIGHTNESS: drawBrightnessPage();  break;
    case SETTINGS_NEOPIXEL:   drawNeoPixelPage();    break;
    case SETTINGS_WIFI:       drawWiFiPage();        break;
  }
}

// Returns true if touch handled internally
// Returns false if main.ino should handle it as nav
bool handleSettingsTouch(uint16_t x, uint16_t y) {
  if (isTouchNavArrow(x, y)) return false;

  if (settingsSubPage == SETTINGS_MENU) {
    if (y < S_ITEM_START || y >= NAV_Y) return false;
    int idx = (y - S_ITEM_START) / S_ITEM_H;
    if (idx < 0 || idx >= SETTINGS_ITEM_COUNT) return false;
    settingsSubPage = idx + 1;
    if (settingsSubPage == SETTINGS_TIME) {
      DateTime now = rtc.now();
      st_hour   = now.hour();
      st_minute = now.minute();
      st_second = now.second();
      st_day    = now.day();
      st_month  = now.month();
      st_year   = now.year();
    }
    drawSettingsPage();
    return true;
  }

  switch (settingsSubPage) {
    case SETTINGS_TIME:       handleSetTimeTouch(x, y);    break;
    case SETTINGS_ALARM:      handleAlarmTouch(x, y);      break;
    case SETTINGS_SLEEP:      handleSleepTouch(x, y);      break;
    case SETTINGS_BRIGHTNESS: handleBrightnessTouch(x, y); break;
    case SETTINGS_NEOPIXEL:   handleNeoPixelTouch(x, y);   break;
    case SETTINGS_WIFI:       handleWiFiTouch(x, y);       break;
  }
  return true;
}

#endif // PAGE_SETTINGS_H
