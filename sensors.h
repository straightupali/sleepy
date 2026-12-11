#ifndef SENSORS_H
#define SENSORS_H

#include "globals.h"

int readLightPct() { return map(analogRead(LDR_PIN), 0, 4095, 0, 100); }

// MQ135 -> CO2 ppm. Baseline tied to 400 ppm (clean-air reference).
// If AO reads no usable signal, return a fluctuating simulated value
// around 400 ppm so the UI shows it's live (placeholder until HW fixed).
float readMQ135PPM() {
  int   adc  = analogRead(MQ_PIN);
  float vOut = (adc / 4095.0f * 3.3f) / MQ_DIVIDER;

  static float simPpm = 400.0f;
  co2Sim = vOut <= 0.05f;
  if (co2Sim) {
    simPpm += random(-15, 16);
    if (simPpm < 400) simPpm = 400;
    if (simPpm > 650) simPpm = 650;
    return simPpm;
  }
  float rs    = RLOAD * (MQ_VCC - vOut) / vOut;
  float ratio = rs / R0;
  float ppm   = MQ_A * pow(ratio, MQ_B);
  if (ppm < 400) ppm = 400;
  return ppm;
}

// Smoothly follow the room light: dim in the dark, full in a bright room.
void updateBacklight() {
  static unsigned long last = 0; static float ema = -1; static int shown = -1;
  unsigned long ms = millis();
  if (ms - last < 100) return;
  last = ms;
  int target;
  if (!autoBri) {                                            // manual slider (same squared curve)
    float f = manualBri / 255.0f;
    target = BL_FLOOR + (int)((255 - BL_FLOOR) * f * f);
  } else {
    float v = analogRead(LDR_PIN) * 100.0f / 4095.0f;
    ema = (ema < 0) ? v : ema + (v - ema) * 0.05f;           // ~2 s smoothing
    float f = constrain(ema / BL_FULL_PCT, 0.0f, 1.0f);
    target = BL_MIN + (int)((255 - BL_MIN) * f * f);          // squared curve: stays darker until the room is bright
  }
  int step = autoBri ? 4 : 255;                              // auto eases; manual follows the slider at once
  if (blDuty < target) blDuty = min(blDuty + step, target);
  else if (blDuty > target) blDuty = max(blDuty - step, target);
  if (blDuty != shown) { ledcWrite(TFT_BL, blDuty); shown = blDuty; }
}

void pushSample() {
  hTemp[histHead] = sht.readTemperature();
  hHum[histHead]  = sht.readHumidity();
  hAir[histHead]  = readMQ135PPM();
  hLgt[histHead]  = readLightPct();
  logAdd(hTemp[histHead], hHum[histHead], hAir[histHead], hLgt[histHead]);
  histHead = (histHead + 1) % HIST;
  if (histCount < HIST) histCount++;
}

#endif
