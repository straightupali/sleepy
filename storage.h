#ifndef STORAGE_H
#define STORAGE_H

#include <Preferences.h>
#include "globals.h"

Preferences prefs;
#define NVS_NS "envmon"

// Load all persisted settings into globals (called once at boot).
// Second arg of getX is the default used on a fresh / empty NVS.
void loadSettings() {
  prefs.begin(NVS_NS, true);                 // read-only
  bedH    = prefs.getUChar("bH", 23);
  bedM    = prefs.getUChar("bM", 0);
  wakeH   = prefs.getUChar("wH", 7);
  wakeM   = prefs.getUChar("wM", 0);
  schedOn = prefs.getBool ("sOn", false);
  pomoWork  = prefs.getUChar("pW", 25);
  pomoBreak = prefs.getUChar("pB", 5);
  lightHue  = prefs.getUChar("lH", 0);
  lightBri  = prefs.getUChar("lB", 128);
  lightOn   = prefs.getBool ("lOn", true);
  if (prefs.getBytesLength("pHue") == 8) {       // keep code defaults if unset
    prefs.getBytes("pHue", presetHue, 8);
    prefs.getBytes("pBri", presetBri, 8);
  }
  currentTheme = prefs.getUChar("thm", 0);
  alertTone    = prefs.getUChar("tone", 0);
  darkMode     = prefs.getBool ("dark", true);
  autoBri      = prefs.getBool ("abri", true);
  manualBri    = prefs.getUChar("mbri", 255);
  alertsOn     = prefs.getBool ("alr", true);
  alertCo2  = prefs.getUShort("ac", 1200);  alertTemp = prefs.getUChar("at", 26);  alertQuiet = prefs.getBool("aq", true);
  wakeRamp  = prefs.getUChar("wr", 20);     wakeHold  = prefs.getUChar("wk", 10);  wakeCol = prefs.getUChar("wc", 0);
  prefs.getString("appass", AP_PASS_DEFAULT).toCharArray(apPass, 64);
  wakeLight    = prefs.getBool ("wl", true);
  autoMedia    = prefs.getBool ("ama", true);
  showWindy    = prefs.getBool ("swy", true);
  prefs.getString("wssid", "").toCharArray(wifiSSID, 33);
  prefs.getString("wpass", "").toCharArray(wifiPass, 65);
  prefs.getString("wpin", "").toCharArray(webPin, 8);
  prefs.end();
}

void saveSched() {
  prefs.begin(NVS_NS, false);
  prefs.putUChar("bH", bedH);
  prefs.putUChar("bM", bedM);
  prefs.putUChar("wH", wakeH);
  prefs.putUChar("wM", wakeM);
  prefs.putBool ("sOn", schedOn);
  prefs.end();
  schedDirty = false;
}

void savePomo() {
  prefs.begin(NVS_NS, false);
  prefs.putUChar("pW", pomoWork);
  prefs.putUChar("pB", pomoBreak);
  prefs.end();
  pomoDirty = false;
}

void saveLight() {
  prefs.begin(NVS_NS, false);
  prefs.putUChar("lH", lightHue);
  prefs.putUChar("lB", lightBri);
  prefs.putBool ("lOn", lightOn);
  prefs.end();
  lightDirty = false;
}

void savePresets() {
  prefs.begin(NVS_NS, false);
  prefs.putBytes("pHue", presetHue, 8);
  prefs.putBytes("pBri", presetBri, 8);
  prefs.end();
  presetsDirty = false;
}

void saveCustomize() {
  prefs.begin(NVS_NS, false);
  prefs.putUChar("thm",  currentTheme);
  prefs.putUChar("tone", alertTone);
  prefs.putBool ("dark", darkMode);
  prefs.putBool ("abri", autoBri);
  prefs.putUChar("mbri", manualBri);
  prefs.putBool ("alr", alertsOn);
  prefs.putUShort("ac", alertCo2); prefs.putUChar("at", alertTemp); prefs.putBool("aq", alertQuiet);
  prefs.putUChar("wr", wakeRamp);  prefs.putUChar("wk", wakeHold);  prefs.putUChar("wc", wakeCol);
  prefs.putString("appass", apPass);
  prefs.putBool ("wl", wakeLight);
  prefs.putBool ("ama", autoMedia);
  prefs.putBool ("swy", showWindy);
  prefs.end();
  custDirty = false;
}

void saveWifi() {
  prefs.begin(NVS_NS, false);
  prefs.putString("wssid", wifiSSID);
  prefs.putString("wpass", wifiPass);
  prefs.end();
  wifiDirty = false;
}

// PIN check with a lock: 5 wrong tries = 30 s. The phone page and the PC app count separately, so a PC that still has
// the old PIN can't lock the phone out. Returns 0 right, 1 wrong or empty (empty doesn't count as a try), 2 locked.
struct PinGate { int fails; unsigned long until; };
int pinTry(PinGate& g, const char* pin) {
  if (!pin[0]) return 1;
  if (millis() < g.until) return 2;
  if (!strcmp(pin, webPin)) { g.fails = 0; return 0; }
  if (++g.fails >= 5) { g.until = millis() + 30000; g.fails = 0; }
  return 1;
}

// 6-digit PIN for the phone page; generated on first boot, tap it on MORE to change.
void savePin() {
  prefs.begin(NVS_NS, false);
  prefs.putString("wpin", webPin);
  prefs.end();
  pcDrop();                                  // a PC that was let in with the old PIN has to say the new one
}
void newWebPin() {
  snprintf(webPin, sizeof(webPin), "%06u", (unsigned)(esp_random() % 1000000));
  savePin();
}

// Commit any pending changes (called when leaving a settings sub-screen).
void flushStorage() {
  if (schedDirty)   saveSched();
  if (pomoDirty)    savePomo();
  if (lightDirty)   saveLight();
  if (presetsDirty) savePresets();
  if (custDirty)    saveCustomize();
  if (wifiDirty)    saveWifi();
}

#endif
