#ifndef PAGE_CLOCK_H
#define PAGE_CLOCK_H

#include "globals.h"

void drawTime(DateTime now) {
  int h = now.hour();
  const char* ap = (h < 12) ? "AM" : "PM";
  int h12 = h % 12; if (h12 == 0) h12 = 12;
  char b[6]; sprintf(b, "%d:%02d", h12, now.minute());

  tft.fillRect(12, 16, 308, 42, C_BG);
  tft.setFreeFont(&FreeMonoBold24pt7b);
  tft.setTextColor(C_TXT, C_BG);
  tft.setTextDatum(TL_DATUM);
  tft.drawString(b, 16, 20);

  int tw = tft.textWidth(b);
  tft.setTextFont(2);
  tft.setTextColor(C_ICE, C_BG);
  tft.drawString(ap, 16 + tw + 8, 22);
}

void drawSeconds(DateTime now) {
  char b[5]; sprintf(b, ":%02d", now.second());
  tft.fillRect(12, 60, 150, 32, C_BG);
  tft.setFreeFont(&FreeMonoBold18pt7b);
  tft.setTextColor(C_ICE, C_BG);
  tft.setTextDatum(TL_DATUM);
  tft.drawString(b, 16, 62);
}

void drawDate(DateTime now, int dow) {
  char b[20];
  sprintf(b, "%s %d  %d", MONTHS[now.month() - 1], now.day(), now.year());
  tft.fillRect(12, 108, 308, 46, C_BG);
  tft.setTextFont(2);
  tft.setTextColor(C_TXT, C_BG);
  drawTracked(DAYS[dow], 16, 112, 4);
  tft.setTextColor(C_ICE, C_BG);
  drawTracked(b, 16, 134, 2);
}

void drawClockPage() {
  tft.fillScreen(C_BG);
  for (int i = 0; i < 3; i++) {                       // corner brackets around the time
    tft.drawFastHLine(4, 4 + i, 24, C_ICE);
    tft.drawFastVLine(4 + i, 4, 24, C_ICE);
    tft.drawFastHLine(292, 97 - i, 24, C_ICE);
    tft.drawFastVLine(315 - i, 74, 24, C_ICE);
  }
  tft.drawFastHLine(14, 102, 292, C_ICE);
  drawNav(PG_CLOCK);

  DateTime now = rtc.now();
  drawTime(now); drawSeconds(now); drawDate(now, now.dayOfTheWeek()); drawNextReminder(now);
  lastSecond = now.second(); lastMinute = now.minute(); lastDay = now.dayOfTheWeek();
}

#endif
