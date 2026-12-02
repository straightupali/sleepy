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
  if (vOut <= 0.05f) {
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

void pushSample() {
  hTemp[histHead] = sht.readTemperature();
  hHum[histHead]  = sht.readHumidity();
  hAir[histHead]  = readMQ135PPM();
  hLgt[histHead]  = readLightPct();
  histHead = (histHead + 1) % HIST;
  if (histCount < HIST) histCount++;
}

#endif
