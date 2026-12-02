// ============================================================
//  page_charts.h
//  Sensor history — last 3 hours, all 4 sensors one chart
//  Live update every 2s. Header < > internal to this page only.
// ============================================================

#ifndef PAGE_CHARTS_H
#define PAGE_CHARTS_H

#include "globals.h"

#define CH_X    38
#define CH_Y    32
#define CH_W   248
#define CH_H   158

const char*     CHART_LEGEND[]  = { "TMP", "HUM", "AIR", "LGT" };
const uint16_t  CHART_COLORS[]  = { C_TEMP, C_HUMIDITY, C_AIR, C_LIGHT };
const char*     CHART_UNITS[]   = { "C", "%", "pm", "%" };

float* getChartData(uint8_t idx) {
  switch (idx) {
    case 0: return chartBuffers.temperature;
    case 1: return chartBuffers.humidity;
    case 2: return chartBuffers.airQuality;
    case 3: return chartBuffers.light;
    default: return chartBuffers.temperature;
  }
}

int toChartY(float val, float minV, float range) {
  if (range < 0.001f) return CH_Y + CH_H / 2;
  int py = CH_Y + CH_H - (int)((val - minV) / range * CH_H);
  return constrain(py, CH_Y, CH_Y + CH_H);
}

void drawChartsPage() {
  tft.fillScreen(C_BG);

  // Header bar
  tft.fillRect(0, 0, SCREEN_W, 26, 0x0A18);
  tft.setTextColor(C_PRIMARY, 0x0A18);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("HISTORY  -3h", 10, 13);

  // Live values in header
  if (chartBuffers.count > 0) {
    int h = (chartBuffers.head - 1 + CHART_POINTS) % CHART_POINTS;
    char buf[12];
    int vx = SCREEN_W - 8;
    tft.setTextSize(1);

    snprintf(buf, sizeof(buf), "%.0f%%", chartBuffers.light[h]);
    tft.setTextColor(C_LIGHT, 0x0A18);
    tft.setTextDatum(MR_DATUM);
    tft.drawString(buf, vx, 13);
    vx -= tft.textWidth(buf, 1) + 6;

    snprintf(buf, sizeof(buf), "%.0fp", chartBuffers.airQuality[h]);
    tft.setTextColor(C_AIR, 0x0A18);
    tft.drawString(buf, vx, 13);
    vx -= tft.textWidth(buf, 1) + 6;

    snprintf(buf, sizeof(buf), "%.0f%%", chartBuffers.humidity[h]);
    tft.setTextColor(C_HUMIDITY, 0x0A18);
    tft.drawString(buf, vx, 13);
    vx -= tft.textWidth(buf, 1) + 6;

    snprintf(buf, sizeof(buf), "%.1fC", chartBuffers.temperature[h]);
    tft.setTextColor(C_TEMP, 0x0A18);
    tft.drawString(buf, vx, 13);
  }

  int count = chartBuffers.count;
  int head  = chartBuffers.head;

  // Axes
  tft.drawFastVLine(CH_X, CH_Y, CH_H, C_MUTED);
  tft.drawFastHLine(CH_X, CH_Y + CH_H, CH_W, C_MUTED);

  // Grid lines
  for (int i = 0; i <= 4; i++) {
    int gy = CH_Y + i * CH_H / 4;
    tft.drawFastHLine(CH_X, gy, CH_W, 0x0A20);
  }

  // X axis labels
  tft.setTextColor(0x3040, C_BG);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString("-3h", CH_X, CH_Y + CH_H + 10);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("-1.5h", CH_X + CH_W / 2, CH_Y + CH_H + 10);
  tft.setTextDatum(MR_DATUM);
  tft.drawString("now", CH_X + CH_W, CH_Y + CH_H + 10);

  if (count < 2) {
    tft.setTextColor(C_MUTED, C_BG);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Collecting data...", SCREEN_W / 2, CH_Y + CH_H / 2);
    drawNavArrows(PAGE_CHARTS);
    return;
  }

  // Plot all 4 sensors — each normalized independently
  for (int s = 0; s < 4; s++) {
    float* data   = getChartData(s);
    uint16_t color = CHART_COLORS[s];

    float minVal =  9999.0f;
    float maxVal = -9999.0f;
    for (int i = 0; i < count; i++) {
      int idx = (head - count + i + CHART_POINTS) % CHART_POINTS;
      if (data[idx] < minVal) minVal = data[idx];
      if (data[idx] > maxVal) maxVal = data[idx];
    }
    float range = maxVal - minVal;
    if (range < 1.0f) range = 1.0f;
    float pad = range * 0.12f;
    minVal -= pad;
    maxVal += pad;
    range = maxVal - minVal;

    int prevX = -1, prevY = -1;
    for (int i = 0; i < count; i++) {
      int dataIdx = (head - count + i + CHART_POINTS) % CHART_POINTS;
      float val   = data[dataIdx];
      int px = CH_X + (i * CH_W) / (count - 1);
      int py = toChartY(val, minVal, range);
      if (prevX >= 0)
        tft.drawLine(prevX, prevY, px, py, color);
      prevX = px;
      prevY = py;
    }

    // Dot at latest point
    int lastIdx = (head - 1 + CHART_POINTS) % CHART_POINTS;
    int dotY = toChartY(data[lastIdx], minVal, range);
    tft.fillCircle(CH_X + CH_W, dotY, 2, color);
  }

  // Legend strip
  int lx = CH_X;
  for (int s = 0; s < 4; s++) {
    tft.fillRect(lx, CH_Y + CH_H + 16, 6, 6, CHART_COLORS[s]);
    tft.setTextColor(CHART_COLORS[s], C_BG);
    tft.setTextSize(1);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(CHART_LEGEND[s], lx + 8, CH_Y + CH_H + 19);
    lx += 44;
  }

  drawNavArrows(PAGE_CHARTS);
}

void updateChartsPage() {
  drawChartsPage();
}

#endif // PAGE_CHARTS_H
