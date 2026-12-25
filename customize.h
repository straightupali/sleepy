#ifndef CUSTOMIZE_H
#define CUSTOMIZE_H

#include "globals.h"

#define R565(r,g,b) ((uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3)))

// A theme is just its accent colour; background mode (dark/light) and the
// semantic chart colours are derived in applyTheme so every theme works on
// both a black and a white background.
struct Theme { const char* name; uint16_t accent; };

const Theme THEMES[12] = {
  {"ICE",     R565(91,155,213)},
  {"AMBER",   R565(240,168,48)},
  {"CRIMSON", R565(226,68,90)},
  {"MINT",    R565(63,217,138)},
  {"VIOLET",  R565(167,123,240)},
  {"SLATE",   R565(174,185,196)},
  {"NEON",    R565(0,229,255)},
  {"SUNSET",  R565(255,110,92)},
  {"FOREST",  R565(155,229,100)},
  {"ROSE",    R565(255,126,182)},
  {"GOLD",    R565(232,198,107)},
  {"ARCTIC",  R565(184,216,232)},
};

// scale an RGB565 colour by a percentage (used to darken accents for light bg)
uint16_t scale565(uint16_t c, uint8_t pct) {
  uint16_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
  r = r * pct / 100; g = g * pct / 100; b = b * pct / 100;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

void applyTheme(int i) {
  if (i < 0 || i > 11) i = 0;
  currentTheme = i;
  uint16_t acc = THEMES[i].accent;
  uint16_t ok = R565(130,222,150), tp = R565(255,110,80),
           hm = R565(95,160,215),  ar = R565(120,205,150), lg = R565(235,205,90);
  if (darkMode) {
    C_BG = R565(5,7,12); C_TXT = R565(232,240,248); C_DIM = R565(70,84,98); C_GRID = R565(20,26,34);
    C_ICE = acc; C_OK = ok; C_TEMP = tp; C_HUM = hm; C_AIR = ar; C_LGT = lg; C_CARD = R565(22,30,42); C_SOFT = R565(140,156,174);
  } else {
    C_BG = R565(242,244,247); C_TXT = R565(16,20,26); C_DIM = R565(150,160,172); C_GRID = R565(214,220,228);
    C_ICE = scale565(acc,58); C_OK = scale565(ok,58); C_TEMP = scale565(tp,58);
    C_HUM = scale565(hm,58); C_AIR = scale565(ar,58); C_LGT = scale565(lg,58); C_CARD = R565(224,229,236); C_SOFT = R565(88,100,114);
  }
}

// ---------- buzzer tones ----------
struct Note { uint16_t f, d; };          // frequency Hz, duration ms (f=0 -> rest)
#define NN(a) (sizeof(a)/sizeof((a)[0]))

const Note T_BEEP[]   = {{2000,90},{0,60},{2000,90}};
const Note T_CHIME[]  = {{880,120},{1175,120},{1568,200}};
const Note T_ALERT[]  = {{2500,70},{0,40},{2500,70},{0,40},{2500,130}};
const Note T_ARCADE[] = {{660,80},{880,80},{1320,140}};
const Note T_SOFT[]   = {{587,220},{0,90},{784,280}};
const Note T_PULSE[]  = {{1500,90},{0,70},{1500,90},{0,70},{1500,90},{0,70},{1500,90}};

struct ToneSeq { const Note* notes; uint8_t n; const char* name; };
const ToneSeq TONES[6] = {
  {T_BEEP,   NN(T_BEEP),   "BEEP"},
  {T_CHIME,  NN(T_CHIME),  "CHIME"},
  {T_ALERT,  NN(T_ALERT),  "ALERT"},
  {T_ARCADE, NN(T_ARCADE), "ARCADE"},
  {T_SOFT,   NN(T_SOFT),   "SOFT"},
  {T_PULSE,  NN(T_PULSE),  "PULSE"},
};

void playTone(int p) {
  if (p < 0 || p > 5) p = 0;
  const ToneSeq& t = TONES[p];
  for (uint8_t i = 0; i < t.n; i++) {
    if (t.notes[i].f > 0) tone(BUZZER, t.notes[i].f, t.notes[i].d);
    else                  noTone(BUZZER);
    delay(t.notes[i].d + 10);
  }
  noTone(BUZZER);
}

// ---------- Customize sub-screen ----------
void themeRect(int i, int* r) {           // 12 chips, 4 cols x 3 rows
  int col = i % 4, row = i / 4;
  r[0] = 12 + col * 70; r[1] = 40 + row * 24; r[2] = 66; r[3] = 22;
}
void toneRect(int i, int* r) {            // 6 buttons, 3 cols x 2 rows
  int col = i % 3, row = i / 3;
  r[0] = 12 + col * 102; r[1] = (row == 0) ? 164 : 194; r[2] = 96; r[3] = 26;
}

void drawThemeChip(int i) {
  int r[4]; themeRect(i, r);
  uint16_t acc = darkMode ? THEMES[i].accent : scale565(THEMES[i].accent, 58);
  tft.fillRect(r[0], r[1], r[2], r[3], C_BG);
  tft.fillRect(r[0] + 3, r[1] + 3, 10, r[3] - 6, acc);
  tft.setTextDatum(ML_DATUM); tft.setTextFont(1);
  tft.setTextColor(C_TXT, C_BG);
  tft.drawString(THEMES[i].name, r[0] + 17, r[1] + r[3] / 2, 1);
  tft.drawRect(r[0], r[1], r[2], r[3], (i == currentTheme) ? C_TXT : C_DIM);
}

void drawBgToggle() {
  tft.fillRect(40, 124, 234, 28, C_BG);
  drawBtn(BGDARK,  "DARK",   darkMode ? C_ICE : C_DIM);
  drawBtn(BGLITE,  "LIGHT", !darkMode ? C_ICE : C_DIM);
  const int* sel = darkMode ? BGDARK : BGLITE;
  tft.drawRect(sel[0], sel[1], sel[2], sel[3], C_ICE);
}

void drawToneBtn(int i) {
  int r[4]; toneRect(i, r);
  tft.fillRect(r[0], r[1], r[2], r[3], C_BG);
  tft.drawRect(r[0], r[1], r[2], r[3], (i == alertTone) ? C_ICE : C_DIM);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor((i == alertTone) ? C_ICE : C_TXT, C_BG);
  tft.drawString(TONES[i].name, r[0] + r[2] / 2, r[1] + r[3] / 2, 2);
}

void drawCustomize() {
  tft.fillScreen(C_BG); drawBackArrow("CUSTOMIZE");
  tft.setTextFont(1); tft.setTextDatum(TL_DATUM); tft.setTextColor(C_DIM, C_BG);
  tft.drawString("THEME", 12, 28, 1);
  for (int i = 0; i < 12; i++) drawThemeChip(i);

  tft.setTextDatum(TL_DATUM); tft.setTextColor(C_DIM, C_BG);       // the chips left their own
  tft.drawString("BACKGROUND", 12, 114, 1);
  drawBgToggle();

  tft.setTextDatum(TL_DATUM); tft.setTextColor(C_DIM, C_BG);
  tft.drawString("BUZZER TONE", 12, 154, 1);
  for (int i = 0; i < 6; i++) drawToneBtn(i);
}

#endif
