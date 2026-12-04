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

// Phone control. On home WiFi: http://sleepy.local (or the IP shown on the WIFI screen).
// No WiFi for AP_FALLBACK_MS: opens hotspot AP_SSID, join it and the page opens by itself (or 192.168.4.1).
// It keeps retrying the saved network and closes the hotspot once that works.
#define HOST_NAME      "sleepy"
#define AP_SSID        "Sleepy"
#define AP_PASS        "sleepy1234"     // 8+ chars, change it
#define AP_FALLBACK_MS 15000UL

WebServer server(80);
DNSServer dns;
bool mdnsOn = false;

static bool argInt(const char* k, int lo, int hi, int& out) {
  if (!server.hasArg(k)) return false;
  out = constrain(server.arg(k).toInt(), lo, hi);
  return true;
}

static void sendState() {
  DateTime n = rtc.now();
  float t = sht.readTemperature(), h = sht.readHumidity();
  char ts[12] = "null", hs[12] = "null";
  if (!isnan(t)) snprintf(ts, sizeof(ts), "%.1f", t);
  if (!isnan(h)) snprintf(hs, sizeof(hs), "%.0f", h);
  long left = pomoActive ? (long)(pomoEndMs - millis()) / 1000 : 0;
  if (left < 0) left = 0;

  char b[480];
  snprintf(b, sizeof(b),
    "{\"t\":%s,\"h\":%s,\"ppm\":%d,\"lgt\":%d,"
    "\"time\":\"%02d:%02d:%02d\",\"date\":\"%04d-%02d-%02d\","
    "\"lon\":%d,\"lh\":%d,\"lb\":%d,\"ab\":%d,\"mb\":%d,"
    "\"so\":%d,\"bed\":\"%02d:%02d\",\"wake\":\"%02d:%02d\","
    "\"pa\":%d,\"pp\":%d,\"left\":%ld,\"pw\":%d,\"pb\":%d,\"th\":%d,\"dk\":%d,\"ap\":%d}",
    ts, hs, (int)readMQ135PPM(), readLightPct(),
    n.hour(), n.minute(), n.second(), n.year(), n.month(), n.day(),
    lightOn, lightHue, lightBri, autoBri, manualBri,
    schedOn, bedH, bedM, wakeH, wakeM,
    pomoActive, pomoPhase, left, pomoWork, pomoBreak, currentTheme, darkMode, apOn);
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

  // keep the device screen in step (not while someone is touching it, never the WiFi screen: it rescans)
  if (millis() - lastTouchMs < 2000) return;
  if (redrawAll) { if (currentPage == 3) settingsView = 0; showPage(); }
  else if (currentPage == 3 && settingsView > 0 && settingsView != 6) openView();
}

static void startAp() {
  WiFi.mode(WIFI_AP_STA);                     // STA stays on so it keeps retrying the saved network
  WiFi.softAP(AP_SSID, AP_PASS);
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
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/set", HTTP_POST, []() { applySet(); sendState(); });
  server.onNotFound([]() {
    if (apOn) { server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true); server.send(302, "text/plain", ""); }
    else server.send(404, "text/plain", "not found");
  });
  server.begin();
}

// call every loop(): serves requests and switches between home WiFi and the hotspot
void webTick() {
  server.handleClient();
  if (apOn) dns.processNextRequest();

  static unsigned long lastChk = 0, lostSince = 0;
  unsigned long ms = millis();
  if (ms - lastChk < 2000) return;
  lastChk = ms;

  if (WiFi.status() == WL_CONNECTED) {
    lostSince = 0;
    if (apOn) stopAp();
    if (!mdnsOn && MDNS.begin(HOST_NAME)) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  } else {
    if (mdnsOn) { MDNS.end(); mdnsOn = false; }
    if (!lostSince) lostSince = ms;
    if (!apOn && ms - lostSince >= AP_FALLBACK_MS) startAp();
  }
}

#endif
