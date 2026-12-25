#ifndef UI_H
#define UI_H

#include "globals.h"
#include "deck_icons.h"

// icons the firmware itself uses (numbers from dashboard/deck_icons.json)
enum { ICON_PLAY = 1, ICON_PAUSE = 2, ICON_PREV = 3, ICON_NEXT = 4, ICON_VOLUP = 5, ICON_VOLDN = 6, ICON_MIC = 8, ICON_MICOFF = 9, ICON_MUSIC = 11, ICON_PC = 30, ICON_KEYS = 32, ICON_WINDY = 94 };

void initPalette() {
  applyTheme(currentTheme);          // theme 0 at boot; real value applied after loadSettings
}

// footer: arrows (they wrap around) + one dot per page. The deck shows its layers instead of the dots.
void drawNav(int active) {
  tft.setTextFont(1);                            // drops the clock's free font, which would replace font 1
  tft.drawFastHLine(14, 204, 292, C_DIM);
  tft.fillTriangle(14, 224, 30, 214, 30, 234, C_ICE);
  tft.fillTriangle(306, 224, 290, 214, 290, 234, C_ICE);
  if (active == PG_DECK) { drawDeckLayers(); return; }
  for (int i = 0; i < PAGES; i++) {
    int x = 160 + (2 * i - (PAGES - 1)) * 8;
    if (i == active) tft.fillCircle(x, 224, 4, C_ICE);
    else             tft.drawCircle(x, 224, 4, C_DIM);
  }
}

// 4-bit alpha mask (0 = bg ... 15 = fg). Draws through the current viewport, so long text can scroll inside a box.
void drawMask(int x, int y, int w, int h, const uint8_t* m, uint16_t fg, uint16_t bg) {
  uint16_t lut[16];
  for (int i = 0; i < 16; i++) lut[i] = tft.alphaBlend(i * 17, fg, bg);
  tft.pushImage(x, y, w, h, m, false, lut);
}
// 32x32 icon, numbered as in dashboard/deck_icons.json (0 = none)
void drawIcon(int icon, int x, int y, uint16_t fg, uint16_t bg) {
  if (icon > 0 && icon < DECK_ICONS) drawMask(x, y, 32, 32, DECK_ICON[icon - 1], fg, bg);
}
// a page with nothing to show: icon, what is going on, what to do about it
void drawNotice(int icon, const char* title, const char* hint) {
  drawIcon(icon, 144, 52, C_DIM, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(C_TXT, C_BG); tft.drawString(title, 160, 108, 4);
  tft.setTextColor(C_SOFT, C_BG); tft.drawString(hint, 160, 136, 2);
}
void drawPcOff() { drawNotice(ICON_PC, "PC not connected", "Start the Sleepy app on your PC"); }
bool isAscii(const char* s) {                    // the TFT fonts have nothing else
  for (; *s; s++) if ((uint8_t)*s >= 0x80) return false;
  return true;
}
// copy UTF-8 text without cutting a character in half
void copyText(char* dst, const char* src, size_t cap) {
  size_t n = strlen(src);
  if (n >= cap) { n = cap - 1; while (n && ((uint8_t)src[n] & 0xC0) == 0x80) n--; }
  memcpy(dst, src, n); dst[n] = 0;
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
