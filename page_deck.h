#ifndef PAGE_DECK_H
#define PAGE_DECK_H

#include <Preferences.h>
#include "globals.h"
#include "pc_link.h"

// ---- macro deck: 4 layers of 12 buttons, set up on the phone page, run by the PC app ----
// Each button is one NVS string "d<layer><button>" = type TAB icon TAB colour TAB label TAB value. Only label, icon,
// colour and type stay in RAM; the value is read when the button is used. A button that was never touched shows its default.
#define DK_LAYERS 4
#define DK_KEYS   12
#define DK_VALUE  160            // longest value in bytes
enum { DK_NONE, DK_KEY, DK_TEXT, DK_OPEN, DK_MEDIA, DK_SYS, DK_CMD, DK_MULTI, DK_SLEEPY, DK_TYPES };
const char* const DK_TYPE[DK_TYPES] = {"none", "key", "text", "open", "media", "sys", "cmd", "multi", "sleepy"};
#define DK_COLORS 9              // 0 theme accent, 1 red, 2 yellow, 3 green, 4 cyan, 5 blue, 6 violet, 7 pink, 8 white
struct DeckKey { char label[25]; uint8_t icon, color, type, live; };      // live: 1 mutes the microphone, 2 the sound
DeckKey deck[DK_LAYERS][DK_KEYS];
int deckLayer = 0;
static const uint8_t LAYER_COLOR[DK_LAYERS] = {1, 4, 3, 2};

// what a new Sleepy shows on layers 1 and 2 (icon numbers: dashboard/deck_icons.json)
static const char* const DECK_DEFAULT[2][DK_KEYS] = {
  { "1\t17\t0\tCopy\tctrl+c", "1\t18\t0\tPaste\tctrl+v", "1\t20\t0\tUndo\tctrl+z", "1\t25\t4\tScreenshot\twin+shift+s",
    "3\t11\t3\tSpotify\tspotify:", "3\t53\t1\tYouTube\thttps://youtube.com", "3\t56\t2\tClaude\thttps://claude.ai", "1\t36\t5\tFiles\twin+e",
    "4\t6\t8\tVol -\tvol-", "4\t5\t8\tVol +\tvol+", "4\t1\t3\tPlay\ttoggle", "5\t26\t1\tLock\tlock" },
  { "8\t77\t2\tLight\tlight", "8\t76\t1\tFocus\tfocus", "8\t28\t6\tDark mode\tdark", "8\t75\t0\tClock\tpage 1",
    "1\t30\t5\tDesktop\twin+d", "1\t80\t3\tTask mgr\tctrl+shift+esc", "5\t8\t8\tMic\tmic", "5\t31\t8\tScreen off\tscreenoff",
    "4\t3\t8\tPrevious\tprev", "4\t1\t3\tPlay\ttoggle", "4\t4\t8\tNext\tnext", "4\t7\t8\tMute\tmute" },
};

static void deckKeyName(int l, int k, char* out) { sprintf(out, "d%d%x", l, k); }
static String deckRaw(int l, int k) {
  char id[4]; deckKeyName(l, k, id);
  Preferences p; p.begin("envmon", true);
  String s = p.getString(id, l < 2 ? DECK_DEFAULT[l][k] : "");
  p.end();
  return s;
}
static void deckParse(const String& raw, DeckKey& d, String* value) {
  char b[DK_VALUE + 48]; copyText(b, raw.c_str(), sizeof(b));
  char* f[5]; splitTabs(b, f, 5);
  d.type  = constrain(atoi(f[0]), 0, DK_TYPES - 1);
  d.icon  = constrain(atoi(f[1]), 0, DECK_ICONS - 1);
  d.color = constrain(atoi(f[2]), 0, DK_COLORS - 1);
  copyText(d.label, f[3], sizeof(d.label));
  d.live  = d.type == DK_SYS && !strcmp(f[4], "mic") ? 1 : d.type == DK_MEDIA && !strcmp(f[4], "mute") ? 2 : 0;
  if (value) *value = f[4];
}
void deckLoad() {
  for (int l = 0; l < DK_LAYERS; l++) for (int k = 0; k < DK_KEYS; k++) deckParse(deckRaw(l, k), deck[l][k], nullptr);
}
String deckValue(int l, int k) { DeckKey d; String v; deckParse(deckRaw(l, k), d, &v); return v; }
// false = the storage is full
static bool deckStore(int l, int k, const String& raw) {
  char id[4]; deckKeyName(l, k, id);
  Preferences p; p.begin("envmon", false);
  bool ok = p.putString(id, raw) == raw.length();
  p.end();
  if (ok) deckParse(raw, deck[l][k], nullptr);
  return ok;
}

// ---------------- drawing ----------------
const int DK_W = 76, DK_H = 62;
static int deckHeld = -1; static bool deckRepeat = false, noteOn = false; static unsigned long deckNextMs = 0, noteUntil = 0, failUntil = 0; static int failKey = -1;
static void keyPos(int k, int& x, int& y) { x = 2 + k % 4 * 80; y = 4 + k / 4 * 66; }

uint16_t deckColor(int c) {
  static const uint16_t COL[DK_COLORS] = {0, R565(255,92,92), R565(255,200,64), R565(88,214,125), R565(64,206,224), R565(96,150,255), R565(176,128,255), R565(255,126,182), R565(232,240,248)};
  if (c <= 0 || c >= DK_COLORS) return C_ICE;
  if (c == 8) return C_TXT;
  return darkMode ? COL[c] : scale565(COL[c], 62);
}

static bool deckMuted(const DeckKey& d) { return (d.live == 1 && micMuted) || (d.live == 2 && sndMuted); }
void drawDeckKey(int k, bool pressed, bool failed) {
  int x, y; keyPos(k, x, y);
  const DeckKey& d = deck[deckLayer][k];
  if (d.type == DK_NONE) {
    tft.fillRect(x, y, DK_W, DK_H, C_BG);
    tft.drawSmoothRoundRect(x, y, 8, 7, DK_W - 1, DK_H - 1, C_GRID, C_BG);
    return;
  }
  uint16_t col = (pcOn || d.type == DK_SLEEPY) ? deckColor(d.color) : C_DIM;          // grey = needs the PC
  bool red = !failed && !pressed && deckMuted(d);                                       // muted: the whole button is red
  uint16_t bg  = failed ? C_TEMP : pressed ? col : red ? R565(205,38,56) : C_CARD, fg = (failed || pressed) ? C_BG : red ? TFT_WHITE : col;
  tft.fillSmoothRoundRect(x, y, DK_W, DK_H, 8, bg, C_BG);
  bool text = d.label[0] && isAscii(d.label);
  drawIcon(red && d.icon == ICON_MIC ? (int)ICON_MICOFF : d.icon, x + (DK_W - 32) / 2, y + (text ? 6 : 15), fg, bg);
  if (!text) return;
  int f = tft.textWidth(d.label, 2) <= DK_W - 4 ? 2 : 1;
  char t[13]; copyText(t, d.label, f == 2 ? sizeof(t) : (size_t)13);
  tft.setTextDatum(MC_DATUM); tft.setTextColor((failed || pressed) ? C_BG : red ? TFT_WHITE : pcOn || d.type == DK_SLEEPY ? C_TXT : C_DIM, bg);
  tft.drawString(t, x + DK_W / 2, d.icon ? y + 50 : y + DK_H / 2, f);
}

void drawDeckLayers() {
  tft.fillRect(80, 208, 160, 32, C_BG);
  tft.setTextDatum(MC_DATUM);
  for (int i = 0; i < DK_LAYERS; i++) {
    uint16_t c = deckColor(LAYER_COLOR[i]), bg = i == deckLayer ? c : C_CARD;
    tft.fillSmoothRoundRect(84 + i * 40, 211, 32, 25, 6, bg, C_BG);
    tft.setTextColor(i == deckLayer ? C_BG : c, bg);
    tft.drawNumber(i + 1, 100 + i * 40, 223, 2);
  }
}

// short message where the layer buttons are
static void deckNote(const char* s, uint16_t col) {
  if (!showing(PG_DECK)) return;
  tft.fillRect(80, 208, 160, 32, C_BG);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(col, C_BG);
  char t[27]; copyText(t, s, sizeof(t));
  tft.drawString(t, 160, 224, tft.textWidth(t, 2) <= 158 ? 2 : 1);
  noteOn = true; noteUntil = millis() + 1800;
}

void drawDeckPage() {
  deckHeld = failKey = -1; noteOn = false;
  tft.fillScreen(C_BG);
  drawNav(PG_DECK);
  bool any = false;
  for (int k = 0; k < DK_KEYS; k++) any |= deck[deckLayer][k].type != DK_NONE;
  if (any) for (int k = 0; k < DK_KEYS; k++) drawDeckKey(k, false, false);
  else drawNotice(ICON_KEYS, "Empty layer", "Add buttons on the phone page");
}
static void deckRedraw(int l) { if (showing(PG_DECK) && l == deckLayer) drawDeckPage(); }

void deckSetLayer(int l) {
  if (l == deckLayer) return;
  deckLayer = constrain(l, 0, DK_LAYERS - 1);
  if (showing(PG_DECK)) drawDeckPage();
}

// ---------------- running a button ----------------
// buttons that control Sleepy itself (they work without the PC). Returns a short note, or nullptr if there is no such action.
static const char* sleepyDo(const char* a) {
  static char note[27];
  int n = 0; const char* sp = strchr(a, ' '); if (sp) n = atoi(sp + 1);
  if (!strcmp(a, "light")) {
    lightOn = !lightOn; lightDirty = true;
    if (!wakeLightOn) applyLight();
    return lightOn ? "Night light on" : "Night light off";
  }
  if (!strncmp(a, "preset ", 7) && n >= 1 && n <= 8) {
    lightHue = presetHue[n - 1]; lightBri = presetBri[n - 1]; lightOn = true; activePreset = n - 1; lightDirty = true;
    if (!wakeLightOn) applyLight();
    snprintf(note, sizeof(note), "Light preset %d", n); return note;
  }
  if (!strcmp(a, "focus")) {
    pomoActive = !pomoActive; pomoPhase = 0;
    if (pomoActive) pomoEndMs = millis() + (unsigned long)pomoWork * 60000UL;
    snprintf(note, sizeof(note), pomoActive ? "Focus: %d min" : "Focus stopped", pomoWork); return note;
  }
  if (!strcmp(a, "dark"))  { darkMode = !darkMode; applyTheme(currentTheme); custDirty = true; showPage(); return ""; }
  if (!strncmp(a, "page ", 5)  && n >= 1 && n <= PAGES)     { goPage(n - 1); return ""; }
  if (!strncmp(a, "layer ", 6) && n >= 1 && n <= DK_LAYERS) { deckSetLayer(n - 1); return ""; }
  if (!strncmp(a, "bright ", 7)) {                               // bright +20 / bright -20 (percent)
    manualBri = constrain(manualBri + n * 255 / 100, 0, 255); autoBri = false; custDirty = true;
    snprintf(note, sizeof(note), "Screen %d%%", manualBri * 100 / 255); return note;
  }
  return nullptr;
}

// runs a button; returns nullptr if it was done or sent, else why not
const char* deckRun(int l, int k) {
  const DeckKey d = deck[l][k];
  if (d.type == DK_NONE) return "Empty button";
  if (d.type != DK_SLEEPY && !pcOn) return "PC not connected";
  String v = deckValue(l, k);
  deckRepeat = d.type == DK_MEDIA && v.startsWith("vol");          // volume repeats while the button is held
  if (d.type != DK_SLEEPY) { pcRun(DK_TYPE[d.type], v, d.label); return nullptr; }
  const char* note = sleepyDo(v.c_str());
  if (!note) return "Unknown action";
  if (note[0]) deckNote(note, C_OK);
  return nullptr;
}

static void deckFail(int k, const char* why) {
  if (k >= 0) { failKey = k; failUntil = millis() + 700; drawDeckKey(k, false, true); }
  deckNote(why, C_TEMP);
}
// muted or not muted any more: only those buttons are drawn again
void deckMutes() {
  if (showing(PG_DECK)) for (int k = 0; k < DK_KEYS; k++) if (deck[deckLayer][k].live && k != deckHeld && k != failKey) drawDeckKey(k, false, false);
}
// the PC answered: only a problem is worth showing
void deckResult() { if (!pcReOk) deckFail(-1, pcReMsg[0] ? pcReMsg : "That did not work"); }

// ---------------- touch ----------------
void deckDown(int x, int y) {
  if (y >= 204) {
    if (x >= 80 && x < 240) deckSetLayer((x - 80) / 40); else footerTap(x, y);
    return;
  }
  int k = min(y / 66, 2) * 4 + min(x / 80, 3);
  if (deck[deckLayer][k].type == DK_NONE) return;
  deckHeld = k; deckNextMs = millis() + 450;
  drawDeckKey(k, true, false);
  const char* err = deckRun(deckLayer, k);
  if (err) { deckHeld = -1; deckFail(k, err); }
}
void deckHold() {
  if (deckHeld < 0 || !deckRepeat || !past(deckNextMs)) return;
  deckRun(deckLayer, deckHeld); deckNextMs = millis() + 120;
}
void deckUp() {
  if (deckHeld < 0) return;
  int k = deckHeld; deckHeld = -1;
  if (showing(PG_DECK)) drawDeckKey(k, false, false);
}
// call every loop(): ends the red flash and the message
void deckTick() {
  if (!showing(PG_DECK)) return;
  if (failKey >= 0 && past(failUntil)) { int k = failKey; failKey = -1; if (k != deckHeld) drawDeckKey(k, false, false); }
  if (noteOn && past(noteUntil)) { noteOn = false; drawDeckLayers(); }
}

#endif
