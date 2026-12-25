#ifndef PAGE_PC_H
#define PAGE_PC_H

#include <Preferences.h>
#include "globals.h"
#include "pc_link.h"

// ---- PC page: up to 6 numbers picked on the phone page (METRICS in pc_link.h), each as ring, bar, graph or plain number ----
// Saved as the NVS string "tiles": metric:style:colour:warn, ... (warn 0 = never turns red)
#define TILE_MAX 6
#define TILE_PTS 60                          // graph points, one per update (about a minute)
#define TILES_DEFAULT "cpu:0:0:90,cput:0:2:85,ram:0:6:90,gpu:0:3:0,fps:2:4:30,cl5:1:7:85"
enum { TS_RING, TS_BAR, TS_GRAPH, TS_NUMBER, TS_STYLES };
struct Tile { uint8_t m, style, color; int16_t warn; };
Tile tiles[TILE_MAX]; int tileN = 0;
static uint16_t tHist[TILE_MAX][TILE_PTS]; static uint8_t tHistN[TILE_MAX];      // values x10, newest last
static int16_t tNumW[TILE_MAX];                                                  // width of the number on screen (the unit follows it)

// reads "cpu:0:0:90,..." and skips what it doesn't know; returns how many tiles are left
static int tilesParse(const char* s, Tile* out) {
  int n = 0;
  while (*s && n < TILE_MAX) {
    const char* end = strchr(s, ','); if (!end) end = s + strlen(s);
    const char* c = strchr(s, ':');
    if (c && c < end) {
      int m = metricFind(s, c - s), st = 0, col = 0, w = 0;
      if (m >= 0 && sscanf(c, ":%d:%d:%d", &st, &col, &w) >= 1)
        out[n++] = { (uint8_t)m, (uint8_t)constrain(st, 0, TS_STYLES - 1), (uint8_t)constrain(col, 0, DK_COLORS - 1), (int16_t)constrain(w, 0, 9999) };
    }
    s = *end ? end + 1 : end;
  }
  return n;
}
void tilesText(char* out, size_t cap) {
  size_t k = 0; out[0] = 0;
  for (int i = 0; i < tileN && k < cap; i++) k += snprintf(out + k, cap - k, "%s%s:%d:%d:%d", i ? "," : "", METRICS[tiles[i].m].key, tiles[i].style, tiles[i].color, tiles[i].warn);
}
void tilesLoad() {
  Preferences p; p.begin("envmon", true); String s = p.getString("tiles", TILES_DEFAULT); p.end();
  tileN = tilesParse(s.c_str(), tiles);
}
bool tilesSet(const char* s) {               // false = nothing usable in it, or the storage is full
  Tile t[TILE_MAX]; int n = tilesParse(s, t);
  if (!n) return false;
  memcpy(tiles, t, sizeof(tiles)); tileN = n; memset(tHistN, 0, sizeof(tHistN));
  char b[120]; tilesText(b, sizeof(b));
  Preferences p; p.begin("envmon", false); bool ok = p.putString("tiles", b) == strlen(b); p.end();
  if (showing(PG_PC)) showPage(); else pcWant();
  return ok;
}
// the metrics the PC has to measure for this page, comma separated
void tileKeys(char* out, size_t cap) {
  size_t k = 0; out[0] = 0;
  for (int i = 0; i < tileN && k < cap; i++) if (tiles[i].m < METRIC_ROOM) k += snprintf(out + k, cap - k, "%s%s", k ? "," : "", METRICS[tiles[i].m].key);
}

// ---------------- layout: 1 | 2 | 1+2 | 2+2 | 2+3 | 3+3 ----------------
// Everything about one tile that does not change with its value.
struct TileBox { int x, y, w, h, cx, cy, r, th, nx, ny, nf, nw; uint8_t nd; };   // ring centre / radius / width, number x / y / font / room / datum
static TileBox tileBox(int i) {
  static const uint8_t TOP[TILE_MAX + 1] = {1, 1, 2, 1, 2, 2, 3};
  int top = TOP[tileN], n = i < top ? top : tileN - top, c = i < top ? i : i - top;
  TileBox b = {}; b.w = (316 - (n - 1) * 4) / n; b.x = 2 + c * (b.w + 4); b.y = i < top ? 3 : 103; b.h = tileN > top ? 97 : 197;
  bool tall = b.h > 100, small = b.w < 130; int digits = METRICS[tiles[i].m].hi > 999 ? 4 : 3;
  if (tiles[i].style == TS_RING) {
    b.r = tall ? (b.w > 200 ? 80 : 62) : 37; b.th = tall ? 11 : 7;
    b.cx = small ? b.x + b.w / 2 : !tall ? b.x + 46 : b.w > 200 ? b.x + 100 : b.x + b.w / 2;
    b.cy = tall ? b.y + (b.w > 200 ? 104 : 80) : small ? b.y + 43 : b.y + 51;
    b.nx = b.cx; b.ny = b.cy; b.nd = MC_DATUM; b.nw = 2 * (b.r - b.th) - (tall ? 22 : 8); b.nf = tall && digits == 3 ? 6 : 4;
  } else if (tiles[i].style == TS_NUMBER) {
    b.nf = b.w > 200 && tall ? 8 : small && digits == 4 ? 4 : 6;
    b.nx = b.x + b.w / 2; b.ny = b.y + b.h / 2 + 4; b.nd = MC_DATUM; b.nw = b.w - 12;
  } else {                                                            // bar, graph: number top left (small) or top right
    b.nf = tall || (tiles[i].style == TS_BAR && !small) ? 6 : 4;
    bool right = !small && tiles[i].style == TS_GRAPH;
    b.nx = right ? b.x + b.w - 10 : b.x + 10; b.ny = b.y + (right ? 7 : 25); b.nd = right ? TR_DATUM : TL_DATUM; b.nw = right ? digits * (b.nf == 6 ? 27 : 14) + 4 : 0;
  }
  return b;
}
static uint16_t trackColor() { return tft.alphaBlend(34, C_TXT, C_CARD); }

// the parts that never move: card, name, unit
static void tileFrame(int i) {
  const Tile& t = tiles[i]; const Metric& m = METRICS[t.m]; TileBox b = tileBox(i);
  bool tall = b.h > 100, small = b.w < 130;
  tft.fillSmoothRoundRect(b.x, b.y, b.w, b.h, 8, C_CARD, C_BG);
  tft.setTextColor(C_SOFT, C_CARD); tNumW[i] = -1;
  if (t.style == TS_RING) {
    tft.setTextDatum(MC_DATUM); tft.drawString(m.unit, b.cx, b.cy + b.r * 7 / 10 + (tall ? 6 : 0), 2);
    if (small) { tft.drawString(m.name, b.cx, b.y + b.h - 11, 2); return; }
    if (tall && b.w < 200) { tft.drawString(m.name, b.cx, b.y + 158, tft.textWidth(m.name, 4) < b.w - 8 ? 4 : 2); return; }
    char w[16]; copyText(w, m.name, sizeof(w)); char* sp = strchr(w, ' '); if (sp) *sp++ = 0;      // beside the ring, one word per line
    int x = b.x + (tall ? 200 : 94), f = b.w > 200 ? 4 : 2, y = b.y + (tall ? 64 : 20), lh = f == 4 ? 26 : 16;
    tft.setTextDatum(TL_DATUM); tft.drawString(w, x, y, f); if (sp) tft.drawString(sp, x, y + lh, f);
    return;
  }
  tft.setTextDatum(TL_DATUM); tft.drawString(m.name, b.x + 10, b.y + 6, 2);
  if (b.nd == TR_DATUM) tft.drawString(m.unit, b.x + 10, b.y + 24, 1);
  else if (t.style == TS_NUMBER && !small) { tft.setTextDatum(TR_DATUM); tft.drawString(m.unit, b.x + b.w - 10, b.y + 6, 2); }
}

// name, unit and card stay; only what a new value changes is drawn again, so nothing flickers
static void tileValue(int i) {
  const Tile& t = tiles[i]; const Metric& m = METRICS[t.m]; TileBox b = tileBox(i);
  bool tall = b.h > 100, small = b.w < 130, ok = metricFresh(t.m); float v = ok ? pcVal[t.m] : 0;
  bool bad = ok && t.warn && (m.low ? v <= t.warn : v >= t.warn);
  uint16_t col = bad ? C_TEMP : deckColor(t.color);

  float full = m.hi;                                                  // full scale: fixed, or the highest value on the graph
  if (m.hi < 0) { full = max(-(float)m.hi, v); for (int k = 0; k < tHistN[i]; k++) full = max(full, tHist[i][k] / 10.0f); }
  float f = constrain(v / full, 0.0f, 1.0f);

  char s[12];
  if (!ok) strcpy(s, "--"); else snprintf(s, sizeof(s), v < 9.95f && fabsf(v - roundf(v)) >= 0.05f ? "%.1f" : "%.0f", v);
  tft.setTextDatum(b.nd); tft.setTextPadding(b.nw); tft.setTextColor(!ok ? C_DIM : bad ? C_TEMP : C_TXT, C_CARD);
  int nw = tft.drawString(s, b.nx, b.ny, b.nf);
  tft.setTextPadding(0);
  int room = b.w - 18 - nw - tft.textWidth(m.unit, 2) - 8;            // free pixels right of number and unit
  if (b.nd == TL_DATUM && nw != tNumW[i]) {                           // bar and small graph: the unit sits right after the number
    tft.fillRect(b.nx + nw, b.ny, b.w - 14 - nw, b.nf == 6 ? 48 : 26, C_CARD);
    if (b.nf == 6) tft.fillRect(b.nx, b.ny + 48, b.w - 20, 4, C_CARD);      // small print that a longer number replaces
    tft.setTextColor(C_SOFT, C_CARD); tft.drawString(m.unit, b.nx + nw + 4, b.ny + (b.nf == 6 ? 26 : 7), 2);
    tNumW[i] = nw;
  }

  int dy = -1, dx = b.x + 10, dw = b.w - 20, df = 1; tft.setTextDatum(TL_DATUM);      // where the small print goes, and its font
  if (t.style == TS_RING) {
    int a = 45 + (int)(f * 270 + 0.5f);                               // TFT_eSPI angles: 0 = down, clockwise
    if (a > 45)  tft.drawArc(b.cx, b.cy, b.r, b.r - b.th, 45, a, col, C_CARD, false);
    if (a < 315) tft.drawArc(b.cx, b.cy, b.r, b.r - b.th, a, 315, trackColor(), C_CARD, false);
    if (tall && b.w < 200) { dy = b.y + 180; dx = b.cx; tft.setTextDatum(TC_DATUM); }
    else if (!small) { dx = b.x + (tall ? 200 : 94); dw = b.x + b.w - dx - 4; df = b.w > 200 ? 2 : 1; dy = b.y + (tall ? 124 : b.w > 200 ? 72 : 60); }
  } else if (t.style == TS_BAR) {
    int bx = b.x + 10, bw = b.w - 20, bh = tall ? 14 : 8, by = b.y + b.h - bh - 9, w = (int)(f * bw + 0.5f);
    tft.fillRect(bx, by, w, bh, col); tft.fillRect(bx + w, by, bw - w, bh, trackColor());
    dy = by - 13;
    if (!small) { dw = room; dx = b.x + b.w - 10; tft.setTextDatum(TR_DATUM); }
  } else if (t.style == TS_GRAPH) {
    int gx = b.x + 8, gw = b.w - 16, gy = b.y + (tall ? 64 : small ? 52 : 38), gh = b.y + b.h - 8 - gy, n = tHistN[i], prev = -1;
    uint16_t soft = tft.alphaBlend(64, col, C_CARD);
    for (int x = 0; x < gw; x++) {
      float p = n - 1 - (float)(gw - 1 - x) * (TILE_PTS - 1) / (gw - 1);     // which point is under this column
      if (p < 0) { tft.drawFastVLine(gx + x, gy, gh, C_CARD); continue; }
      int k = (int)p; float g = tHist[i][k] + (k + 1 < n ? (tHist[i][k + 1] - tHist[i][k]) * (p - k) : 0);
      int y = gh - 2 - (int)(constrain(g / 10 / full, 0.0f, 1.0f) * (gh - 3)), y0 = prev < 0 ? y : min(y, prev + 1), y1 = prev < 0 ? y : max(y, prev - 1);
      prev = y;
      tft.drawFastVLine(gx + x, gy, y0, C_CARD); tft.drawFastVLine(gx + x, gy + y0, y1 - y0 + 2, col);
      if (y1 + 2 < gh) tft.drawFastVLine(gx + x, gy + y1 + 2, gh - y1 - 2, soft);
    }
  } else dy = b.y + b.h - 14;
  if (dy < 0 || dw < 6) return;
  const char* d = ok && isAscii(pcDet[t.m]) && tft.textWidth(pcDet[t.m], df) <= dw ? pcDet[t.m] : "";
  if (!d[0] && small && t.style == TS_NUMBER) d = m.unit[0] == '`' ? m.unit + 1 : m.unit;       // no room for the unit elsewhere
  tft.setTextColor(C_SOFT, C_CARD); tft.setTextPadding(dw); tft.drawString(d, dx, dy, df); tft.setTextPadding(0);
}

// new numbers arrived; sample = add them to the graphs
void pcTiles(bool sample) {
  for (int i = 0; i < tileN; i++) {
    if (sample && metricFresh(tiles[i].m)) {
      if (tHistN[i] == TILE_PTS) memmove(tHist[i], tHist[i] + 1, (TILE_PTS - 1) * sizeof(uint16_t)); else tHistN[i]++;
      tHist[i][tHistN[i] - 1] = constrain(pcVal[tiles[i].m] * 10, 0.0f, 65000.0f);
    }
    tileValue(i);
  }
}

void drawPcPage() {
  tft.fillScreen(C_BG);
  drawNav(PG_PC);
  int room = 0;
  for (int i = 0; i < tileN; i++) room += tiles[i].m >= METRIC_ROOM;
  if (!pcOn && !room) { drawPcOff(); return; }
  for (int i = 0; i < tileN; i++) { tileFrame(i); tileValue(i); }
}

#endif
