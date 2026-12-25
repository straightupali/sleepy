#ifndef PAGE_SENSORS_H
#define PAGE_SENSORS_H

#include "globals.h"

void drawFeatured(float t) {
  tft.fillRect(0, 80, 320, 60, C_BG);
  tft.setFreeFont(&FreeSerifBold24pt7b);
  tft.setTextDatum(TL_DATUM);

  if (isnan(t)) {
    tft.setTextColor(C_DIM, C_BG);
    int w = tft.textWidth("--");
    tft.drawString("--", (320 - w) / 2, 92);
    return;
  }

  char num[8]; sprintf(num, "%.1f", t);
  int wN = tft.textWidth(num), wC = tft.textWidth("C"), ring = 10, g1 = 4, g2 = 2;
  int total = wN + g1 + ring + g2 + wC, x = (320 - total) / 2, yT = 92;

  tft.setTextColor(C_TXT, C_BG);
  tft.drawString(num, x, yT);
  tft.drawCircle(x + wN + g1 + ring / 2, yT + 6, 3, C_ICE);   // degree mark
  tft.setTextColor(C_ICE, C_BG);
  tft.drawString("C", x + wN + g1 + ring + g2, yT);
}

void drawMini(int i, const char* val) {
  int cx = MINI_X[i];
  tft.fillRect(cx - 40, 176, 80, 20, C_BG);
  tft.setTextFont(2);
  tft.setTextColor(C_TXT, C_BG);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(val, cx, 178, 2);
}

void updateSensors() {
  float t = sht.readTemperature(), h = sht.readHumidity(), ppm = readMQ135PPM();
  int   lgt = readLightPct();

  drawFeatured(t);

  char b[10];
  if (isnan(h)) strcpy(b, "--"); else sprintf(b, "%.0f%%", h); drawMini(0, b);
  if (ppm < 0)  strcpy(b, "--"); else sprintf(b, "%.0f", ppm); drawMini(1, b);
  sprintf(b, "%d%%", lgt); drawMini(2, b);
}

void drawSensorsPage() {
  tft.fillScreen(C_BG);
  tft.setTextFont(2);
  tft.setTextColor(C_ICE, C_BG);
  drawTrackedCentered("ENVIRONMENT", 160, 8, 3);
  tft.setTextColor(C_DIM, C_BG);
  drawTrackedCentered("TEMPERATURE", 160, 60, 2);

  tft.drawFastHLine(30, 150, 260, C_ICE);
  tft.drawFastVLine(106, 158, 40, C_DIM);
  tft.drawFastVLine(213, 158, 40, C_DIM);

  const char* L[3] = {"HUM", "AIR", "LGT"};
  tft.setTextColor(C_DIM, C_BG);
  tft.setTextDatum(TC_DATUM);
  for (int i = 0; i < 3; i++) tft.drawString(L[i], MINI_X[i], 160, 2);

  drawNav(PG_SENSORS);
  updateSensors();
}

#endif
