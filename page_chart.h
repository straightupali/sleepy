#ifndef PAGE_CHART_H
#define PAGE_CHART_H

#include "globals.h"

int yFor(float v, float lo, float hi) {
  if (v < lo) v = lo;
  if (v > hi) v = hi;
  return PLOT_Y + PLOT_H - (int)((v - lo) / (hi - lo) * (PLOT_H - 2)) - 1;
}

void plotSeries(float* buf, float lo, float hi, uint16_t col) {
  if (histCount < 1) return;
  int oldest = (histHead - histCount + HIST) % HIST, px = 0, py = 0;
  bool prev = false;
  for (int j = 0; j < histCount; j++) {
    int   idx = (oldest + j) % HIST;
    float v   = buf[idx];
    int   x   = PLOT_X + PLOT_W - (int)((long)(histCount - 1 - j) * PLOT_W / (HIST - 1));
    if (isnan(v)) { prev = false; continue; }
    int y = yFor(v, lo, hi);
    if (prev) tft.drawLine(px, py, x, y, col);
    else      tft.drawPixel(x, y, col);
    px = x; py = y; prev = true;
  }
}

void drawChartPlot() {
  tft.fillRect(PLOT_X + 1, PLOT_Y + 1, PLOT_W - 1, PLOT_H - 1, C_BG);
  for (int g = 1; g < 4; g++) {
    int gy = PLOT_Y + PLOT_H * g / 4;
    tft.drawFastHLine(PLOT_X + 1, gy, PLOT_W - 1, C_GRID);
  }
  plotSeries(hTemp, 0,   50,   C_TEMP);
  plotSeries(hHum,  0,   100,  C_HUM);
  plotSeries(hAir,  400, 2000, C_AIR);
  plotSeries(hLgt,  0,   100,  C_LGT);
}

void drawChartPage() {
  tft.fillScreen(C_BG);
  tft.setTextFont(2);
  tft.setTextColor(C_ICE, C_BG);
  drawTrackedCentered("2-HOUR HISTORY", 160, 8, 3);

  const char*    lg[4] = {"TEMP", "HUM", "AIR", "LGT"};
  const uint16_t lc[4] = {C_TEMP, C_HUM, C_AIR, C_LGT};
  int lx[4] = {40, 100, 160, 220};
  tft.setTextFont(1);
  tft.setTextDatum(TL_DATUM);
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 3; k++) tft.drawFastHLine(lx[i], 29 + k, 14, lc[i]);
    tft.setTextColor(lc[i], C_BG);
    tft.drawString(lg[i], lx[i] + 18, 27, 1);
  }

  tft.drawRect(PLOT_X, PLOT_Y, PLOT_W, PLOT_H, C_DIM);
  tft.setTextColor(C_DIM, C_BG);
  tft.setTextDatum(TL_DATUM); tft.drawString("-2H", PLOT_X, PLOT_Y + PLOT_H + 3, 1);
  tft.setTextDatum(TR_DATUM); tft.drawString("NOW", PLOT_X + PLOT_W, PLOT_Y + PLOT_H + 3, 1);

  drawNav(PG_CHART);
  drawChartPlot();
}

#endif
