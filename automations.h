#ifndef AUTOMATIONS_H
#define AUTOMATIONS_H

#include "globals.h"

// ---- air / heat alerts + sunrise wake light ----
// limits come from the phone Settings tab: alertCo2 (ppm, clears 200 below), alertTemp (C, clears 1 below)
#define ALERT_REPEAT_MS 1800000UL // re-beep every 30 min while the alert stays

static bool inSleepWindow(int h, int m) {
  int n = h * 60 + m, b = bedH * 60 + bedM, w = wakeH * 60 + wakeM;
  return b <= w ? (n >= b && n < w) : (n >= b || n < w);
}

// call right after pushSample(). Sets alertMsg (shown on the phone page); beeps softly,
// but never inside the sleep window (the page banner still shows).
void checkAlerts() {
  static bool co2Hi = false, hot = false; static unsigned long lastBeep = 0;
  int i = (histHead + HIST - 1) % HIST;
  float p = hAir[i], t = hTemp[i];
  if (p >= alertCo2) co2Hi = true; else if (p < alertCo2 - 200) co2Hi = false;
  if (!isnan(t)) { if (t >= alertTemp) hot = true; else if (t < alertTemp - 1) hot = false; }
  bool was = alertMsg != nullptr;
  alertMsg = !alertsOn ? nullptr : co2Hi ? "CO2 is high. Open a window." : hot ? "Too hot. Cool the room." : nullptr;
  if (alertMsg && (!was || millis() - lastBeep > ALERT_REPEAT_MS)) {
    DateTime n = rtc.now();
    if (!(alertQuiet && inSleepWindow(n.hour(), n.minute()))) playTone(TONE_SOFT);
    lastBeep = millis();
  }
}

// call once a second: fades the strip up over wakeRamp min before wake time, then restores your light
void wakeLightTick(const DateTime& n) {
  if (!schedOn || !wakeLight) { if (wakeLightOn) { wakeLightOn = false; applyLight(); } return; }
  long now  = n.hour() * 3600L + n.minute() * 60L + n.second();
  long left = ((wakeH * 3600L + wakeM * 60L) - now + 86400L) % 86400L;   // seconds until wake
  float p = -1; long ramp = wakeRamp * 60L, hold = wakeHold * 60L;
  if (left > 0 && left <= ramp) p = 1.0f - (float)left / ramp;
  else if (left == 0 || left > 86400L - hold) p = 1.0f;
  if (p < 0) { if (wakeLightOn) { wakeLightOn = false; applyLight(); } return; }
  float v = p * p;                                                        // gentle start
  strip.setBrightness(255);
  static const uint8_t COL[4][3] = {{255,130,30},{255,180,100},{255,90,120},{150,190,255}};   // sunrise, warm white, pink, cool
  const uint8_t* k = COL[wakeCol & 3];
  uint32_t c = strip.Color((uint8_t)(k[0] * v), (uint8_t)(k[1] * v * v), (uint8_t)(k[2] * v * v * v));
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, c);
  strip.show();
  wakeLightOn = true;
}

#endif
