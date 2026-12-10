#ifndef AUTOMATIONS_H
#define AUTOMATIONS_H

#include "globals.h"

// ---- air / heat alerts + sunrise wake light ----
#define ALERT_CO2_ON    1200      // ppm: alert at/above, clears below ALERT_CO2_OFF
#define ALERT_CO2_OFF   1000
#define ALERT_TEMP_ON   26.0f     // C
#define ALERT_TEMP_OFF  25.0f
#define ALERT_REPEAT_MS 1800000UL // re-beep every 30 min while the alert stays
#define WAKE_RAMP_S     1200L     // sunrise fade length (20 min)
#define WAKE_HOLD_S     600L      // stay lit this long after wake time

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
  if (p >= ALERT_CO2_ON) co2Hi = true; else if (p < ALERT_CO2_OFF) co2Hi = false;
  if (!isnan(t)) { if (t >= ALERT_TEMP_ON) hot = true; else if (t < ALERT_TEMP_OFF) hot = false; }
  bool was = alertMsg != nullptr;
  alertMsg = !alertsOn ? nullptr : co2Hi ? "CO2 is high. Open a window." : hot ? "Too hot. Cool the room." : nullptr;
  if (alertMsg && (!was || millis() - lastBeep > ALERT_REPEAT_MS)) {
    DateTime n = rtc.now();
    if (!inSleepWindow(n.hour(), n.minute())) playTone(TONE_SOFT);
    lastBeep = millis();
  }
}

// call once a second: fades the strip up warm over the 20 min before wake time, then restores your light
void wakeLightTick(const DateTime& n) {
  if (!schedOn || !wakeLight) { if (wakeLightOn) { wakeLightOn = false; applyLight(); } return; }
  long now  = n.hour() * 3600L + n.minute() * 60L + n.second();
  long left = ((wakeH * 3600L + wakeM * 60L) - now + 86400L) % 86400L;   // seconds until wake
  float p = -1;
  if (left > 0 && left <= WAKE_RAMP_S) p = 1.0f - (float)left / WAKE_RAMP_S;
  else if (left == 0 || left > 86400L - WAKE_HOLD_S) p = 1.0f;
  if (p < 0) { if (wakeLightOn) { wakeLightOn = false; applyLight(); } return; }
  float v = p * p;                                                        // gentle start
  strip.setBrightness(255);
  uint32_t c = strip.Color((uint8_t)(255 * v), (uint8_t)(130 * v * v), (uint8_t)(30 * v * v * v));
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, c);
  strip.show();
  wakeLightOn = true;
}

#endif
