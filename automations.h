#ifndef AUTOMATIONS_H
#define AUTOMATIONS_H

#include <Preferences.h>
#include "globals.h"

// ---- air / heat alerts + sunrise wake light ----
// limits come from the phone Settings tab: alertCo2 (ppm, clears 200 below), alertTemp (C, clears 1 below)

// call right after pushSample(). Sets alertMsg (the phone page's red banner). Silent: no beeps.
void checkAlerts() {
  static bool co2Hi = false, hot = false;
  int i = (histHead + HIST - 1) % HIST;
  float p = hAir[i], t = hTemp[i];
  if (p >= alertCo2) co2Hi = true; else if (p < alertCo2 - 200) co2Hi = false;
  if (!isnan(t)) { if (t >= alertTemp) hot = true; else if (t < alertTemp - 1) hot = false; }
  alertMsg = !alertsOn ? nullptr : co2Hi ? "CO2 is high. Open a window." : hot ? "Too hot. Cool the room." : nullptr;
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

// ---- light schedule: switch the night light at set times (events, so a manual change holds until the next one) ----
#define LS_MAX 8
struct LightEv { uint8_t h, mi, days, on, hue, bri; };   // days: bit 0 = Sunday ... bit 6 = Saturday
LightEv lsch[LS_MAX];
int lsN = 0;

void lschLoad() {
  Preferences p; p.begin("envmon", true);
  size_t len = p.getBytesLength("lsch");
  if (len && len % sizeof(LightEv) == 0 && len / sizeof(LightEv) <= LS_MAX) { lsN = len / sizeof(LightEv); p.getBytes("lsch", lsch, len); }
  p.end();
}
static void lschSave() {
  Preferences p; p.begin("envmon", false);
  if (lsN) p.putBytes("lsch", lsch, lsN * sizeof(LightEv)); else p.remove("lsch");
  p.end();
}
bool lschAdd(int h, int mi, int days, int on, int hue, int bri) {
  if (lsN >= LS_MAX || !days) return false;
  lsch[lsN++] = { (uint8_t)h, (uint8_t)mi, (uint8_t)days, (uint8_t)on, (uint8_t)hue, (uint8_t)bri };
  lschSave();
  return true;
}
void lschDel(int i) {
  if (i < 0 || i >= lsN) return;
  memmove(lsch + i, lsch + i + 1, (lsN - i - 1) * sizeof(LightEv)); lsN--; lschSave();
}

// call once a second; acts on the minute
void lschTick(const DateTime& n) {
  static int lastMin = -1;
  if (n.minute() == lastMin) return;
  lastMin = n.minute();
  for (int i = 0; i < lsN; i++) {
    const LightEv& e = lsch[i];
    if (e.h != n.hour() || e.mi != n.minute() || !((e.days >> n.dayOfTheWeek()) & 1)) continue;
    lightOn = e.on;
    if (e.on) { lightHue = e.hue; lightBri = e.bri; }
    activePreset = -1; lightDirty = true;
    if (!wakeLightOn) applyLight();                   // the wake light restores these values when it ends
    if (currentPage == PG_SETTINGS && settingsView == 4 && !covered()) openView();
  }
}

#endif
