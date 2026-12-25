#ifndef PAGE_WINDY_H
#define PAGE_WINDY_H

#include "globals.h"
#include "pc_link.h"

// ---- Windy, the voice assistant on the PC, while you talk to her: her orb, what you said and what she answers ----
// It covers the page that is open and goes away by itself when she is done, or with a tap. The PC app says what she is
// doing (WY) and sends the texts as pictures (IM 3 and 4). Always dark, like her island on the PC.
const uint16_t WY_BG = R565(5, 7, 12);
const int WO_X = 84, WO_Y = 2, WO_W = 152, WO_H = 120;           // the orb with its glow and rings
const float WO_R = 34;                                           // its radius
const int WQ_Y = 124, WQ_H = 20, WA_Y = 148, WA_H = 90;          // what you said, her answer
static int wyState = 0; static bool wyAway = false; static unsigned long wyStart = 0, wyNext = 0;

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static uint16_t rgbDither(float r, float g, float b, int odd) {   // a checkerboard of two shades hides the steps of 16-bit colour
  int o = odd ? 4 : 0;
  return R565(min(255, (int)r + o), min(255, (int)g + o / 2), min(255, (int)b + o));
}

// One frame, drawn line by line, so it needs no buffer for the picture and never flickers (about 18 000 pixels).
static void windyOrb() {
  const float t = (millis() - wyStart) / 1000.0f, cx = WO_W / 2, cy = WO_H / 2;
  float in = clamp01(t / 0.4f); in = 1 - (1 - in) * (1 - in) * (1 - in);
  const float R = 10 + (WO_R - 10) * in;

  // glow and rings only depend on the distance from the middle: one table with four steps per pixel
  static uint16_t ring[2][256];
  float glow = wyState == 2 ? 0.3f : 0.6f + 0.25f * sinf(t * 4.5f);
  for (int i = 0; i < 256; i++) {
    float r = i * 0.25f, d = r - R, g = d > 0.8f * R ? 0 : 1 - max(d, 0.0f) / (0.8f * R);
    g *= g * glow * 0.6f;
    float cr = 5 + 74 * g, cg = 7 + 175 * g, cb = 12 + 230 * g;
    if (wyState == 1) for (int k = 0; k < 2; k++) {               // rings that spread out while she listens
      float ph = t / 1.8f + k * 0.5f; ph -= (int)ph;
      float a = (1 - ph) * 0.75f * clamp01(1.6f - fabsf(r - R * (1 + 0.62f * ph) - 1));
      cr += (79 - cr) * a; cg += (182 - cg) * a; cb += (242 - cb) * a;
    }
    ring[0][i] = cb < 14 ? WY_BG : rgbDither(cr, cg, cb, 0); ring[1][i] = cb < 14 ? WY_BG : rgbDither(cr, cg, cb, 1);
  }

  const uint8_t* icon = in < 0.7f || wyState == 3 ? nullptr : DECK_ICON[(wyState == 1 ? ICON_MIC : ICON_WINDY) - 1];
  uint16_t row[WO_W];
  tft.setSwapBytes(true);
  tft.startWrite();
  tft.setAddrWindow(WO_X, WO_Y, WO_W, WO_H);
  for (int y = 0; y < WO_H; y++) {
    const float dy = y + 0.5f - cy;
    for (int x = 0; x < WO_W / 2; x++) {
      const float ax = cx - x - 0.5f, r = sqrtf(ax * ax + dy * dy);
      const int i = min(255, (int)(r * 4));
      uint16_t left = ring[(x ^ y) & 1][i], right = ring[(x ^ y ^ 1) & 1][i];
      if (r < R + 0.5f) for (int s = 0; s < 2; s++) {             // the glass ball: dark blue, lit from the top left
        const float dx = s ? ax : -ax, k = clamp01((dx * 0.5f + dy * 0.87f) / R * 0.7f + 0.7f);
        const float lx = dx + 0.36f * R, ly = dy + 0.52f * R;
        float w = 0.34f * clamp01(1 - sqrtf(lx * lx + ly * ly) / (1.06f * R));
        w = max(w, 0.24f * clamp01(1.2f - fabsf(r - R + 0.9f)));
        uint16_t c = rgbDither((36 - 18 * k) * (1 - w) + 255 * w, (50 - 27 * k) * (1 - w) + 255 * w, (71 - 37 * k) * (1 - w) + 255 * w, (x ^ y ^ s) & 1);
        uint16_t& px = s ? right : left;
        px = r > R - 0.5f ? tft.alphaBlend((R + 0.5f - r) * 255, c, px) : c;
      }
      else if (wyState == 2 && r > R + 1 && r < R + 6) for (int s = 0; s < 2; s++) {    // a turning arc while she thinks, blue to pink
        float a = atan2f(dy, s ? ax : -ax) / 6.2832f - t * 0.9f; a -= floorf(a);
        const float v = clamp01((a - 0.4f) / 0.4f) * clamp01(2.2f - fabsf(r - R - 3.4f)), p = clamp01((a - 0.8f) * 5);
        uint16_t& px = s ? right : left;
        px = tft.alphaBlend(v * 255, R565((int)(79 + 116 * p), (int)(182 - 79 * p), (int)(242 - 115 * p)), px);
      }
      row[x] = left; row[WO_W - 1 - x] = right;
    }
    const int iy = y - (WO_H / 2 - 16);
    if (icon && iy >= 0 && iy < 32) for (int x = 0; x < 32; x++) {
      const uint8_t m = icon[iy * 16 + x / 2]; const int a = x & 1 ? m & 15 : m >> 4;
      if (a) { uint16_t& px = row[WO_W / 2 - 16 + x]; px = tft.alphaBlend(a * 17, R565(110, 200, 250), px); }
    }
    if (wyState == 3 && in > 0.7f) for (int k = 0; k < 4; k++) {  // four bars that dance while she talks
      const float h = 5 + 11 * (0.5f + 0.5f * sinf(t * (6.1f + k * 1.3f) + k * 2.1f)), a = clamp01(h + 0.5f - fabsf(dy));
      if (a <= 0) continue;
      const float p = clamp01(0.5f + dy / 32); const uint16_t c = R565((int)(79 + 116 * p), (int)(182 - 79 * p), (int)(242 - 115 * p));
      for (int x = 0; x < 5; x++) { uint16_t& px = row[WO_W / 2 - 17 + k * 10 + x]; px = tft.alphaBlend(a * 255, c, px); }
    }
    tft.pushPixels(row, WO_W);
  }
  tft.endWrite();
  tft.setSwapBytes(false);
}

// a text picture in the middle of its band; only what is around it is cleared
static void windyBand(const Pic& p, int y, int h, uint16_t fg) {
  if (!p.ok) { tft.fillRect(0, y, 320, h, WY_BG); return; }
  int x = (320 - p.w) / 2, top = y + (h - p.h) / 2;
  tft.fillRect(0, y, 320, top - y, WY_BG); tft.fillRect(0, top + p.h, 320, y + h - top - p.h, WY_BG);
  tft.fillRect(0, top, x, p.h, WY_BG);     tft.fillRect(x + p.w, top, 320 - x - p.w, p.h, WY_BG);
  drawMask(x, top, p.w, p.h, p.buf, fg, WY_BG);
}
static void windyText() {
  const Pic &q = pic[3], &a = pic[4];
  if (q.ok || !a.ok) { windyBand(q, WQ_Y, WQ_H, R565(140, 156, 174)); windyBand(a, WQ_Y + WQ_H, 240 - WQ_Y - WQ_H, R565(232, 240, 248)); }
  else windyBand(a, WQ_Y, 240 - WQ_Y, R565(232, 240, 248));
  if (q.ok || a.ok || wyState == 3) return;
  tft.setTextFont(1); tft.setTextDatum(MC_DATUM); tft.setTextColor(R565(140, 156, 174), WY_BG);
  tft.drawString(wyState == 1 ? "Listening" : "Thinking", 160, 158, 4);
}

void drawWindy() {
  tft.fillScreen(WY_BG);
  windyOrb(); windyText();
}
void windyPic(int) { if (windyOn && !remShow) windyText(); }

static void windyClose() {
  if (!windyOn) return;
  windyOn = false;
  if (remShow) return;
  int p = currentPage; mediaAuto();                               // "Hey Windy, play some music": straight to Now playing
  if (currentPage != p) return;
  if (currentPage == PG_SETTINGS && settingsView) openView(); else showPage();
}

// what she is doing now (0 = done)
void windySet(int st) {
  bool changed = st != wyState; wyState = st;
  if (!st) { wyAway = false; windyClose(); return; }
  if (windyOn) { if (changed && !remShow) windyText(); return; }
  if (wyAway || !showWindy || pomoRinging || (currentPage == PG_SETTINGS && settingsView == 6)) return;   // not over a WiFi password
  pic[3].ok = pic[4].ok = false;                                  // the last conversation
  windyOn = true; wyStart = millis();
  if (!remShow) drawWindy();
}
// a tap: she goes on on the PC, but not here
void windyTap() { wyAway = true; windyClose(); }

// call every loop() while she is on: 25 pictures a second
void windyTick() {
  if (!windyOn || remShow || !past(wyNext)) return;
  wyNext = millis() + 40;
  windyOrb();
}

#endif
