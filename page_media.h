#ifndef PAGE_MEDIA_H
#define PAGE_MEDIA_H

#include "globals.h"
#include "pc_link.h"

// ---- now playing: cover, scrolling title and artist, progress, volume, controls. All of it comes from the PC app ----
// Title and artist arrive as pictures, so any language works (the TFT fonts only have English letters).
const int CV_X = 12, CV_Y = 10;                                  // cover
const int TX_X = 136, TX_W = 174;                                // text column
const int TX_Y[2] = {28, 58}, TX_H[2] = {26, 20};                // title, artist
const int VL_Y = 104, VL_W = 128;                                // volume bar
const int PR_X = 12, PR_Y = 134, PR_W = 296, PR_H = 4;           // progress bar
const int CT_Y = 176;                                            // control buttons
const int CT_X[5] = {40, 98, 160, 222, 280};
const uint8_t CT_ICON[5] = {ICON_VOLDN, ICON_PREV, ICON_PLAY, ICON_NEXT, ICON_VOLUP};
const char* const CT_CMD[5] = {"vol-", "prev", "toggle", "next", "vol+"};

static int mqOff[2]; static bool mqBack[2]; static unsigned long mqNext[2];      // scrolling text
static int prFill = 0, prSec = -1, ctHeld = -1, scrub = -1; static unsigned long ctNext = 0, eqNext = 0;

static uint16_t mediaColor() {
  uint16_t c = media.accent ? media.accent : C_ICE;
  return darkMode || !media.accent ? c : scale565(c, 62);
}
static int mediaPos() {                                           // -1 = the player doesn't say
  if (media.pos < 0) return -1;
  int p = media.pos + (media.st == 1 ? (int)((millis() - media.at) / 1000) : 0);
  return media.len && p > media.len ? media.len : p;
}

static void drawCover() {
  const Pic& p = pic[2]; const int R = 8;
  if (!p.ok || p.w != COVER || p.h != COVER) {
    tft.fillSmoothRoundRect(CV_X, CV_Y, COVER, COVER, R, C_CARD, C_BG);
    drawIcon(ICON_MUSIC, CV_X + 40, CV_Y + 40, C_DIM, C_CARD);
    return;
  }
  uint16_t row[COVER];
  tft.setSwapBytes(true);
  for (int j = 0; j < COVER; j++) {
    const uint16_t* src = (const uint16_t*)p.buf + j * COVER;
    int e = j < R ? R - 1 - j : j - (COVER - R);                  // how far into a rounded corner this line is
    if (e >= 0) {
      memcpy(row, src, sizeof(row));
      for (int i = 0; i < R; i++) {
        float a = R + 0.5f - sqrtf(sq(R - i - 0.5f) + sq(e + 0.5f));
        if (a >= 1) continue;
        uint8_t k = a <= 0 ? 0 : a * 255;
        row[i] = tft.alphaBlend(k, row[i], C_BG); row[COVER - 1 - i] = tft.alphaBlend(k, row[COVER - 1 - i], C_BG);
      }
      src = row;
    }
    tft.pushImage(CV_X, CV_Y + j, COVER, 1, src);
  }
  tft.setSwapBytes(false);
}

// title (0) or artist (1): the PC's picture at its scroll position, or plain text until it arrives
static void drawMediaText(int i) {
  const Pic& p = pic[i]; uint16_t fg = i ? C_ICE : C_TXT;
  if (!p.ok) {
    const char* s = i ? media.artist : media.title;
    tft.fillRect(TX_X, TX_Y[i], TX_W, TX_H[i], C_BG);
    if (!isAscii(s)) return;
    tft.setViewport(TX_X, TX_Y[i], TX_W, TX_H[i], false);
    tft.setTextDatum(TL_DATUM); tft.setTextColor(fg, C_BG); tft.drawString(s, TX_X, TX_Y[i] + 2, 2);
    tft.resetViewport();
    return;
  }
  tft.setViewport(TX_X, TX_Y[i], TX_W, TX_H[i], false);
  drawMask(TX_X - mqOff[i], TX_Y[i], p.w, p.h, p.buf, fg, C_BG);
  if (p.w < TX_W) tft.fillRect(TX_X + p.w, TX_Y[i], TX_W - p.w, TX_H[i], C_BG);
  tft.resetViewport();
}
static void mediaTextStart(int i) {
  mqBack[i] = pic[i].rtl;                                         // Arabic starts at its right end
  mqOff[i] = pic[i].ok && pic[i].rtl ? max(0, pic[i].w - TX_W) : 0;
  mqNext[i] = millis() + 2000;
}

static void drawMediaApp() {
  char b[21]; int n = 0;
  for (; media.app[n] && n < 20; n++) b[n] = toupper(media.app[n]);
  b[n] = 0;
  tft.fillRect(TX_X, 12, 150, 8, C_BG);
  tft.setTextFont(1); tft.setTextColor(C_SOFT, C_BG);
  if (isAscii(b)) drawTracked(b, TX_X, 12, 1);
}
// four little bars that dance while music plays
static void drawEq() {
  static const uint8_t H[8] = {3, 9, 5, 11, 7, 4, 10, 6};
  static int step = 0; step += media.st == 1 ? 1 + random(3) : 0;
  uint16_t c = mediaColor();
  for (int i = 0; i < 4; i++) {
    int h = media.st == 1 ? H[(step * (i + 1) + i * 3) & 7] : 2, x = 294 + i * 4;
    tft.fillRect(x, 10, 3, 11 - h, C_BG); tft.fillRect(x, 21 - h, 3, h, c);
  }
}
static void drawVolume() {
  tft.fillRect(TX_X, VL_Y - 3, TX_W, 10, C_BG);
  if (media.vol < 0) return;
  int w = media.mute ? 0 : media.vol * VL_W / 100;
  tft.fillRect(TX_X, VL_Y, w, 3, C_TXT); tft.fillRect(TX_X + w, VL_Y, VL_W - w, 3, C_CARD);
  char b[8]; snprintf(b, sizeof(b), media.mute ? "MUTE" : "%d%%", media.vol);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(media.mute ? C_TEMP : C_SOFT, C_BG); tft.drawString(b, TX_X + TX_W, VL_Y + 2, 1);
}

static void mmss(int s, char (&b)[12]) { if (s >= 3600) snprintf(b, sizeof(b), "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(b, sizeof(b), "%d:%02d", s / 60, s % 60); }
static void drawProgress(bool full) {
  int pos = scrub >= 0 ? scrub : mediaPos(), fill = media.len && pos > 0 ? min((long)pos * PR_W / media.len, (long)PR_W) : 0;
  if (full) { tft.fillRect(PR_X, PR_Y, fill, PR_H, mediaColor()); tft.fillRect(PR_X + fill, PR_Y, PR_W - fill, PR_H, pos < 0 ? C_BG : C_CARD); }        // no bar if the player doesn't say where it is
  else if (fill > prFill) tft.fillRect(PR_X + prFill, PR_Y, fill - prFill, PR_H, mediaColor());        // only what changed: no flicker
  else if (fill < prFill) tft.fillRect(PR_X + fill, PR_Y, prFill - fill, PR_H, C_CARD);
  prFill = fill;
  if (!full && pos == prSec) return;
  prSec = pos;
  char b[12];
  tft.setTextColor(scrub >= 0 ? C_TXT : C_SOFT, C_BG); tft.setTextPadding(60);
  if (pos < 0) b[0] = 0; else mmss(pos, b);
  tft.setTextDatum(TL_DATUM); tft.drawString(b, PR_X, PR_Y + 11, 1);
  if (pos >= 0) { if (media.len) mmss(media.len, b); else strcpy(b, "LIVE"); }
  tft.setTextDatum(TR_DATUM); tft.drawString(b, PR_X + PR_W, PR_Y + 11, 1);
  tft.setTextPadding(0);
}

static void drawControl(int i) {
  bool down = i == ctHeld; uint16_t acc = mediaColor();
  if (i == 2) {
    uint16_t bg = down ? C_TXT : acc;
    tft.fillSmoothCircle(CT_X[2], CT_Y, 23, bg, C_BG);
    drawIcon(media.st == 1 ? ICON_PAUSE : ICON_PLAY, CT_X[2] - 16, CT_Y - 16, C_BG, bg);
  } else drawIcon(CT_ICON[i], CT_X[i] - 16, CT_Y - 16, down ? acc : C_TXT, C_BG);
}

void drawMediaPage() {
  ctHeld = scrub = -1;
  tft.fillScreen(C_BG);
  drawNav(PG_MEDIA);
  if (!pcOn || !media.st) {
    if (pcOn) drawNotice(ICON_MUSIC, "Nothing playing", "Play something on your PC"); else drawPcOff();
    return;
  }
  drawCover(); drawMediaApp(); drawEq();
  for (int i = 0; i < 2; i++) { mediaTextStart(i); drawMediaText(i); }
  drawVolume(); drawProgress(true);
  for (int i = 0; i < 5; i++) drawControl(i);
}

// ---- news from the PC while this page is up ----
void mediaChanged(bool newTrack, bool newState) {
  if (newState) { drawMediaPage(); return; }
  if (!media.st) return;
  if (newTrack) drawMediaApp();                                   // cover and names stay until the new pictures are here (no flash)
  drawVolume(); drawProgress(true); drawControl(2); drawEq();
}
void mediaPic(int slot) {
  if (!media.st) return;
  if (slot == 2) drawCover(); else { mediaTextStart(slot); drawMediaText(slot); }
}

// ---- touch ----
static void scrubTo(int x) { scrub = (long)constrain(x - PR_X, 0, PR_W) * media.len / PR_W; drawProgress(false); }
void mediaDown(int x, int y) {
  if (y >= 204 || !pcOn || !media.st) { footerTap(x, y); return; }
  if (y >= 150) {
    ctHeld = min(x / 64, 4); ctNext = millis() + 450;
    drawControl(ctHeld); pcMedia(CT_CMD[ctHeld], 0);
  }
  else if (y >= 122) { if (media.len && media.pos >= 0) scrubTo(x); }
  else if (x < CV_X + COVER) pcMedia("toggle", 0);                // the cover is a big play button
  else if (y >= 90) pcMedia("mute", 0);
}
void mediaHold(int x, int y) {
  if (scrub >= 0) scrubTo(x);
  else if ((ctHeld == 0 || ctHeld == 4) && past(ctNext)) { pcMedia(CT_CMD[ctHeld], 0); ctNext = millis() + 120; }
}
void mediaUp() {
  bool up = showing(PG_MEDIA) && media.st;
  if (scrub >= 0) {
    if (up) { pcMedia("seek", scrub); media.pos = scrub; media.at = millis(); }
    scrub = -1; prSec = -1; if (up) drawProgress(false);
  }
  if (ctHeld >= 0) { int i = ctHeld; ctHeld = -1; if (up) drawControl(i); }
}

// call every loop(): scrolls long names, moves the bar
void mediaTick() {
  if (!showing(PG_MEDIA) || !media.st) return;
  for (int i = 0; i < 2; i++) {
    if (!pic[i].ok || pic[i].w <= TX_W || !past(mqNext[i])) continue;
    mqOff[i] += mqBack[i] ? -1 : 1;
    bool end = mqBack[i] ? mqOff[i] <= 0 : mqOff[i] >= pic[i].w - TX_W;
    if (end) mqBack[i] = !mqBack[i];
    mqNext[i] = millis() + (end ? 2000 : 30);
    drawMediaText(i);
  }
  if (scrub < 0) { int s = mediaPos(); if (s != prSec) drawProgress(false); }
  if (media.st == 1 && past(eqNext)) { eqNext = millis() + 130; drawEq(); }
}

// call every loop(): opens this page when something starts playing (Spotify, a browser, any player), and goes back to the
// page before when it has been quiet for a minute. A break under 20 s is still the same listening, so the next video or a
// short pause doesn't open it again after you left. Settings and a finger on the screen are never interrupted, and a page
// you pick yourself wins.
void mediaAuto() {
  static bool was = false, heard = false; static unsigned long since = 0, last = 0;
  unsigned long ms = millis();
  bool on = pcOn && media.st == 1;
  if (on && !was) { since = ms; autoArmed = !heard || ms - last > 20000; }
  was = on;
  if (on) { last = ms; heard = true; }

  if (currentPage == PG_MEDIA) {
    autoArmed = false;
    if (!on && autoFrom >= 0 && ms - last > 60000 && ms - lastTouchMs > 10000 && !covered()) goPage(autoFrom);
    return;
  }
  if (!autoArmed || !on || ms - since < 700) return;                  // a beep is not music
  if (covered()) { since = ms - 700; return; }                    // right after the reminder, or after Windy
  if (!autoMedia || ms - since > 15000) { autoArmed = false; return; }        // too late: it would come out of nowhere
  if (pomoRinging || currentPage == PG_SETTINGS || ms - lastTouchMs < 3000) return;
  int from = currentPage;
  goPage(PG_MEDIA); autoFrom = from;
}

#endif
