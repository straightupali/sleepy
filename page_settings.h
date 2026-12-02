#ifndef PAGE_SETTINGS_H
#define PAGE_SETTINGS_H

#include "globals.h"

// ---------------- menu ----------------
void drawSettingsMenu() {
  tft.fillScreen(C_BG);
  tft.setTextFont(2);
  tft.setTextColor(C_ICE, C_BG);
  drawTrackedCentered("SETTINGS", 160, 8, 3);
  for (int i = 0; i < 6; i++) {
    int ry = 36 + i * 28;
    tft.drawRect(20, ry, 280, 24, C_DIM);
    tft.setTextDatum(ML_DATUM); tft.setTextColor(C_TXT, C_BG);
    tft.drawString(MENU[i], 32, ry + 12, 2);
    tft.setTextDatum(MR_DATUM); tft.setTextColor(C_ICE, C_BG);
    tft.drawString(">", 290, ry + 12, 2);
  }
  drawNav(3);
}

// ---------------- set time ----------------
void drawTimeValue() {
  tft.fillRect(60, 100, 200, 44, C_BG);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TXT, C_BG);
  char b[3];
  sprintf(b, "%02d", editH); tft.drawString(b, 90, 120, 6);
  tft.drawString(":", 143, 120, 6);
  sprintf(b, "%02d", editM); tft.drawString(b, 196, 120, 6);
}
void drawTimeSet() {
  tft.fillScreen(C_BG); drawBackArrow("SET TIME");
  drawBtn(TUP_H, "+", C_ICE); drawBtn(TDN_H, "-", C_ICE);
  drawBtn(TUP_M, "+", C_ICE); drawBtn(TDN_M, "-", C_ICE);
  drawBtn(TSAVE, "SAVE", C_TXT);
  drawTimeValue();
}

// ---------------- sleep schedule ----------------
void drawSleepValues() {
  tft.setTextDatum(MC_DATUM); tft.setTextFont(4);
  char b[3];
  // BED (ice)
  tft.fillRect(88, 50, 30, 28, C_BG); tft.fillRect(208, 50, 30, 28, C_BG);
  tft.setTextColor(C_ICE, C_BG);
  sprintf(b, "%02d", bedH);  tft.drawString(b, 103, 64, 4);
  sprintf(b, "%02d", bedM);  tft.drawString(b, 223, 64, 4);
  // WAKE (green)
  tft.fillRect(88, 100, 30, 28, C_BG); tft.fillRect(208, 100, 30, 28, C_BG);
  tft.setTextColor(C_OK, C_BG);
  sprintf(b, "%02d", wakeH); tft.drawString(b, 103, 114, 4);
  sprintf(b, "%02d", wakeM); tft.drawString(b, 223, 114, 4);
}

void drawSleepDuration() {
  int mins = ((wakeH * 60 + wakeM) - (bedH * 60 + bedM) + 1440) % 1440;
  char b[24]; sprintf(b, "%dh %02dm SLEEP", mins / 60, mins % 60);
  tft.fillRect(0, 148, 320, 20, C_BG);
  tft.setTextFont(2); tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_TXT, C_BG);
  tft.drawString(b, 160, 157, 2);
}

void drawSleepToggle() {
  tft.fillRect(STOG[0], STOG[1], STOG[2], STOG[3], C_BG);
  drawBtn(STOG, schedOn ? "ON" : "OFF", schedOn ? C_OK : C_DIM);
}

void drawSleepSet() {
  tft.fillScreen(C_BG); drawBackArrow("SLEEP");
  tft.setTextFont(2); tft.setTextDatum(ML_DATUM);
  tft.setTextColor(C_ICE, C_BG); tft.drawString("BED",  12, 64,  2);
  tft.setTextColor(C_OK,  C_BG); tft.drawString("WAKE", 12, 114, 2);

  drawBtn(BDH, "-", C_ICE); drawBtn(BIH, "+", C_ICE);
  drawBtn(BDM, "-", C_ICE); drawBtn(BIM, "+", C_ICE);
  drawBtn(WDH, "-", C_OK);  drawBtn(WIH, "+", C_OK);
  drawBtn(WDM, "-", C_OK);  drawBtn(WIM, "+", C_OK);

  drawSleepValues();
  drawSleepDuration();
  drawSleepToggle();
}

// ---------------- set pomodoro ----------------
void drawPomoValues() {
  tft.fillRect(60, 100, 200, 40, C_BG);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TXT, C_BG);
  char b[3];
  sprintf(b, "%d", pomoWork);  tft.drawString(b, 90, 118, 6);
  sprintf(b, "%d", pomoBreak); tft.drawString(b, 196, 118, 6);
}
// one 1-degree annulus wedge (two triangles, no gaps)
void fillWedge(int cx, int cy, int rIn, int rOut, int aDeg, uint16_t col) {
  float a0 = (aDeg - 90) * DEG_TO_RAD, a1 = (aDeg + 1 - 90) * DEG_TO_RAD;
  int xi0 = cx + cos(a0) * rIn,  yi0 = cy + sin(a0) * rIn;
  int xo0 = cx + cos(a0) * rOut, yo0 = cy + sin(a0) * rOut;
  int xi1 = cx + cos(a1) * rIn,  yi1 = cy + sin(a1) * rIn;
  int xo1 = cx + cos(a1) * rOut, yo1 = cy + sin(a1) * rOut;
  tft.fillTriangle(xi0, yi0, xo0, yo0, xo1, yo1, col);
  tft.fillTriangle(xi0, yi0, xo1, yo1, xi1, yi1, col);
}

// advance the fill + redraw centre countdown (once per second while running)
void pomoTick() {
  unsigned long total = (unsigned long)(pomoPhase ? pomoBreak : pomoWork) * 60000UL;
  long remMs = (long)pomoEndMs - (long)millis(); if (remMs < 0) remMs = 0;
  unsigned long elapsed = total - (unsigned long)remMs;
  int fillDeg = (int)((float)elapsed / (float)total * 360.0f);
  if (fillDeg > 360) fillDeg = 360;
  uint16_t cf = pomoPhase ? C_OK : C_ICE;
  for (int a = lastFillDeg; a < fillDeg; a++) fillWedge(160, 116, 66, 82, a, cf);
  lastFillDeg = fillDeg;

  int rem = remMs / 1000;
  char b[6]; sprintf(b, "%02d:%02d", rem / 60, rem % 60);
  tft.fillRect(102, 94, 116, 44, C_BG);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TXT, C_BG);
  tft.drawString(b, 160, 116, 6);
}

// full ring redraw (session start / phase change)
void drawPomoRing() {
  uint16_t cf = pomoPhase ? C_OK : C_ICE;
  for (int a = 0; a < 360; a++) fillWedge(160, 116, 66, 82, a, C_DIM);   // empty track
  lastFillDeg = 0;
  tft.fillRect(120, 58, 80, 20, C_BG);
  tft.setTextDatum(MC_DATUM); tft.setTextFont(2); tft.setTextColor(cf, C_BG);
  tft.drawString(pomoPhase ? "BREAK" : "WORK", 160, 70, 2);
  drawBtn(PSTOP, "STOP", C_TEMP);
  pomoTick();                          // initial fill + countdown
}

// overlay shown while the end-of-phase alarm is ringing
void drawPomoAlert() {
  tft.fillRect(96, 90, 128, 56, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_TEMP, C_BG);
  tft.drawString("TIME!", 160, 104, 4);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("tap to stop", 160, 132, 2);
}

// move to the next phase (called once the alarm is dismissed)
void pomoAdvance() {
  pomoPhase ^= 1;
  pomoEndMs = millis() + (unsigned long)(pomoPhase ? pomoBreak : pomoWork) * 60000UL;
  lastPomoSec = -1;
  if (currentPage == 3 && settingsView == 3) drawPomoRing();
}
void drawPomoSet() {
  tft.fillScreen(C_BG); drawBackArrow("POMODORO");
  if (pomoActive) { drawPomoRing(); return; }        // running -> ring view
  tft.setTextFont(2); tft.setTextColor(C_DIM, C_BG); tft.setTextDatum(TC_DATUM);
  tft.drawString("WORK", 90, 44, 2); tft.drawString("BREAK", 196, 44, 2);
  drawBtn(PUP_W, "+", C_ICE); drawBtn(PDN_W, "-", C_ICE);
  drawBtn(PUP_B, "+", C_ICE); drawBtn(PDN_B, "-", C_ICE);
  drawPomoValues();
  drawBtn(PSTART, "START", C_OK);
}

// ---------------- set light ----------------
void drawHueBar() {
  for (int i = 0; i < HUEBAR[2]; i++) {
    uint8_t r, g, b; hue2rgb(map(i, 0, HUEBAR[2] - 1, 0, 255), r, g, b);
    tft.drawFastVLine(HUEBAR[0] + i, HUEBAR[1], HUEBAR[3], tft.color565(r, g, b));
  }
  tft.fillRect(HUEBAR[0], HUEBAR[1] - 3, HUEBAR[2], 3, C_BG);              // clear old knob
  tft.fillRect(HUEBAR[0], HUEBAR[1] + HUEBAR[3], HUEBAR[2], 3, C_BG);      // (above + below)
  int kx = HUEBAR[0] + map(lightHue, 0, 255, 0, HUEBAR[2] - 1);
  tft.drawFastVLine(kx,     HUEBAR[1] - 3, HUEBAR[3] + 6, C_TXT);
  tft.drawFastVLine(kx + 1, HUEBAR[1] - 3, HUEBAR[3] + 6, C_TXT);
}
void drawBriBar() {
  uint8_t r, g, b; hue2rgb(lightHue, r, g, b);
  for (int i = 0; i < BRIBAR[2]; i++) {
    int s = map(i, 0, BRIBAR[2] - 1, 0, 255);
    tft.drawFastVLine(BRIBAR[0] + i, BRIBAR[1], BRIBAR[3],
                      tft.color565(r * s / 255, g * s / 255, b * s / 255));
  }
  tft.fillRect(BRIBAR[0], BRIBAR[1] - 3, BRIBAR[2], 3, C_BG);              // clear old knob
  tft.fillRect(BRIBAR[0], BRIBAR[1] + BRIBAR[3], BRIBAR[2], 3, C_BG);      // (above + below)
  int kx = BRIBAR[0] + map(lightBri, 0, 255, 0, BRIBAR[2] - 1);
  tft.drawFastVLine(kx,     BRIBAR[1] - 3, BRIBAR[3] + 6, C_TXT);
  tft.drawFastVLine(kx + 1, BRIBAR[1] - 3, BRIBAR[3] + 6, C_TXT);
}
void drawPreview() {
  uint8_t r, g, b; hue2rgb(lightHue, r, g, b);
  uint16_t col = lightOn ? tft.color565(r * lightBri / 255, g * lightBri / 255, b * lightBri / 255) : C_BG;
  tft.fillRect(PREVIEW[0], PREVIEW[1], PREVIEW[2], PREVIEW[3], col);
  tft.drawRect(PREVIEW[0], PREVIEW[1], PREVIEW[2], PREVIEW[3], C_DIM);
  tft.setTextDatum(MC_DATUM); tft.setTextFont(1);
  tft.setTextColor(lightOn ? C_BG : C_DIM, col == C_BG ? C_BG : col);
  tft.drawString(lightOn ? "PREVIEW" : "OFF", PREVIEW[0] + PREVIEW[2] / 2, PREVIEW[1] + PREVIEW[3] / 2, 1);
}
void drawLightToggle() {
  tft.fillRect(LTOG[0], LTOG[1], LTOG[2], LTOG[3], C_BG);
  drawBtn(LTOG, lightOn ? "LIGHT ON" : "LIGHT OFF", lightOn ? C_OK : C_DIM);
}
void applyLight() {
  uint8_t r, g, b; hue2rgb(lightHue, r, g, b);
  if (!lightOn) { r = g = b = 0; }
  strip.setBrightness(lightBri);
  for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(r, g, b));
  strip.show();
}
void presetRect(int i, int* r) {
  int col = i % 4, row = i / 4;
  r[0] = 14 + col * 74; r[1] = (row == 0) ? 158 : 192; r[2] = 68; r[3] = 30;
}

void drawPreset(int i) {
  int r[4]; presetRect(i, r);
  uint8_t cr, cg, cb; hue2rgb(presetHue[i], cr, cg, cb);
  uint16_t col = tft.color565(cr * presetBri[i] / 255, cg * presetBri[i] / 255, cb * presetBri[i] / 255);
  tft.fillRect(r[0], r[1], r[2], r[3], col);
  tft.drawRect(r[0], r[1], r[2], r[3], (i == activePreset) ? C_TXT : C_DIM);
}

void drawPresets() {
  tft.setTextFont(1); tft.setTextDatum(TL_DATUM); tft.setTextColor(C_DIM, C_BG);
  tft.drawString("PRESETS", 20, 134, 1);
  for (int i = 0; i < 8; i++) drawPreset(i);
}

void drawPresetMode() {
  tft.fillRect(PMODE[0], PMODE[1], PMODE[2], PMODE[3], C_BG);
  drawBtn(PMODE, presetSaveMode ? "TAP=SAVE" : "TAP=LOAD", presetSaveMode ? C_LGT : C_ICE);
}

void loadPreset(int i) {
  int old = activePreset;
  lightHue = presetHue[i]; lightBri = presetBri[i]; lightOn = true;
  activePreset = i; lightDirty = true;
  applyLight();
  drawHueBar(); drawBriBar(); drawPreview(); drawLightToggle();
  if (old >= 0 && old != i) drawPreset(old);
  drawPreset(i);
}

void savePresetSlot(int i) {
  int old = activePreset;
  presetHue[i] = lightHue; presetBri[i] = lightBri; presetsDirty = true;
  activePreset = i;
  if (old >= 0 && old != i) drawPreset(old);
  drawPreset(i);
}

void drawLightSet() {
  tft.fillScreen(C_BG); drawBackArrow("SET LIGHT");
  tft.setTextFont(1); tft.setTextColor(C_DIM, C_BG); tft.setTextDatum(TL_DATUM);
  tft.drawString("HUE", 20, 26, 1);
  tft.drawString("BRIGHTNESS", 20, 64, 1);
  drawHueBar(); drawBriBar();
  drawPreview(); drawLightToggle();
  drawPresetMode();
  drawPresets();
}

// ---------------- open + tap routing ----------------
void openView() {
  if      (settingsView == 1) { DateTime n = rtc.now(); editH = n.hour(); editM = n.minute(); drawTimeSet(); }
  else if (settingsView == 2) drawSleepSet();
  else if (settingsView == 3) drawPomoSet();
  else if (settingsView == 4) drawLightSet();
  else if (settingsView == 5) drawCustomize();
  else if (settingsView == 6) openWifi();
}

void lightDrag(int x, int y) {
  if (inRect(x, y, HUEBAR)) {
    int lo = HUEBAR[0], hi = HUEBAR[0] + HUEBAR[2] - 1;
    lightHue = map(constrain(x, lo, hi), lo, hi, 0, 255);
    lightDirty = true;
    if (activePreset != -1) { int o = activePreset; activePreset = -1; drawPreset(o); }
    drawHueBar(); drawPreview(); applyLight();
  } else if (inRect(x, y, BRIBAR)) {
    int lo = BRIBAR[0], hi = BRIBAR[0] + BRIBAR[2] - 1;
    lightBri = map(constrain(x, lo, hi), lo, hi, 0, 255);
    lightDirty = true;
    if (activePreset != -1) { int o = activePreset; activePreset = -1; drawPreset(o); }
    drawBriBar(); drawPreview(); applyLight();
  }
}

void settingsTap(int x, int y) {
  if (settingsView == 0) {                     // menu
    if (y > 200) { footerTap(x, y); return; }  // left arrow -> chart
    for (int i = 0; i < 6; i++) {
      int ry = 36 + i * 28;
      if (x >= 20 && x < 300 && y >= ry && y < ry + 24) { settingsView = i + 1; openView(); return; }
    }
    return;
  }
  if (settingsView == 6 && wifiStage == 1 && backHit(x, y)) { wifiStage = 0; drawWifiList(); return; }
  if (backHit(x, y)) { flushStorage(); settingsView = 0; drawSettingsMenu(); return; }

  if (settingsView == 1) {                     // time
    if      (inRect(x, y, TUP_H)) { editH = (editH + 1) % 24;  drawTimeValue(); }
    else if (inRect(x, y, TDN_H)) { editH = (editH + 23) % 24; drawTimeValue(); }
    else if (inRect(x, y, TUP_M)) { editM = (editM + 1) % 60;  drawTimeValue(); }
    else if (inRect(x, y, TDN_M)) { editM = (editM + 59) % 60; drawTimeValue(); }
    else if (inRect(x, y, TSAVE)) {
      DateTime n = rtc.now();
      rtc.adjust(DateTime(n.year(), n.month(), n.day(), editH, editM, 0));
      flash(TSAVE);
    }
  } else if (settingsView == 2) {              // sleep schedule
    if      (inRect(x, y, BDH)) { bedH  = (bedH + 23) % 24; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, BIH)) { bedH  = (bedH + 1)  % 24; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, BDM)) { bedM  = (bedM + 59) % 60; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, BIM)) { bedM  = (bedM + 1)  % 60; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, WDH)) { wakeH = (wakeH + 23) % 24; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, WIH)) { wakeH = (wakeH + 1)  % 24; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, WDM)) { wakeM = (wakeM + 59) % 60; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, WIM)) { wakeM = (wakeM + 1)  % 60; schedDirty = true; drawSleepValues(); drawSleepDuration(); }
    else if (inRect(x, y, STOG)){ schedOn = !schedOn; schedDirty = true; drawSleepToggle(); }
  } else if (settingsView == 3) {              // pomodoro
    if (pomoActive) {
      if (inRect(x, y, PSTOP)) { pomoActive = false; drawPomoSet(); }
    } else {
      if      (inRect(x, y, PUP_W)) { if (pomoWork < 60)  pomoWork++;  pomoDirty = true; drawPomoValues(); }
      else if (inRect(x, y, PDN_W)) { if (pomoWork > 1)   pomoWork--;  pomoDirty = true; drawPomoValues(); }
      else if (inRect(x, y, PUP_B)) { if (pomoBreak < 30) pomoBreak++; pomoDirty = true; drawPomoValues(); }
      else if (inRect(x, y, PDN_B)) { if (pomoBreak > 1)  pomoBreak--; pomoDirty = true; drawPomoValues(); }
      else if (inRect(x, y, PSTART)) {
        pomoActive = true; pomoPhase = 0;
        pomoEndMs = millis() + (unsigned long)pomoWork * 60000UL;
        savePomo();
        drawPomoSet();
      }
    }
  } else if (settingsView == 4) {              // light
    if (inRect(x, y, LTOG)) { lightOn = !lightOn; lightDirty = true; drawLightToggle(); drawPreview(); applyLight(); }
    else if (inRect(x, y, PMODE)) { presetSaveMode = !presetSaveMode; drawPresetMode(); }
    else {
      int r[4];
      for (int i = 0; i < 8; i++) {
        presetRect(i, r);
        if (inRect(x, y, r)) {
          if (presetSaveMode) { savePresetSlot(i); presetSaveMode = false; drawPresetMode(); }
          else                  loadPreset(i);
          break;
        }
      }
    }
  } else if (settingsView == 5) {              // customize
    int r[4];
    for (int i = 0; i < 12; i++) {             // theme chips: apply live
      themeRect(i, r);
      if (inRect(x, y, r)) { applyTheme(i); custDirty = true; drawCustomize(); return; }
    }
    if (inRect(x, y, BGDARK) && !darkMode) { darkMode = true;  applyTheme(currentTheme); custDirty = true; drawCustomize(); return; }
    if (inRect(x, y, BGLITE) &&  darkMode) { darkMode = false; applyTheme(currentTheme); custDirty = true; drawCustomize(); return; }
    for (int i = 0; i < 6; i++) {              // tone buttons: select + preview
      toneRect(i, r);
      if (inRect(x, y, r)) {
        alertTone = i; custDirty = true;
        for (int j = 0; j < 6; j++) drawToneBtn(j);
        playTone(i);
        return;
      }
    }
  } else if (settingsView == 6) {              // wifi
    wifiTap(x, y);
  }
}

#endif
