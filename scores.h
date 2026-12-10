#ifndef SCORES_H
#define SCORES_H

#include <Preferences.h>
#include "globals.h"

// ---- room / sleep score ----------------------------------------------------
// Each reading gets a 0-100 sub-score against a sleep-friendly band, then a weighted average.
//   temp  16-20 C ideal, -12 pts per C outside
//   hum   40-60 % ideal, -2.5 pts per % outside
//   co2   <=800 ppm ideal, 0 pts at 1600 ppm  (MQ135 is only roughly calibrated)
//   light <=3 % ideal, 0 pts at 36 %          (sleep score only)
struct Score { int total, t, h, c, l; };

static int clamp100(float v) { return v < 0 ? 0 : (v > 100 ? 100 : (int)(v + 0.5f)); }
int subTemp(float t)  { float d = max(max(0.0f, 16.0f - t), t - 20.0f); return clamp100(100 - d * 12); }
int subHum(float h)   { float d = max(max(0.0f, 40.0f - h), h - 60.0f); return clamp100(100 - d * 2.5f); }
int subCo2(float p)   { return clamp100(100 - max(0.0f, p - 800.0f) / 8.0f); }
int subLight(float l) { return clamp100(100 - max(0.0f, l - 3.0f) * 3.0f); }

Score roomScore(float t, float h, float p) {          // right now, no light
  Score s; s.t = subTemp(t); s.h = subHum(h); s.c = subCo2(p); s.l = 100;
  s.total = clamp100(s.t * 0.40f + s.h * 0.25f + s.c * 0.35f);
  return s;
}
Score sleepScore(float t, float h, float p, float l) { // one hour of the night, with light
  Score s; s.t = subTemp(t); s.h = subHum(h); s.c = subCo2(p); s.l = subLight(l);
  s.total = clamp100(s.t * 0.35f + s.h * 0.20f + s.c * 0.30f + s.l * 0.15f);
  return s;
}

// one plain sentence about the weakest factor (works offline, no AI)
const char* scoreTip(float t, float h, float p, const Score& s) {
  if (s.total >= 90) return "Conditions are great. Nothing to fix.";
  if (s.t <= s.h && s.t <= s.c) return t < 16 ? "Too cold. Warm the room a little (aim for 16-20 C)." : "Too warm. Cool the room or open a window (aim for 16-20 C).";
  if (s.c <= s.h)               return "CO2 is high. Open a window or door for a few minutes.";
  return h < 40 ? "Air is dry. A humidifier or a bowl of water helps." : "Air is humid. Ventilate or use a dehumidifier.";
}

// ---- hourly log (last 48 h, kept in NVS so it survives reboots) -----------------
struct HourRec { uint32_t hr; int16_t t10; uint8_t h; uint16_t ppm; uint8_t lgt; };   // hr = local hours since epoch
#define LOG_MAX 168      // 7 days
HourRec hourLog[LOG_MAX];
int hourN = 0;

static uint32_t accHr = 0; static float aT, aH, aP, aL; static int aN = 0;

void logLoad() {
  Preferences p; p.begin("envmon", true);
  size_t len = p.getBytesLength("hlog");
  if (len && len % sizeof(HourRec) == 0 && len / sizeof(HourRec) <= LOG_MAX) {
    hourN = len / sizeof(HourRec);
    p.getBytes("hlog", hourLog, len);
  }
  p.end();
}

static void logSave() {
  Preferences p; p.begin("envmon", false);
  p.putBytes("hlog", hourLog, hourN * sizeof(HourRec));
  p.end();
}

// called from pushSample() every 30 s; closes an hour record when the clock hour changes
void logAdd(float t, float h, float ppm, float lgt) {
  if (isnan(t) || isnan(h)) return;
  uint32_t hr = rtc.now().unixtime() / 3600;
  if (aN && hr != accHr) {
    if (hourN == LOG_MAX) { memmove(hourLog, hourLog + 1, (LOG_MAX - 1) * sizeof(HourRec)); hourN--; }
    hourLog[hourN++] = { accHr, (int16_t)(aT / aN * 10), (uint8_t)(aH / aN), (uint16_t)(aP / aN), (uint8_t)(aL / aN) };
    logSave();
    aN = 0; aT = aH = aP = aL = 0;
  }
  accHr = hr; aT += t; aH += h; aP += ppm; aL += lgt; aN++;
}

// Environment score for the latest sleep window (bedtime -> wake hour). -1 = not enough data.
// Hours are grouped into "nights" so last night and the morning before it never mix.
int sleepNightScore(int& hours) {
  auto inWin = [](uint32_t hr) {
    int hod = hr % 24;
    return bedH <= wakeH ? (hod >= bedH && hod < wakeH) : (hod >= bedH || hod < wakeH);
  };
  auto night = [](uint32_t hr) { return (hr + 24 - bedH) / 24; };
  uint32_t last = 0; bool found = false;
  for (int i = hourN - 1; i >= 0; i--) if (inWin(hourLog[i].hr)) { last = night(hourLog[i].hr); found = true; break; }
  if (!found) { hours = 0; return -1; }
  int n = 0; float sum = 0;
  for (int i = 0; i < hourN; i++) {
    if (!inWin(hourLog[i].hr) || night(hourLog[i].hr) != last) continue;
    sum += sleepScore(hourLog[i].t10 / 10.0f, hourLog[i].h, hourLog[i].ppm, hourLog[i].lgt).total; n++;
  }
  hours = n;
  return n >= 2 ? (int)(sum / n + 0.5f) : -1;
}

#endif
