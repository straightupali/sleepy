#ifndef REMINDERS_H
#define REMINDERS_H

#include <Preferences.h>
#include "globals.h"

// ---- reminders: added from the phone, kept in NVS, ring + show on screen ----
// A reminder is a date + time + repeat rule. It rings `pre` minutes before that moment.
// One-time reminders delete themselves once their moment has passed.
#define REM_MAX     16
#define REM_RING_MS 60000UL      // beep for up to a minute; the message stays until dismissed
enum { REP_ONCE, REP_DAY, REP_WEEK, REP_MONTH, REP_YEAR };
struct Rem { uint16_t y; uint8_t mo, d, h, mi, rp; uint16_t pre; char n[49]; };   // n = UTF-8 text
Rem rems[REM_MAX];
int remN = 0;
static char remMsg[49] = "";
static unsigned long remRingUntil = 0, remLastBeep = 0;

void remLoad() {
  Preferences p; p.begin("envmon", true);
  size_t len = p.getBytesLength("rem");
  if (len && len % sizeof(Rem) == 0 && len / sizeof(Rem) <= REM_MAX) { remN = len / sizeof(Rem); p.getBytes("rem", rems, len); }
  p.end();
}
static void remSave() {
  Preferences p; p.begin("envmon", false);
  if (remN) p.putBytes("rem", rems, remN * sizeof(Rem)); else p.remove("rem");
  p.end();
}

// does reminder r happen on the day of d (time of day not checked)? Daily/weekly/monthly start on their date;
// yearly ignores the year (birthdays are entered with the birth year).
static bool remDay(const Rem& r, const DateTime& d) {
  if (r.rp != REP_YEAR && r.rp != REP_ONCE && d.unixtime() < DateTime(r.y, r.mo, r.d).unixtime()) return false;
  switch (r.rp) {
    case REP_ONCE:  return d.year() == r.y && d.month() == r.mo && d.day() == r.d;
    case REP_DAY:   return true;
    case REP_WEEK:  return d.dayOfTheWeek() == DateTime(r.y, r.mo, r.d).dayOfTheWeek();
    case REP_MONTH: return d.day() == r.d;
    default:        return d.month() == r.mo && d.day() == r.d;
  }
}

// next moment (local unixtime) the reminder happens, from this minute on. 0 = never again.
uint32_t remNext(const Rem& r, const DateTime& n) {
  uint32_t now = n.unixtime() - n.second();
  if (r.rp == REP_ONCE) { uint32_t t = DateTime(r.y, r.mo, r.d, r.h, r.mi, 0).unixtime(); return t >= now ? t : 0; }
  DateTime d0(n.year(), n.month(), n.day(), r.h, r.mi, 0);
  for (int k = 0; k < 370; k++) {
    DateTime d = d0 + TimeSpan(k, 0, 0, 0);
    if (d.unixtime() >= now && remDay(r, d)) return d.unixtime();
  }
  return 0;
}

// TFT fonts are ASCII only: anything else (e.g. Arabic) shows as a plain label
static void remAscii(const char* s, char* out, size_t cap) {
  for (const char* p = s; *p; p++) if ((uint8_t)*p >= 0x80) { snprintf(out, cap, "Reminder (see phone)"); return; }
  snprintf(out, cap, "%s", s);
}
static void remWhen(uint32_t t, char* out, size_t cap) {
  DateTime d(t);
  int h12 = d.hour() % 12; if (!h12) h12 = 12;
  snprintf(out, cap, "%.3s %d %.3s  %d:%02d %s", DAYS[d.dayOfTheWeek()], d.day(), MONTHS[d.month() - 1], h12, d.minute(), d.hour() < 12 ? "AM" : "PM");
}

// clock page: the next reminder under the date
void drawNextReminder(const DateTime& n) {
  tft.fillRect(12, 158, 296, 42, C_BG);
  int best = -1; uint32_t bt = 0;
  for (int i = 0; i < remN; i++) { uint32_t t = remNext(rems[i], n); if (t && (best < 0 || t < bt)) { best = i; bt = t; } }
  if (best < 0) return;
  char txt[49], when[32];
  remAscii(rems[best].n, txt, sizeof(txt)); remWhen(bt, when, sizeof(when));
  tft.setTextFont(2); tft.setTextDatum(TL_DATUM);
  tft.setTextColor(C_DIM, C_BG); drawTracked("NEXT", 16, 162, 2);
  tft.setTextColor(C_ICE, C_BG); tft.setTextDatum(TR_DATUM); tft.drawString(when, 304, 162, 2);
  tft.setTextColor(C_TXT, C_BG); tft.setTextDatum(TL_DATUM);
  while (strlen(txt) > 1 && tft.textWidth(txt, 2) > 288) txt[strlen(txt) - 1] = 0;
  tft.drawString(txt, 16, 180, 2);
}

static void drawRemAlert(uint32_t t, uint16_t pre) {
  tft.fillScreen(C_BG);
  tft.setTextFont(2); tft.setTextDatum(TL_DATUM);              // the clock page leaves a free font set
  tft.setTextColor(C_ICE, C_BG); drawTrackedCentered("REMINDER", 160, 30, 3);
  char txt[49], when[32];
  remAscii(remMsg, txt, sizeof(txt)); remWhen(t, when, sizeof(when));
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TXT, C_BG);
  int f = tft.textWidth(txt, 4) <= 300 ? 4 : 2;
  tft.drawString(txt, 160, 100, f);
  tft.setTextColor(C_ICE, C_BG); tft.drawString(when, 160, 140, 2);
  if (pre) {
    char b[24];
    if (pre >= 1440) snprintf(b, sizeof(b), "IN %d DAY%s", pre / 1440, pre >= 2880 ? "S" : "");
    else if (pre >= 60) snprintf(b, sizeof(b), "IN %d H", pre / 60);
    else snprintf(b, sizeof(b), "IN %d MIN", pre);
    tft.drawString(b, 160, 160, 2);
  }
  tft.setTextColor(C_DIM, C_BG); tft.drawString("TAP TO DISMISS", 160, 210, 2);
}

static void remFire(int i, uint32_t t) {
  snprintf(remMsg, sizeof(remMsg), "%s", rems[i].n);
  remShow = true; remRingUntil = millis() + REM_RING_MS; remLastBeep = 0;
  Serial.printf("reminder: %s\n", remMsg);
  drawRemAlert(t, rems[i].pre);
}

void remDismiss() {
  if (!remShow) return;
  remShow = false; remRingUntil = 0; remMsg[0] = 0; noTone(BUZZER);
  if (currentPage == PG_SETTINGS) settingsView = 0;
  showPage();
}

// call once a second: fires reminders on the minute, drops one-time ones that are over, beeps while ringing
void remTick(const DateTime& n) {
  if (remShow && remRingUntil && millis() < remRingUntil && millis() - remLastBeep > 4000) { playTone(alertTone); remLastBeep = millis(); }
  static int lastMin = -1;
  if (n.minute() == lastMin) return;
  lastMin = n.minute();
  for (int i = 0; i < remN; i++) {
    DateTime at = n + TimeSpan(rems[i].pre * 60L);
    if (at.hour() == rems[i].h && at.minute() == rems[i].mi && remDay(rems[i], at)) remFire(i, at.unixtime() - at.second());
  }
  bool gone = false;
  for (int i = remN - 1; i >= 0; i--) {
    if (rems[i].rp != REP_ONCE || remNext(rems[i], n)) continue;
    memmove(rems + i, rems + i + 1, (remN - i - 1) * sizeof(Rem)); remN--; gone = true;
  }
  if (gone) remSave();
  if (currentPage == PG_CLOCK && !covered()) drawNextReminder(n);
}

// ---- phone API helpers (web_server.h) ----
bool remAdd(const char* txt, int y, int mo, int d, int h, int mi, int rp, int pre) {
  if (remN >= REM_MAX || !txt[0]) return false;
  Rem& r = rems[remN];
  size_t k = 0;
  for (; txt[k] && k < sizeof(r.n) - 1; k++) r.n[k] = txt[k];
  if (((uint8_t)txt[k] & 0xC0) == 0x80) {                            // cut inside a UTF-8 character: drop all of it
    while (k && ((uint8_t)r.n[k - 1] & 0xC0) == 0x80) k--;
    if (k) k--;
  }
  r.n[k] = 0;
  if (!k) return false;
  r.y = y; r.mo = mo; r.d = min(d, 31); r.h = h; r.mi = mi; r.rp = rp; r.pre = pre;
  remN++; remSave();
  if (currentPage == PG_CLOCK && !covered()) drawNextReminder(rtc.now());
  return true;
}
void remDel(int i) {
  if (i < 0 || i >= remN) return;
  memmove(rems + i, rems + i + 1, (remN - i - 1) * sizeof(Rem)); remN--; remSave();
  if (currentPage == PG_CLOCK && !covered()) drawNextReminder(rtc.now());
}

#endif
