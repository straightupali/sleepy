#ifndef UI_H
#define UI_H

#include "globals.h"

void initPalette() {
  applyTheme(currentTheme);          // theme 0 at boot; real value applied after loadSettings
}

// footer: arrows (dimmed at the ends) + 4 page dots
void drawNav(int active) {
  tft.drawFastHLine(14, 204, 292, C_DIM);
  uint16_t lc = (active > 0)         ? C_ICE : C_DIM;
  uint16_t rc = (active < PAGES - 1) ? C_ICE : C_DIM;
  tft.fillTriangle(14, 224, 30, 214, 30, 234, lc);
  tft.fillTriangle(306, 224, 290, 214, 290, 234, rc);
  int dotX[4] = {127, 149, 171, 193};
  for (int i = 0; i < 4; i++) {
    if (i == active) tft.fillCircle(dotX[i], 224, 4, C_ICE);
    else             tft.drawCircle(dotX[i], 224, 4, C_DIM);
  }
}

void drawBtn(const int* r, const char* label, uint16_t txt) {
  tft.drawRect(r[0], r[1], r[2], r[3], C_DIM);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(txt, C_BG);
  tft.drawString(label, r[0] + r[2] / 2, r[1] + r[3] / 2, 2);
}

void drawBackArrow(const char* title) {
  tft.fillTriangle(14, 16, 28, 8, 28, 24, C_ICE);
  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("BACK", 32, 12, 1);
  tft.setTextColor(C_ICE, C_BG);
  drawTrackedCentered(title, 160, 8, 3);
}

void flash(const int* r) {
  tft.fillRect(r[0] + 1, r[1] + 1, r[2] - 1, r[3] - 1, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_OK, C_BG);
  tft.drawString("SAVED", r[0] + r[2] / 2, r[1] + r[3] / 2, 2);
  delay(700);
  tft.fillRect(r[0], r[1], r[2], r[3], C_BG);
  drawBtn(r, "SAVE", C_TXT);
}

void drawTracked(const char* s, int x, int y, int tr) {
  tft.setTextDatum(TL_DATUM);
  char c[2] = {0, 0};
  while (*s) { c[0] = *s; tft.drawString(c, x, y); x += tft.textWidth(c) + tr; s++; }
}

int trackedWidth(const char* s, int tr) {
  int w = 0; char c[2] = {0, 0};
  while (*s) { c[0] = *s; w += tft.textWidth(c) + tr; s++; }
  return w - tr;
}

void drawTrackedCentered(const char* s, int cx, int y, int tr) {
  drawTracked(s, cx - trackedWidth(s, tr) / 2, y, tr);
}

void beep(int ms) {
  for (long i = 0; i < (long)ms * 4; i++) {
    digitalWrite(BUZZER, HIGH); delayMicroseconds(125);
    digitalWrite(BUZZER, LOW);  delayMicroseconds(125);
  }
}

void hue2rgb(uint8_t pos, uint8_t& r, uint8_t& g, uint8_t& b) {
  pos = 255 - pos;
  if      (pos < 85)  { r = 255 - pos * 3; g = 0;           b = pos * 3; }
  else if (pos < 170) { pos -= 85;  r = 0; g = pos * 3;      b = 255 - pos * 3; }
  else                { pos -= 170; r = pos * 3; g = 255 - pos * 3; b = 0; }
}

void fatal(const char* msg) {
  tft.fillScreen(C_BG);
  tft.setTextColor(C_ICE, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(msg, 160, 120, 4);
  while (1) delay(1000);
}

bool inRect(int x, int y, const int* r) {
  return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3];
}
bool backHit(int x, int y) { return x < 46 && y < 34; }

#endif
