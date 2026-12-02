// ============================================================
//  page_sensors.h
//  Live sensor readings — unique color per sensor
// ============================================================

#ifndef PAGE_SENSORS_H
#define PAGE_SENSORS_H

#include "globals.h"

const uint16_t SENSOR_CARD_BG[] = {
  0x0D12,   // dark orange tint  — temp
  0x0D1A,   // dark cyan tint    — humidity
  0x110D,   // dark magenta tint — air
  0x1108    // dark yellow tint  — light
};

void drawSensorCard(int y, int h,
                    const char* label,
                    float value, int decimals,
                    const char* unit,
                    uint16_t color,
                    uint16_t bgColor) {
  tft.fillRoundRect(10, y, SCREEN_W - 20, h - 3, 5, bgColor);
  tft.drawRoundRect(10, y, SCREEN_W - 20, h - 3, 5, color);

  // Label top-left
  tft.setTextColor(color, bgColor);
  tft.setTextSize(1);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(label, 22, y + 14);

  // Value large bottom-left
  char buf[16];
  if      (decimals == 0) snprintf(buf, sizeof(buf), "%.0f", value);
  else if (decimals == 1) snprintf(buf, sizeof(buf), "%.1f", value);
  else                    snprintf(buf, sizeof(buf), "%.2f", value);

  tft.setTextColor(color, bgColor);
  tft.setTextSize(2);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(buf, 22, y + h - 20);

  // Unit after value
  int valW = tft.textWidth(buf, 2);
  tft.setTextSize(1);
  tft.setTextColor(color, bgColor);
  tft.setTextDatum(ML_DATUM);
  tft.drawString(unit, 26 + valW, y + h - 14);
}

void drawSensorsPage(SensorData& data) {
  tft.fillScreen(C_BG);

  float displayTemp    = settings.tempUnitCelsius
                         ? data.temperature
                         : toFahrenheit(data.temperature);
  const char* tempUnit = settings.tempUnitCelsius ? "C" : "F";

  int startY = 4;
  int cardH  = (NAV_Y - startY) / 4;

  drawSensorCard(startY + cardH * 0, cardH,
                 "TEMPERATURE",
                 isnan(displayTemp) ? 0 : displayTemp, 1, tempUnit,
                 data.sht31_ok ? C_TEMP : C_RED,
                 SENSOR_CARD_BG[0]);

  drawSensorCard(startY + cardH * 1, cardH,
                 "HUMIDITY",
                 isnan(data.humidity) ? 0 : data.humidity, 1, "%RH",
                 data.sht31_ok ? C_HUMIDITY : C_RED,
                 SENSOR_CARD_BG[1]);

  drawSensorCard(startY + cardH * 2, cardH,
                 "AIR QUALITY",
                 data.airQuality, 0, "ppm",
                 C_AIR,
                 SENSOR_CARD_BG[2]);

  drawSensorCard(startY + cardH * 3, cardH,
                 "LIGHT",
                 data.light, 1, "%",
                 C_LIGHT,
                 SENSOR_CARD_BG[3]);

  drawNavArrows(PAGE_SENSORS);
}

void updateSensorsPage(SensorData& data) {
  drawSensorsPage(data);
}

#endif // PAGE_SENSORS_H
