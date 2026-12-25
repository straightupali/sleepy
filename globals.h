#ifndef GLOBALS_H
#define GLOBALS_H

#include <SPI.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <RTClib.h>
#include <Adafruit_SHT31.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"

// ===== hardware objects =====
TFT_eSPI          tft = TFT_eSPI();
RTC_DS3231        rtc;
Adafruit_SHT31    sht = Adafruit_SHT31();
Adafruit_NeoPixel strip(NUM_LEDS, NEO_PIN, NEO_GRB + NEO_KHZ800);

// ===== calibration values =====
float    R0 = 76.63;                               // MQ135 (calibrate in clean air)
uint16_t calData[5] = { 300, 3600, 300, 3600, 7 }; // touch (generic default)

// ===== 2-hour history buffers =====
float hTemp[HIST], hHum[HIST], hAir[HIST], hLgt[HIST];
int   histCount = 0, histHead = 0;
unsigned long lastSampleMs = 0;

// ===== palette (assigned in initPalette) =====
uint16_t C_BG, C_ICE, C_TXT, C_DIM, C_GRID, C_OK;
uint16_t C_TEMP, C_HUM, C_AIR, C_LGT, C_CARD, C_SOFT;     // C_CARD = raised key or tile, C_SOFT = small print on it

const int MINI_X[3] = { 53, 160, 267 };

// ===== settings state =====
int  settingsView = 0;            // 0 menu, 1 time, 2 sleep, 3 pomo, 4 light, 5 customize, 6 wifi, 7 more
int  editH = 0, editM = 0;
int  bedH = 23, bedM = 0, wakeH = 7, wakeM = 0;
bool schedOn = false; bool bedFired = false, wakeFired = false;
int  pomoWork = 25, pomoBreak = 5; bool pomoActive = false; int pomoPhase = 0;
unsigned long pomoEndMs = 0; int lastPomoSec = -1; int lastFillDeg = -1; bool pomoRinging = false;
uint8_t lightHue = 0, lightBri = 128; bool lightOn = true;
uint8_t presetHue[8] = {0, 32, 64, 96, 128, 160, 192, 224};   // default rainbow
uint8_t presetBri[8] = {200, 200, 200, 200, 200, 200, 200, 200};
bool presetSaveMode = false; int activePreset = -1;
int  currentTheme = 0, alertTone = 0; bool custDirty = false; bool darkMode = true;
char wifiSSID[33] = "", wifiPass[65] = "";        // saved credentials
char inSSID[33]   = "", inPass[65]   = "";        // entry buffers
int  wifiStage = 0;       // 0 = network list, 1 = password keyboard
int  kbMode = 0;          // 0 lower, 1 upper, 2 symbols
int  wifiNetCount = 0; bool wifiDirty = false;
bool autoBri = true; int blDuty = 255; uint8_t manualBri = 255; int lastBlKx = -1;   // auto backlight (LDR)
char webPin[8] = "";   // phone control PIN (shown on MORE, generated on first boot)
bool alertsOn = true, wakeLight = true, wakeLightOn = false; const char* alertMsg = nullptr;   // automations.h
uint16_t alertCo2 = 1200; uint8_t alertTemp = 26, wakeRamp = 20, wakeHold = 10, wakeCol = 0; bool alertQuiet = true;   // phone Settings tab
char apPass[64] = ""; bool co2Sim = false;   // hotspot password; MQ135 has no signal (values are simulated)
bool apOn = false;      // fallback hotspot is up (web_server.h)
bool kbSsid = false;      // keyboard is typing the network name (manual entry)
int  timeMode = 0;        // set-time screen: 0 = time, 1 = date
int  editY = 2026, editMo = 1, editD = 1;
int  lastHueKx = -1, lastBriKx = -1;                // slider knob positions
unsigned long lastTouchMs = 0;                      // for idle autosave
bool schedDirty = false, pomoDirty = false, lightDirty = false, presetsDirty = false;   // pending NVS writes

// ===== button rects {x,y,w,h} =====
const int TUP_H[4]={66,60,48,32},  TDN_H[4]={66,150,48,32};
const int TUP_M[4]={172,60,48,32}, TDN_M[4]={172,150,48,32};
const int TSAVE[4]={110,196,100,30};
const int TMODE[4]={236,4,78,24};
const int BLBAR[4]={20,44,280,22};     // MORE: manual brightness slider
const int PINR[4]={20,182,280,22};       // MORE: phone PIN (tap = new PIN)
const int TAUTO[4]={20,78,130,26};     // MORE: AUTO brightness toggle
const int MORE_CUST[4]={20,118,280,24}, MORE_WIFI[4]={20,148,280,24};      // TIME <-> DATE toggle
// sleep schedule: BED row (y50) + WAKE row (y100), each  [-H] HH [+H]  [-M] MM [+M]
const int BDH[4]={56,50,30,28},  BIH[4]={120,50,30,28};
const int BDM[4]={176,50,30,28}, BIM[4]={240,50,30,28};
const int WDH[4]={56,100,30,28}, WIH[4]={120,100,30,28};
const int WDM[4]={176,100,30,28},WIM[4]={240,100,30,28};
const int STOG[4]={110,182,100,30};
const int PUP_W[4]={66,62,48,30},  PDN_W[4]={66,148,48,30};
const int PUP_B[4]={172,62,48,30}, PDN_B[4]={172,148,48,30};
const int PSTART[4]={90,190,140,30};
const int PSTOP[4]={110,206,100,28};
const int HUEBAR[4]={20,38,280,22}, BRIBAR[4]={20,76,280,20};
const int PREVIEW[4]={20,102,120,26}, LTOG[4]={168,102,132,26};
const int PMODE[4]={188,130,112,22};   // preset LOAD/SAVE mode toggle
const int BGDARK[4]={48,126,100,24}, BGLITE[4]={172,126,100,24};   // customize bg mode

// ===== text tables =====
const char* DAYS[]   = {"SUNDAY","MONDAY","TUESDAY","WEDNESDAY","THURSDAY","FRIDAY","SATURDAY"};
const char* MONTHS[] = {"JANUARY","FEBRUARY","MARCH","APRIL","MAY","JUNE","JULY","AUGUST","SEPTEMBER","OCTOBER","NOVEMBER","DECEMBER"};
const char* MENU[]   = {"SET TIME","SLEEP SCHEDULE","SET POMODORO","SET LIGHT","MORE"};

// ===== runtime =====
int  currentPage = 0;
int  lastSecond = -1, lastMinute = -1, lastDay = -1;
unsigned long lastSensorMs = 0, lastClkChk = 0;
bool wasTouched = false;
bool pcOn = false;                                  // a PC is linked (pc_link.h)
bool autoMedia = true, showWindy = true;            // phone page > PC: Now playing opens by itself; Windy shows when she is called
int  autoFrom = -1;                                 // the page Now playing took the place of when it opened by itself
bool autoArmed = false;                             // it may still open for the music that just started; picking a page yourself ends that
bool windyOn = false;                               // Windy covers the screen (page_windy.h)

// ================= prototypes =================
// ui.h
void initPalette();
void drawNav(int active);
void drawBtn(const int* r, const char* label, uint16_t txt);
void drawBackArrow(const char* title);
void flash(const int* r);
void drawTracked(const char* s, int x, int y, int tr);
int  trackedWidth(const char* s, int tr);
void drawTrackedCentered(const char* s, int cx, int y, int tr);
void beep(int ms);
void hue2rgb(uint8_t pos, uint8_t& r, uint8_t& g, uint8_t& b);
void fatal(const char* msg);
bool inRect(int x, int y, const int* r);
bool backHit(int x, int y);
void drawIcon(int icon, int x, int y, uint16_t fg, uint16_t bg);
void drawMask(int x, int y, int w, int h, const uint8_t* m, uint16_t fg, uint16_t bg);
bool isAscii(const char* s);
void copyText(char* dst, const char* src, size_t cap);

// automations.h
void checkAlerts();
void wakeLightTick(const DateTime& n);
void lschLoad();
void lschTick(const DateTime& n);

// reminders.h
bool remShow = false;     // a reminder is on screen (touch dismisses it)
static bool covered() { return remShow || windyOn; }   // the page underneath must not draw
void remLoad();
void remTick(const DateTime& n);
void remDismiss();
void drawNextReminder(const DateTime& n);

// scores.h
void logAdd(float t, float h, float ppm, float lgt);

// sensors.h
void  pushSample();
int   readLightPct();
void  updateBacklight();
float readMQ135PPM();

// page_clock.h
void drawClockPage();
void drawTime(DateTime now);
void drawSeconds(DateTime now);
void drawDate(DateTime now, int dow);

// page_sensors.h
void drawSensorsPage();
void updateSensors();
void drawFeatured(float t);
void drawMini(int i, const char* val);

// page_chart.h
void drawChartPage();
void drawChartPlot();
int  yFor(float v, float lo, float hi);
void plotSeries(float* buf, float lo, float hi, uint16_t col);

// page_settings.h
void drawSettingsMenu();
void openView();
void drawTimeSet();  void drawTimeValue();
void drawSleepSet(); void drawSleepValues(); void drawSleepToggle(); void drawSleepDuration();
void drawPomoSet();  void drawPomoValues(); void drawPomoRing(); void pomoTick(); void fillWedge(int cx,int cy,int rIn,int rOut,int aDeg,uint16_t col);
void pomoAdvance(); void drawPomoAlert();
void drawLightSet(); void drawHueBar();     void drawBriBar(); void drawPreview(); void drawLightToggle();
void presetRect(int i, int* r); void drawPreset(int i); void drawPresets(); void drawPresetMode();
void loadPreset(int i); void savePresetSlot(int i);
void applyLight();
void settingsTap(int x, int y);
void lightDrag(int x, int y);

// pc_link.h
void pcTick();
void pcDrop();
void pcWant();
void pcRoom();

// page_deck.h
void deckLoad();
void drawDeckPage();
void drawDeckLayers();
void deckDown(int x, int y); void deckHold(); void deckUp();
void deckTick();

// page_media.h
void drawMediaPage();
void mediaDown(int x, int y); void mediaHold(int x, int y); void mediaUp();
void mediaTick();
void mediaAuto();

// page_windy.h
void drawWindy();
void windyTap();
void windyTick();

// page_pc.h
void tilesLoad();
void drawPcPage();
void pcTiles(bool sample);
void tileKeys(char* out, size_t cap);

// input.h
void handleTouch();
void footerTap(int x, int y);
void showPage();
void goPage(int p);

// customize.h
void applyTheme(int i);
void playTone(int p);
void themeRect(int i, int* r);
void toneRect(int i, int* r);
void drawThemeChip(int i);
void drawToneBtn(int i);
void drawAutoBtn(); void drawMore(); void blDrag(int x, int y);
void drawBgToggle();
void drawCustomize();

// wifi_page.h
void openWifi();
void wifiTap(int x, int y);
void drawWifiList();

// storage.h
void loadSettings();
void saveSched();
void savePomo();
void saveLight();
void savePresets();
void saveCustomize();
void saveWifi();
void newWebPin();
void savePin();
void flushStorage();

// calibrate.h
#ifdef RUN_TOUCH_CAL
void touchCalibrate();
#endif
#ifdef RUN_MQ_CAL
void mqCalibrate();
#endif

#endif
