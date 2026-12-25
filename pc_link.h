#ifndef PC_LINK_H
#define PC_LINK_H

#include <stdarg.h>
#include <WiFi.h>
#include "globals.h"

// ---- PC link: the app in pc/ keeps one TCP connection to Sleepy (port PC_PORT, same WiFi) ----
// Nothing listens on the PC. UTF-8 text lines, fields split by TAB. The first line must be HI with the phone PIN.
//   PC -> Sleepy   HI  pin name version
//                  ST  key=value|detail ...                                  numbers for the PC page (METRICS keys)
//                  MD  state pos len vol mute accent track app title artist  state 0 nothing, 1 playing, 2 paused; pos or vol -1 = unknown
//                  IM  slot w h bytes rtl     then that many raw bytes       slot 0 title, 1 artist (4-bit masks), 2 cover (RGB565),
//                                                                            3 what you said to Windy, 4 her answer (masks); 0 bytes = none
//                  MU  mic sound                                             1 = muted
//                  WY  state                                                 Windy: 0 away, 1 listening, 2 thinking, 3 speaking
//                  RE  number ok message                                     how a button went
//                  .                                                         keep-alive
//   Sleepy -> PC   OK / NO reason                                            reason: pin, locked, other (another PC took over)
//                  RU  number type value label                               run a button (line breaks in value travel as \x1f)
//                  MC  command value                                         toggle next prev vol+ vol- mute, seek <seconds>
//                  WA  page keys                                             what is on the screen, so the PC measures nothing else
#define PC_TIMEOUT 15000UL       // no sign of life for this long = gone (the PC sends something every 5 s)

WiFiServer pcServer(PC_PORT);
static WiFiClient pcCli, pcNew;                         // the linked PC, and a caller that still has to send its PIN
static char pcLine[900], newLine[120]; static int pcLen = 0, newLen = 0;
static unsigned long pcSeen = 0, pcPing = 0, newAt = 0;
char pcName[33] = "";
int  pcSeq = 0, pcReSeq = 0; bool pcReOk = true; char pcReMsg[48] = "";     // last button sent, and how it went

// ---- numbers from the PC, plus Sleepy's own sensors ----
// hi: full scale; negative = follows the data, but at least that much. low: small values are the bad ones.
// ` prints as a degree sign in TFT_eSPI's fonts 2 and 4.
struct Metric { const char* key; const char* name; const char* unit; int16_t hi; bool low; };
const Metric METRICS[] = {
  {"cpu", "CPU", "%", 100, false},          {"cput", "CPU TEMP", "`C", 100, false},   {"ram", "RAM", "%", 100, false},
  {"gpu", "GPU", "%", 100, false},          {"gput", "GPU TEMP", "`C", 100, false},   {"vram", "VRAM", "%", 100, false},
  {"gpuw", "GPU POWER", "W", -100, false},   {"fps", "FPS", "", -60, true},        {"ping", "PING", "MS", -60, false},
  {"down", "DOWNLOAD", "MB/S", -1, false},  {"up", "UPLOAD", "MB/S", -1, false},     {"disk", "DISK", "%", 100, false},
  {"bat", "BATTERY", "%", 100, true},       {"cl5", "CLAUDE 5H", "%", 100, false},   {"cl7", "CLAUDE WEEK", "%", 100, false},
  {"rt", "ROOM", "`C", 40, false},           {"rh", "HUMIDITY", "%", 100, false},     {"rc", "ROOM CO2", "PPM", 2000, false},
};
const int METRIC_N = sizeof(METRICS) / sizeof(METRICS[0]), METRIC_ROOM = METRIC_N - 3;    // the last three are Sleepy's own
float pcVal[METRIC_N]; char pcDet[METRIC_N][22]; static unsigned long pcValAt[METRIC_N];

int metricFind(const char* key, size_t n) {
  for (int i = 0; i < METRIC_N; i++) if (strlen(METRICS[i].key) == n && !strncmp(METRICS[i].key, key, n)) return i;
  return -1;
}
bool metricFresh(int m) { return pcValAt[m] && (m >= METRIC_ROOM || millis() - pcValAt[m] < 25000UL); }
static void metricSet(int m, float v, const char* detail) { pcVal[m] = v; pcValAt[m] = millis(); copyText(pcDet[m], detail, sizeof(pcDet[m])); }

// Sleepy's own readings as metrics; called after each 30 s sample
void pcRoom() {
  int i = (histHead + HIST - 1) % HIST;
  if (!isnan(hTemp[i])) metricSet(METRIC_ROOM, hTemp[i], "");
  if (!isnan(hHum[i]))  metricSet(METRIC_ROOM + 1, hHum[i], "");
  metricSet(METRIC_ROOM + 2, hAir[i], co2Sim ? "no sensor" : "");
}

// ---- what is playing ----
struct Media { int st, pos, len, vol, track; bool mute; uint16_t accent; unsigned long at; char app[20], title[96], artist[80]; } media;
#define COVER 112
struct Pic { uint8_t* buf; uint32_t cap; int w, h; bool rtl, ok; };
Pic pic[5] = { {nullptr, 256 * 26, 0, 0, false, false}, {nullptr, 256 * 20, 0, 0, false, false}, {nullptr, COVER * COVER * 2, 0, 0, false, false},   // title and artist up to 512 px wide
               {nullptr, 152 * 20, 0, 0, false, false}, {nullptr, 152 * 88, 0, 0, false, false} };                                                    // Windy: up to 304 px wide
bool micMuted = false, sndMuted = false;                // on the PC; the deck shows them in red
static int rawSlot = -1; static uint32_t rawNeed = 0, rawGot = 0; static bool rawKeep = false;     // picture bytes still to come

// page_media.h / page_deck.h
void mediaChanged(bool newTrack, bool newState);
void mediaPic(int slot);
void deckResult();
void deckMutes();
void windySet(int state);
void windyPic(int slot);

static bool showing(int page) { return currentPage == page && !covered(); }
static bool past(unsigned long t) { return (long)(millis() - t) >= 0; }      // also right when millis() wraps
static void pcRedraw() { if (showing(PG_DECK) || showing(PG_MEDIA) || showing(PG_PC)) showPage(); }

void pcDrop() {
  pcCli.stop();
  if (!pcOn) return;
  pcOn = false; rawNeed = 0; pcLen = 0; media.st = 0; micMuted = sndMuted = false;
  windySet(0);
  Serial.println("PC link closed");
  pcRedraw();
}

// one line to the PC
static void pcSend(const char* fmt, ...) {
  if (!pcOn) return;
  char b[320]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof(b) - 1, fmt, a); va_end(a);
  if (n < 0 || n >= (int)sizeof(b) - 1) return;
  b[n++] = '\n';
  if (pcCli.write((const uint8_t*)b, n) != (size_t)n) pcDrop();
}
void pcMedia(const char* cmd, int value) { pcSend("MC\t%s\t%d", cmd, value); }
void pcRun(const char* type, const String& value, const char* label) {
  String v = value; v.replace("\n", "\x1f");
  pcSend("RU\t%d\t%s\t%s\t%s", ++pcSeq, type, v.c_str(), label);
}

static int splitTabs(char* s, char** f, int max) {
  int n = 0;
  while (n < max) { f[n++] = s; char* t = strchr(s, '\t'); if (!t) break; *t = 0; s = t + 1; }
  for (int i = n; i < max; i++) f[i] = (char*)"";
  return n;
}

static void mediaIn(char** f) {
  int st = constrain(atoi(f[1]), 0, 2), track = atoi(f[7]);
  bool newTrack = track != media.track, newState = (st == 0) != (media.st == 0);
  int len = atoi(f[3]);
  media.st = st; media.pos = constrain(atoi(f[2]), -1, 359999); media.len = len > 0 && len < 360000 ? len : 0; media.at = millis();   // over 100 h = a live stream
  media.vol = constrain(atoi(f[4]), -1, 100); media.mute = f[5][0] == '1'; media.accent = atoi(f[6]); media.track = track;
  copyText(media.app, f[8], sizeof(media.app)); copyText(media.title, f[9], sizeof(media.title)); copyText(media.artist, f[10], sizeof(media.artist));
  if (newTrack) for (int i = 0; i < 3; i++) pic[i].ok = false;
  if (showing(PG_MEDIA)) mediaChanged(newTrack, newState);
}

static void picShow(int slot) { if (slot >= 3) windyPic(slot); else if (showing(PG_MEDIA)) mediaPic(slot); }
// a picture follows: read it into its buffer (kept for redraws), or skip it if it doesn't fit
static bool picIn(char** f) {
  int slot = atoi(f[1]), w = atoi(f[2]), h = atoi(f[3]); long n = atol(f[4]);
  if (n < 0 || n > 200000) return false;                // nonsense: drop the link
  if (!n) { if (slot >= 0 && slot < 5) { pic[slot].ok = false; picShow(slot); } return true; }        // there is none
  rawNeed = n; rawGot = 0; rawSlot = slot; rawKeep = false;
  if (slot < 0 || slot > 4 || w < 1 || h < 1 || w > 512 || h > COVER) return true;
  Pic& p = pic[slot];
  if (n != (slot == 2 ? w * h * 2 : (w + 1) / 2 * h) || (uint32_t)n > p.cap) return true;
  if (!p.buf) p.buf = (uint8_t*)malloc(p.cap);           // once, then kept: no heap churn per song
  if (!p.buf) return true;
  p.ok = false; p.w = w; p.h = h; p.rtl = f[5][0] == '1'; rawKeep = true;
  return true;
}

static void lineIn(char* s) {
  char* f[24]; int n = splitTabs(s, f, 24);
  if (!strcmp(f[0], "ST")) {
    for (int i = 1; i < n; i++) {
      char* eq = strchr(f[i], '='); if (!eq) continue;
      int m = metricFind(f[i], eq - f[i]); if (m < 0 || m >= METRIC_ROOM) continue;
      char* bar = strchr(eq, '|'); if (bar) *bar++ = 0;
      metricSet(m, atof(eq + 1), bar ? bar : "");
    }
    if (showing(PG_PC)) pcTiles(true);
  }
  else if (!strcmp(f[0], "MD")) mediaIn(f);
  else if (!strcmp(f[0], "IM")) { if (!picIn(f)) pcDrop(); }
  else if (!strcmp(f[0], "RE")) {
    pcReSeq = atoi(f[1]); pcReOk = f[2][0] == '1'; copyText(pcReMsg, f[3], sizeof(pcReMsg));
    if (showing(PG_DECK)) deckResult();
  }
  else if (!strcmp(f[0], "MU")) { micMuted = f[1][0] == '1'; sndMuted = f[2][0] == '1'; deckMutes(); }
  else if (!strcmp(f[0], "WY")) windySet(constrain(atoi(f[1]), 0, 3));
}

// tell the PC which page is up and which numbers it shows
void pcWant() {
  static const char* const PAGE[PAGES] = {"clock", "sensors", "chart", "deck", "media", "pc", "settings"};
  if (!pcOn) return;
  char keys[80];
  tileKeys(keys, sizeof(keys));
  pcSend("WA\t%s\t%s", PAGE[currentPage], keys);
}

// a caller sent its first line: let it in if the PIN is right (it replaces a PC that is linked already)
static void pcHello() {
  static PinGate gate = {0, 0};
  char* f[4]; splitTabs(newLine, f, 4);
  int r = strcmp(f[0], "HI") ? 1 : pinTry(gate, f[1]);
  if (r) { pcNew.print(r == 2 ? "NO\tlocked\n" : "NO\tpin\n"); pcNew.stop(); return; }
  if (pcOn) { pcCli.print("NO\tother\n"); pcCli.stop(); }   // so that two PCs don't take turns forever
  pcCli = pcNew; pcNew = WiFiClient();
  pcOn = true; pcLen = 0; rawNeed = 0; pcSeen = pcPing = millis(); media.st = 0; media.track = 0;
  copyText(pcName, f[2], sizeof(pcName));
  Serial.printf("PC linked: %s\n", pcName);
  pcSend("OK\t1");
  pcWant();
  pcRedraw();
}

// call every loop()
void pcTick() {
  if (pcNew.connected()) {
    while (pcNew.available()) {
      int c = pcNew.read();
      if (c == '\n') { newLine[newLen] = 0; pcHello(); break; }
      if (newLen < (int)sizeof(newLine) - 1) newLine[newLen++] = c;
    }
    if (pcNew.connected() && millis() - newAt > 3000) pcNew.stop();
  } else if (pcServer.hasClient()) {
    pcNew = pcServer.accept(); pcNew.setNoDelay(true); newAt = millis(); newLen = 0;
  }
  if (!pcOn) return;
  if (!pcCli.connected()) { pcDrop(); return; }

  int budget = 12000;                                    // bytes per loop, so a cover never blocks the touch screen
  while (pcOn && budget > 0 && pcCli.available() > 0) {
    pcSeen = millis();
    if (rawNeed) {
      static uint8_t skip[256];
      int n = rawKeep ? pcCli.read(pic[rawSlot].buf + rawGot, min(rawNeed, (uint32_t)1400)) : pcCli.read(skip, min(rawNeed, (uint32_t)sizeof(skip)));
      if (n <= 0) break;
      rawGot += n; rawNeed -= n; budget -= n;
      if (!rawNeed && rawKeep) { pic[rawSlot].ok = true; picShow(rawSlot); }
      continue;
    }
    int c = pcCli.read(); budget--;
    if (c == '\n') { if (pcLen < (int)sizeof(pcLine)) { pcLine[pcLen] = 0; lineIn(pcLine); } pcLen = 0; }   // a line that was too long is dropped
    else if (pcLen < (int)sizeof(pcLine)) pcLine[pcLen++] = c;
  }
  if (!pcOn) return;
  if (millis() - pcSeen > PC_TIMEOUT) pcDrop();
  else if (millis() - pcPing > 5000) { pcPing = millis(); pcSend("."); }
}

#endif
