// ============================================================
//  page_clock.h
//  Luxury clock — concentric rings, corner brackets, giant time
// ============================================================

#ifndef PAGE_CLOCK_H
#define PAGE_CLOCK_H

#include "globals.h"

#define CL_BG        0x0000
#define CL_CREAM     0xF79E
#define CL_GOLD      0xCD4B
#define CL_GOLD_DIM  0x4A09

const char* CL_DAYS[] = {
  "SUNDAY","MONDAY","TUESDAY","WEDNESDAY",
  "THURSDAY","FRIDAY","SATURDAY"
};
const char* CL_MONTHS[] = {
  "","JAN","FEB","MAR","APR","MAY","JUN",
  "JUL","AUG","SEP","OCT","NOV","DEC"
};

void drawRings(int cx, int cy) {
  const int      radii[]  = { 108, 90, 72, 54, 36 };
  const uint16_t colors[] = { 0x0A08, 0x0E0C, 0x1410, 0x100C, 0x0A08 };
  for (int i = 0; i < 5; i++) tft.drawCircle(cx, cy, radii[i], colors[i]);
}

void drawCornerBrackets() {
  const uint16_t c = 0x2209;
  const int L = 18, x1 = 12, x2 = 308, y1 = 12, y2 = 200;
  tft.drawFastHLine(x1, y1, L, c);      tft.drawFastVLine(x1, y1, L, c);
  tft.drawFastHLine(x2 - L, y1, L, c);  tft.drawFastVLine(x2, y1, L, c);
  tft.drawFastHLine(x1, y2, L, c);      tft.drawFastVLine(x1, y2 - L, L, c);
  tft.drawFastHLine(x2 - L, y2, L, c);  tft.drawFastVLine(x2, y2 - L, L, c);
}

void drawClockNav() {
  tft.fillRect(0, 210, SCREEN_W, 30, CL_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextSize(2);
  tft.setTextColor(CL_GOLD, CL_BG);
  tft.drawRect(8, 212, 38, 24, CL_GOLD_DIM);
  tft.drawString("<", 27, 224);
  tft.drawRect(274, 212, 38, 24, CL_GOLD_DIM);
  tft.drawString(">", 293, 224);
  int startX = (SCREEN_W - (PAGE_COUNT - 1) * 16) / 2;
  for (int i = 0; i < PAGE_COUNT; i++) {
    if (i == PAGE_CLOCK) tft.fillCircle(startX + i * 16, 224, 3, CL_GOLD);
    else                 tft.drawCircle(startX + i * 16, 224, 3, CL_GOLD_DIM);
  }
}

void drawClockPage(DateTime dt) {
  tft.fillScreen(CL_BG);
  drawRings(160, 108);
  drawCornerBrackets();

  char timeBuf[6];
  snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", dt.hour(), dt.minute());
  tft.setTextColor(CL_CREAM);
  tft.setTextSize(8);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(timeBuf, 160, 108);

  char secBuf[3];
  snprintf(secBuf, sizeof(secBuf), "%02d", dt.second());
  tft.setTextColor(CL_GOLD, CL_BG);
  tft.setTextSize(1);
  tft.drawString(secBuf, 160, 158);

  tft.drawFastHLine(130, 166, 60, CL_GOLD_DIM);

  tft.setTextColor(CL_GOLD, CL_BG);
  tft.drawString(CL_DAYS[dt.dayOfTheWeek()], 160, 178);

  char dateBuf[20];
  snprintf(dateBuf, sizeof(dateBuf), "%02d %s %04d", dt.day(), CL_MONTHS[dt.month()], dt.year());
  tft.setTextColor(CL_GOLD_DIM, CL_BG);
  tft.drawString(dateBuf, 160, 193);

  drawClockNav();
}

void updateClockPage(DateTime dt, DateTime prev) {
  // Seconds every tick
  char secBuf[3];
  snprintf(secBuf, sizeof(secBuf), "%02d", dt.second());
  tft.fillRect(148, 152, 24, 12, CL_BG);
  tft.setTextColor(CL_GOLD, CL_BG);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(secBuf, 160, 158);

  // Time on minute change
  if (dt.minute() != prev.minute() || dt.hour() != prev.hour()) {
    tft.fillRect(20, 70, 280, 76, CL_BG);
    drawRings(160, 108);
    char timeBuf[6];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", dt.hour(), dt.minute());
    tft.setTextColor(CL_CREAM);
    tft.setTextSize(8);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(timeBuf, 160, 108);
  }

  // Day / date on day change
  if (dt.day() != prev.day()) {
    tft.fillRect(100, 171, 120, 30, CL_BG);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(CL_GOLD, CL_BG);
    tft.drawString(CL_DAYS[dt.dayOfTheWeek()], 160, 178);
    char dateBuf[20];
    snprintf(dateBuf, sizeof(dateBuf), "%02d %s %04d", dt.day(), CL_MONTHS[dt.month()], dt.year());
    tft.setTextColor(CL_GOLD_DIM, CL_BG);
    tft.drawString(dateBuf, 160, 193);
  }
}

#endif // PAGE_CLOCK_H
