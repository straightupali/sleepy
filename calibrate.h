#ifndef CALIBRATE_H
#define CALIBRATE_H

#include "globals.h"

#ifdef RUN_TOUCH_CAL
void touchCalibrate() {
  uint16_t cal[5];
  tft.fillScreen(C_BG);
  tft.setTextColor(C_TXT, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Touch the arrows", 160, 110, 2);
  tft.calibrateTouch(cal, C_ICE, C_BG, 15);
  Serial.print("uint16_t calData[5] = { ");
  for (int i = 0; i < 5; i++) { Serial.print(cal[i]); Serial.print(i < 4 ? ", " : " };"); }
  Serial.println();
  delay(4000);
}
#endif

#ifdef RUN_MQ_CAL
void mqCalibrate() {
  tft.fillScreen(C_BG);
  tft.setTextColor(C_TXT, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("MQ135 calibrating...", 160, 120, 2);
  float sum = 0; int n = 100;
  for (int i = 0; i < n; i++) {
    float v = (analogRead(MQ_PIN) / 4095.0f * 3.3f) / MQ_DIVIDER;
    sum += RLOAD * (MQ_VCC - v) / v;
    delay(50);
  }
  float r0 = (sum / n) / CLEAN_AIR_RATIO;
  Serial.print("float R0 = "); Serial.print(r0, 2); Serial.println(";");
  delay(5000);
}
#endif

#endif
