#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <WiFi.h>
#include <FS.h>
using fs::FS;                 // TFT_eSPI pulls FS.h in first; WebServer.h needs FS in the global namespace
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include "globals.h"
#include "web_ui.h"
#include "web_icon.h"
#include "scores.h"
#include "reminders.h"
#include "pc_link.h"
#include "page_deck.h"
#include "page_media.h"
#include "page_pc.h"

// Phone control. On home WiFi: http://sleepy.local (or the IP shown on the WIFI screen).
// No WiFi for AP_FALLBACK_MS: opens hotspot AP_SSID, join it and the page opens by itself (or 192.168.4.1).
// It keeps retrying the saved network and closes the hotspot once that works.
// Every /api call needs the 6-digit PIN shown on the MORE screen (5 wrong tries = 30 s lockout).
#define HOST_NAME      "sleepy"
#define AP_SSID        "Sleepy"
#define AP_FALLBACK_MS 15000UL

WebServer server(80);
DNSServer dns;
bool mdnsOn = false;

static bool argInt(const char* k, int lo, int hi, int& out) {
  if (!server.hasArg(k)) return false;
  out = constrain(server.arg(k).toInt(), lo, hi);
  return true;
}

static bool authed() {
  static PinGate gate = {0, 0};
  int r = pinTry(gate, server.arg("pin").c_str());
  if (!r) return true;
  if (r == 2) server.send(429, "application/json", "{\"err\":\"locked\"}");
  else        server.send(401, "application/json", "{\"err\":\"pin\"}");
  return false;
}

static String jsonEsc(const String& in) {
  String o; o.reserve(in.length() + 4);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c >= 0x20) o += c;
  }
  return o;
}

static void sendState() {                                   // the caller has checked the PIN
  DateTime n = rtc.now();
  float t = sht.readTemperature(), h = sht.readHumidity();
  char ts[12] = "null", hs[12] = "null";
  if (!isnan(t)) snprintf(ts, sizeof(ts), "%.1f", t);
  if (!isnan(h)) snprintf(hs, sizeof(hs), "%.0f", h);
  long left = pomoActive ? (long)(pomoEndMs - millis()) / 1000 : 0;
  if (left < 0) left = 0;

  float ppm = readMQ135PPM();
  bool ok = !isnan(t) && !isnan(h);
  Score r = ok ? roomScore(t, h, ppm) : Score{-1, 0, 0, 0, 0};
  int sh = 0, ss = sleepNightScore(sh);
  bool sta = WiFi.status() == WL_CONNECTED;
  String ssid = jsonEsc(sta ? WiFi.SSID() : String(""));
  String ip = sta ? WiFi.localIP().toString() : String("");
  String rm = jsonEsc(remShow ? String(remMsg) : String(""));

  char b[1300];
  int len = snprintf(b, sizeof(b),
    "{\"t\":%s,\"h\":%s,\"ppm\":%d,\"lgt\":%d,"
    "\"time\":\"%02d:%02d:%02d\",\"date\":\"%04d-%02d-%02d\","
    "\"lon\":%d,\"lh\":%d,\"lb\":%d,\"ab\":%d,\"mb\":%d,"
    "\"so\":%d,\"bed\":\"%02d:%02d\",\"wake\":\"%02d:%02d\","
    "\"pa\":%d,\"pp\":%d,\"left\":%ld,\"pw\":%d,\"pb\":%d,\"th\":%d,\"dk\":%d,\"ap\":%d,"
    "\"rs\":%d,\"rt\":%d,\"rh\":%d,\"rc\":%d,\"ss\":%d,\"sn\":%d,\"tip\":\"%s\","
    "\"sta\":%d,\"ssid\":\"%s\",\"ip\":\"%s\",\"al\":\"%s\",\"ae\":%d,\"wl\":%d,\"ac\":%d,\"at\":%d,\"aq\":%d,\"wr\":%d,\"wk\":%d,\"wc\":%d,\"rm\":\"%s\",\"pg\":%d,\"dl\":%d,\"pc\":%d,\"ma\":%d,\"wy\":%d}",
    ts, hs, (int)ppm, readLightPct(),
    n.hour(), n.minute(), n.second(), n.year(), n.month(), n.day(),
    lightOn, lightHue, lightBri, autoBri, manualBri,
    schedOn, bedH, bedM, wakeH, wakeM,
    pomoActive, pomoPhase, left, pomoWork, pomoBreak, currentTheme, darkMode, apOn,
    r.total, r.t, r.h, r.c, ss, sh, ok ? scoreTip(t, h, ppm, r) : "Sensor not reading.",
    sta, ssid.c_str(), ip.c_str(), alertMsg ? alertMsg : "", alertsOn, wakeLight,
    alertCo2, alertTemp, alertQuiet, wakeRamp, wakeHold, wakeCol, rm.c_str(), currentPage, deckLayer, pcOn, autoMedia, showWindy);
  if (len >= (int)sizeof(b)) { server.send(500, "application/json", "{\"err\":\"state too long\"}"); return; }
  server.send(200, "application/json", b);
}

static void applySet() {
  int v;
  bool light = false, redrawAll = false;

  if (argInt("lon", 0, 1, v))   { lightOn  = v; light = true; }
  if (argInt("lh", 0, 255, v))  { lightHue = v; light = true; }
  if (argInt("lb", 0, 255, v))  { lightBri = v; light = true; }
  if (light) { activePreset = -1; lightDirty = true; applyLight(); }

  if (argInt("ab", 0, 1, v))    { autoBri = v;   custDirty = true; }
  if (argInt("mb", 0, 255, v))  { manualBri = v; custDirty = true; }
  if (argInt("alr", 0, 1, v))   { alertsOn = v; custDirty = true; if (!v) alertMsg = nullptr; }
  if (argInt("wl", 0, 1, v))    { wakeLight = v; custDirty = true; }
  if (argInt("ac", 600, 3000, v)) { alertCo2 = v;  custDirty = true; }
  if (argInt("at", 20, 35, v))  { alertTemp = v;  custDirty = true; }
  if (argInt("aq", 0, 1, v))    { alertQuiet = v; custDirty = true; }
  if (argInt("wr", 5, 60, v))   { wakeRamp = v;   custDirty = true; }
  if (argInt("wk", 0, 60, v))   { wakeHold = v;   custDirty = true; }
  if (argInt("wc", 0, 3, v))    { wakeCol = v;    custDirty = true; }
  if (argInt("ma", 0, 1, v))    { autoMedia = v;  custDirty = true; }
  if (argInt("wy", 0, 1, v))    { showWindy = v;  custDirty = true; }
  if (server.hasArg("np")) {                                  // new phone PIN: exactly 6 digits
    String n = server.arg("np"); bool ok = n.length() == 6;
    for (int i = 0; ok && i < 6; i++) ok = isDigit(n[i]);
    if (ok) { n.toCharArray(webPin, 8); savePin(); }
  }
  if (server.hasArg("apw")) {                                 // new hotspot password: 8-63 chars
    String n = server.arg("apw");
    if (n.length() >= 8 && n.length() <= 63) { n.toCharArray(apPass, 64); custDirty = true; }
  }

  bool sched = false;
  if (argInt("so", 0, 1, v))    { schedOn = v; sched = true; }
  if (argInt("bh", 0, 23, v))   { bedH  = v;   sched = true; }
  if (argInt("bm", 0, 59, v))   { bedM  = v;   sched = true; }
  if (argInt("wh", 0, 23, v))   { wakeH = v;   sched = true; }
  if (argInt("wm", 0, 59, v))   { wakeM = v;   sched = true; }
  if (sched) schedDirty = true;

  if (argInt("pw", 1, 60, v))   { pomoWork  = v; pomoDirty = true; }
  if (argInt("pb", 1, 30, v))   { pomoBreak = v; pomoDirty = true; }
  if (argInt("pa", 0, 1, v)) {
    pomoRinging = false; noTone(BUZZER);
    pomoActive = v; pomoPhase = 0;
    if (v) pomoEndMs = millis() + (unsigned long)pomoWork * 60000UL;
  }

  bool theme = false;
  if (argInt("dk", 0, 1, v))    { darkMode = v; theme = true; }
  if (argInt("th", 0, 11, v))   { currentTheme = v; theme = true; }
  if (theme) { applyTheme(currentTheme); custDirty = true; redrawAll = true; }

  if (server.hasArg("y")) {                                   // set clock from the phone
    int y, mo, d, h, mi, s;
    if (argInt("y", 2000, 2099, y) && argInt("mo", 1, 12, mo) && argInt("d", 1, 31, d) &&
        argInt("h", 0, 23, h) && argInt("mi", 0, 59, mi) && argInt("s", 0, 59, s)) {
      rtc.adjust(DateTime(y, mo, d, h, mi, s));
      redrawAll = true;
    }
  }

  if (argInt("dl", 0, DK_LAYERS - 1, v)) deckSetLayer(v);        // deck layer
  if (argInt("pg", 0, PAGES - 1, v)) {                           // show a page (PG_... in config.h)
    if (covered()) { currentPage = v; settingsView = 0; autoFrom = -1; autoArmed = false; } else goPage(v);
    return;
  }

  // keep the device screen in step (not while someone is touching it, never the WiFi screen: it rescans)
  if (millis() - lastTouchMs < 2000 || covered()) return;
  if (redrawAll) { if (currentPage == PG_SETTINGS) settingsView = 0; showPage(); }
  else if (currentPage == PG_SETTINGS && settingsView > 0 && settingsView != 6) openView();
}

// 2 h of 30 s samples (temp x10) + the 7-day hourly log, for the charts and the AI analysis
static void sendHistory() {
  if (!authed()) return;
  String s; s.reserve(11000);
  s += "{\"step\":30,\"n\":"; s += histCount;
  int start = (histHead - histCount + HIST) % HIST;
  auto arr = [&](const char* k, const float* a, float mul) {
    s += ",\""; s += k; s += "\":[";
    for (int i = 0; i < histCount; i++) {
      float v = a[(start + i) % HIST];
      if (i) s += ',';
      if (isnan(v)) s += "null"; else s += (int)lroundf(v * mul);
    }
    s += ']';
  };
  arr("t", hTemp, 10); arr("h", hHum, 1); arr("p", hAir, 1); arr("l", hLgt, 1);
  s += ",\"log\":[";                                   // [hours since epoch, temp x10, hum, ppm, light]
  for (int i = 0; i < hourN; i++) {
    if (i) s += ',';
    s += '['; s += hourLog[i].hr; s += ','; s += hourLog[i].t10; s += ','; s += hourLog[i].h;
    s += ','; s += hourLog[i].ppm; s += ','; s += hourLog[i].lgt; s += ']';
  }
  s += "]}";
  server.send(200, "application/json", s);
}

// reminders: GET lists them; POST add=1&n=&y=&mo=&d=&h=&mi=&rp=&pre= adds, del=<index> deletes, ok=1 dismisses the ringing one.
// The list's "nx" is the next time each one happens (Sleepy's local time as seconds, read it as UTC).
static void sendRem() {
  if (!authed()) return;
  int v, y, mo, d, h, mi, rp, pre;
  bool err = false;
  if (server.method() == HTTP_POST) {
    if (server.hasArg("add")) {
      err = !(argInt("y", 2000, 2099, y) && argInt("mo", 1, 12, mo) && argInt("d", 1, 31, d) && argInt("h", 0, 23, h) &&
              argInt("mi", 0, 59, mi) && argInt("rp", 0, 4, rp) && argInt("pre", 0, 10080, pre)) ||
            !remAdd(server.arg("n").c_str(), y, mo, d, h, mi, rp, pre);
    }
    if (argInt("del", 0, REM_MAX - 1, v) && v < remN && server.arg("n") == rems[v].n) remDel(v);   // text must match: the list may have shifted
    if (server.hasArg("ok")) remDismiss();
  }
  DateTime n = rtc.now();
  String s; s.reserve(160 * remN + 40);
  s += err ? "{\"err\":\"full\",\"r\":[" : "{\"r\":[";
  for (int i = 0; i < remN; i++) {
    const Rem& r = rems[i];
    char b[120];
    snprintf(b, sizeof(b), "%s{\"y\":%d,\"mo\":%d,\"d\":%d,\"h\":%d,\"mi\":%d,\"rp\":%d,\"pre\":%d,\"nx\":%lu,\"n\":\"",
      i ? "," : "", r.y, r.mo, r.d, r.h, r.mi, r.rp, r.pre, (unsigned long)remNext(r, n));
    s += b; s += jsonEsc(String(r.n)); s += "\"}";
  }
  s += "]}";
  server.send(200, "application/json", s);
}

// light schedule: GET lists it; POST add=1&h=&mi=&days=(1-127)&on=&hue=&bri= adds, del=<index>&t=HH:MM deletes
static void sendLsch() {
  if (!authed()) return;
  int v, h, mi, days, on, hue, bri;
  bool err = false;
  if (server.method() == HTTP_POST) {
    if (server.hasArg("add"))
      err = !(argInt("h", 0, 23, h) && argInt("mi", 0, 59, mi) && argInt("days", 1, 127, days) && argInt("on", 0, 1, on)) ||
            !lschAdd(h, mi, days, on, argInt("hue", 0, 255, hue) ? hue : lightHue, argInt("bri", 0, 255, bri) ? bri : lightBri);
    if (argInt("del", 0, LS_MAX - 1, v) && v < lsN) {
      char t[6]; snprintf(t, sizeof(t), "%02d:%02d", lsch[v].h, lsch[v].mi);
      if (server.arg("t") == t) lschDel(v);                    // time must match: the list may have shifted
    }
  }
  String s = err ? "{\"err\":\"full\",\"l\":[" : "{\"l\":[";
  for (int i = 0; i < lsN; i++) {
    char b[90];
    snprintf(b, sizeof(b), "%s{\"h\":%d,\"mi\":%d,\"days\":%d,\"on\":%d,\"hue\":%d,\"bri\":%d}",
      i ? "," : "", lsch[i].h, lsch[i].mi, lsch[i].days, lsch[i].on, lsch[i].hue, lsch[i].bri);
    s += b;
  }
  s += "]}";
  server.send(200, "application/json", s);
}

// one line of text from a request: no control characters, tabs become spaces (tabs separate the saved fields)
static String argText(const char* k, bool lines) {
  String in = server.arg(k), o; o.reserve(in.length());
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '\t') o += ' ';
    else if ((uint8_t)c >= 0x20 && c != 0x7f) o += c;
    else if (c == '\n' && lines) o += c;
  }
  o.trim();
  return o;
}

// macro deck: GET ly=0-3 lists a layer. POST ly,k with t,i,c,l,v saves a button, del=1 empties it, to=<layer*12+button>
// swaps it with another one, run=1 presses it (the PC's answer shows up in /api/pc "re").
static void sendDeck() {
  if (!authed()) return;
  int ly = 0, k, v, ic = 0, co = 0; const char* err = nullptr;
  argInt("ly", 0, DK_LAYERS - 1, ly);
  if (server.method() == HTTP_POST && argInt("k", 0, DK_KEYS - 1, k)) {
    if (server.hasArg("run")) err = deckRun(ly, k);
    else if (server.hasArg("del")) { if (!deckStore(ly, k, "0")) err = "Storage is full"; }
    else if (argInt("to", 0, DK_LAYERS * DK_KEYS - 1, v)) {
      String a = deckRaw(ly, k), b = deckRaw(v / DK_KEYS, v % DK_KEYS);
      if (!deckStore(ly, k, b) || !deckStore(v / DK_KEYS, v % DK_KEYS, a)) { deckStore(ly, k, a); err = "Storage is full"; }
      deckRedraw(v / DK_KEYS);
    } else {
      int t = 0; String val = argText("v", true);
      for (int i = 1; i < DK_TYPES; i++) if (server.arg("t") == DK_TYPE[i]) t = i;
      argInt("i", 0, DECK_ICONS - 1, ic); argInt("c", 0, DK_COLORS - 1, co);
      if (!t || !val.length()) err = "Nothing to do";
      else if (val.length() > DK_VALUE) err = "Too long";
      else {
        char lb[25]; copyText(lb, argText("l", false).c_str(), sizeof(lb));
        if (!deckStore(ly, k, String(t) + '\t' + ic + '\t' + co + '\t' + lb + '\t' + val)) err = "Storage is full";
      }
    }
    if (!server.hasArg("run")) deckRedraw(ly);
  }
  String s; s.reserve(1500);
  s += "{\"ly\":"; s += ly; s += ",\"seq\":"; s += pcSeq;
  if (err) { s += ",\"err\":\""; s += err; s += '"'; }
  s += ",\"k\":[";
  for (int i = 0; i < DK_KEYS; i++) {
    const DeckKey& d = deck[ly][i];
    if (i) s += ',';
    if (d.type == DK_NONE) { s += '0'; continue; }
    s += "{\"t\":\""; s += DK_TYPE[d.type]; s += "\",\"i\":"; s += d.icon; s += ",\"c\":"; s += d.color;
    s += ",\"l\":\""; s += jsonEsc(d.label); s += "\",\"v\":\""; s += jsonEsc(deckValue(ly, i)); s += "\"}";
  }
  s += "]}";
  server.send(200, "application/json", s);
}

// PC link: GET tells if a PC is linked, what it plays, its numbers and the tiles on the PC page.
// POST tiles=metric:style:colour:warn,... changes the tiles; mc=<command>&v= is a media button.
static void sendPc() {
  if (!authed()) return;
  static const char* const MC[] = {"toggle", "next", "prev", "vol+", "vol-", "mute", "seek"};
  const char* err = nullptr; int v = 0;
  if (server.method() == HTTP_POST) {
    if (server.hasArg("tiles") && !tilesSet(server.arg("tiles").c_str())) err = "Not saved";
    argInt("v", 0, 86400, v);
    for (const char* c : MC) if (server.arg("mc") == c) pcMedia(c, v);
  }
  char t[120]; tilesText(t, sizeof(t));
  String s; s.reserve(1400);
  s += "{\"on\":"; s += pcOn ? 1 : 0; s += ",\"name\":\""; s += jsonEsc(pcName);
  s += "\",\"tiles\":\""; s += t; s += '"';
  if (err) { s += ",\"err\":\""; s += err; s += '"'; }
  s += ",\"re\":["; s += pcReSeq; s += ','; s += pcReOk ? 1 : 0; s += ",\""; s += jsonEsc(pcReMsg); s += "\"],\"val\":{";
  bool first = true;
  for (int i = 0; i < METRIC_N; i++) {
    if (!metricFresh(i)) continue;
    char b[24]; snprintf(b, sizeof(b), "%s\"%s\":[%.1f,\"", first ? "" : ",", METRICS[i].key, pcVal[i]); first = false;
    s += b; s += jsonEsc(pcDet[i]); s += "\"]";
  }
  s += "},\"md\":{\"st\":"; s += pcOn ? media.st : 0;
  if (pcOn && media.st) {
    char b[80]; snprintf(b, sizeof(b), ",\"pos\":%d,\"len\":%d,\"vol\":%d,\"mute\":%d,\"app\":\"", mediaPos(), media.len, media.vol, media.mute);
    s += b; s += jsonEsc(media.app); s += "\",\"title\":\""; s += jsonEsc(media.title); s += "\",\"artist\":\""; s += jsonEsc(media.artist); s += '"';
  }
  s += "}}";
  server.send(200, "application/json", s);
}

// device facts for the Settings tab
static void sendInfo() {
  if (!authed()) return;
  char b[240];
  snprintf(b, sizeof(b), "{\"up\":%lu,\"rssi\":%d,\"heap\":%u,\"fw\":\"%s %s\",\"sim\":%d,\"logn\":%d}",
    millis() / 1000UL, WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0, (unsigned)ESP.getFreeHeap(), __DATE__, __TIME__, co2Sim, hourN);
  server.send(200, "application/json", b);
}

// erase every saved setting, the WiFi login and the history, then reboot (needs confirm=1)
static void doReset() {
  if (!authed()) return;
  if (server.arg("confirm") != "1") { server.send(400, "application/json", "{\"err\":\"confirm\"}"); return; }
  prefs.begin(NVS_NS, false); prefs.clear(); prefs.end();
  server.send(200, "application/json", "{\"ok\":1}");
  delay(400); ESP.restart();
}

// WiFi setup from the phone: /api/scan?go=1 starts a scan, /api/scan returns it, POST /api/wifi joins
static char pSsid[33], pPass[65]; static unsigned long pendAt = 0;   // join in progress

static void sendScan() {
  if (!authed()) return;
  if (server.hasArg("go")) { WiFi.scanDelete(); WiFi.scanNetworks(true, true); server.send(200, "application/json", "{\"busy\":1}"); return; }
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) { server.send(200, "application/json", "{\"busy\":1}"); return; }
  String s = "{\"busy\":0,\"nets\":[";
  bool first = true;
  for (int i = 0; i < n && i < 20; i++) {
    if (!WiFi.SSID(i).length()) continue;                // hidden
    if (!first) s += ',';
    first = false;
    s += "{\"s\":\""; s += jsonEsc(WiFi.SSID(i)); s += "\",\"r\":"; s += WiFi.RSSI(i);
    s += ",\"o\":"; s += (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? 1 : 0; s += '}';
  }
  s += "]}";
  WiFi.scanDelete();
  server.send(200, "application/json", s);
}

static void joinWifi() {
  if (!authed()) return;
  String ss = server.arg("ssid"), pw = server.arg("pass");
  if (!ss.length() || ss.length() > 32 || pw.length() > 64) { server.send(400, "application/json", "{\"err\":\"bad\"}"); return; }
  strcpy(pSsid, ss.c_str()); strcpy(pPass, pw.c_str());
  WiFi.begin(pSsid, pPass);
  pendAt = millis();
  server.send(200, "application/json", "{\"ok\":1}");
}

static void startAp() {
  WiFi.mode(WIFI_AP_STA);                     // STA stays on so it keeps retrying the saved network
  WiFi.softAP(AP_SSID, apPass);
  dns.start(53, "*", WiFi.softAPIP());        // captive portal: any hostname lands on the page
  apOn = true;
  Serial.printf("hotspot %s up at %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

static void stopAp() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
}

void webBegin() {
  static const char* want[] = {"If-None-Match"};
  server.collectHeaders(want, 1);
  server.on("/", HTTP_GET, []() {                        // the screen and the PC link wait while the page is sent, so send it only when it changed
    server.sendHeader("ETag", WEB_ETAG); server.sendHeader("Cache-Control", "no-cache");
    if (server.header("If-None-Match") == WEB_ETAG) server.send(304);
    else server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
  });
  server.on("/manifest.json", HTTP_GET, []() {
    server.send(200, "application/manifest+json",
      "{\"name\":\"Sleepy\",\"short_name\":\"Sleepy\",\"start_url\":\"/\",\"display\":\"standalone\","
      "\"background_color\":\"#05070c\",\"theme_color\":\"#05070c\","
      "\"icons\":[{\"src\":\"/icon.png\",\"sizes\":\"192x192\",\"type\":\"image/png\"}]}");
  });
  server.on("/icon.png", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "image/png", (const char*)WEB_ICON, WEB_ICON_LEN);
  });
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.on("/api/state", HTTP_GET, []() { if (authed()) sendState(); });
  server.on("/api/history", HTTP_GET, sendHistory);
  server.on("/api/info", HTTP_GET, sendInfo);
  server.on("/api/reset", HTTP_POST, doReset);
  server.on("/api/scan", HTTP_GET, sendScan);
  server.on("/api/wifi", HTTP_POST, joinWifi);
  server.on("/api/rem", HTTP_ANY, sendRem);
  server.on("/api/lsch", HTTP_ANY, sendLsch);
  server.on("/api/deck", HTTP_ANY, sendDeck);
  server.on("/api/pc", HTTP_ANY, sendPc);
  server.on("/api/set", HTTP_POST, []() {
    if (!authed()) return;
    applySet(); sendState();
  });
  server.onNotFound([]() {
    if (apOn) { server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "not found");
  });
  server.begin();
  pcServer.begin();
}

// call every loop(): serves requests and switches between home WiFi and the hotspot
void webTick() {
  server.handleClient();
  if (apOn) dns.processNextRequest();

  static unsigned long lastChk = 0, lostSince = 0;
  unsigned long ms = millis();
  if (ms - lastChk < 2000) return;
  lastChk = ms;

  if (pendAt) {                                          // a join started from the phone
    if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == pSsid) {
      strcpy(wifiSSID, pSsid); strcpy(wifiPass, pPass); saveWifi();   // remember only a network that worked
      pendAt = 0;
    } else if (ms - pendAt > 20000) {
      pendAt = 0;
      if (wifiSSID[0]) WiFi.begin(wifiSSID, wifiPass);   // back to the saved network
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    lostSince = 0;
    if (apOn) stopAp();
    if (!mdnsOn && MDNS.begin(HOST_NAME)) { MDNS.addService("http", "tcp", 80); mdnsOn = true; Serial.printf("online at %s / http://%s.local\n", WiFi.localIP().toString().c_str(), HOST_NAME); }
  } else {
    if (mdnsOn) { MDNS.end(); mdnsOn = false; }
    if (!lostSince) lostSince = ms;
    if (!apOn && ms - lostSince >= AP_FALLBACK_MS) startAp();
  }
}

#endif
