#ifndef WIFI_PAGE_H
#define WIFI_PAGE_H

#include <WiFi.h>
#include "globals.h"

// forward declarations (all live in one translation unit)
void drawWifiList();
void drawWifiKeyboard();
void drawPwField();
void wifiScanAndList();
void wifiConnectFromEntry();
void kbTap(int x, int y);

// ---- keyboard layout ----
const char* KB_ROWS[3][3] = {
  {"qwertyuiop", "asdfghjkl", "zxcvbnm"},   // lower
  {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},   // upper
  {"1234567890", "-/:()@&_.", "#$%*+?!"},   // symbols
};
const int KB_SHIFT[4]   = {6,140,44,28};
const int KB_BSP[4]     = {271,140,43,28};
const int KB_MODE[4]    = {6,170,60,28};
const int KB_SPACE[4]   = {70,170,160,28};
const int KB_CONNECT[4] = {234,170,80,28};
const int WRESCAN[4]    = {60,200,100,26};
const int WOTHER[4]     = {170,200,100,26};   // type a network name by hand

// ---- status line under the title ----
void drawWifiStatus() {
  tft.fillRect(0, 28, 320, 16, C_BG);
  tft.setTextFont(1); tft.setTextDatum(TL_DATUM);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(C_OK, C_BG);
    char b[56]; snprintf(b, sizeof(b), "Connected to %s", WiFi.SSID().c_str());
    tft.drawString(b, 14, 30, 1);
    tft.setTextDatum(TR_DATUM);
    tft.drawString(WiFi.localIP().toString(), 306, 30, 1);
  } else if (apOn) {
    tft.setTextColor(C_ICE, C_BG);
    tft.drawString(String("Hotspot: Sleepy") + (strlen(apPass) <= 15 ? String("  pw ") + apPass : String()), 14, 30, 1);
    tft.setTextDatum(TR_DATUM);
    tft.drawString("192.168.4.1", 306, 30, 1);
  } else {
    tft.setTextColor(C_DIM, C_BG);
    tft.drawString("not connected", 14, 30, 1);
  }
}

// ---- network list ----
void drawWifiList() {
  kbSsid = false;
  tft.fillScreen(C_BG); drawBackArrow("WIFI");
  drawWifiStatus();

  if (wifiNetCount == 0) {
    tft.setTextDatum(MC_DATUM); tft.setTextColor(C_DIM, C_BG);
    tft.drawString("no networks found", 160, 120, 2);
  }
  for (int i = 0; i < wifiNetCount; i++) {
    int ry = 48 + i * 24;
    tft.drawRect(14, ry, 292, 22, C_DIM);
    tft.setTextDatum(ML_DATUM); tft.setTextColor(C_TXT, C_BG);
    char nm[26]; strncpy(nm, WiFi.SSID(i).c_str(), 22); nm[22] = 0;
    if (WiFi.SSID(i).length() > 22) strcpy(nm + 20, "..");        // keep clear of the dBm text
    tft.drawString(nm, 20, ry + 11, 2);
    tft.setTextDatum(MR_DATUM); tft.setTextColor(C_DIM, C_BG);
    char r[12]; snprintf(r, sizeof(r), "%ddBm", (int)WiFi.RSSI(i));
    tft.drawString(r, 300, ry + 11, 1);
  }
  drawBtn(WRESCAN, "RESCAN", C_ICE);
  drawBtn(WOTHER,  "OTHER",  C_ICE);
}

void wifiScanAndList() {
  tft.fillScreen(C_BG); drawBackArrow("WIFI");
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_DIM, C_BG);
  tft.drawString("Scanning...", 160, 120, 2);
  WiFi.scanDelete();
  if (WiFi.status() != WL_CONNECTED) {      // a pending connect makes scans fail
    WiFi.disconnect(false);                 // but never drop a live connection
    delay(100);
  }
  int n = -1;
  for (int t = 0; t < 3 && n <= 0; t++) {   // retry: first scan is often empty
    n = WiFi.scanNetworks(false, true);     // blocking, include hidden
    Serial.printf("wifi scan try %d -> %d\n", t + 1, n);
    if (n <= 0) delay(300);
  }
  wifiNetCount = (n < 0) ? 0 : (n > 6 ? 6 : n);
  drawWifiList();
}

void openWifi() {
  WiFi.mode(apOn ? WIFI_AP_STA : WIFI_STA);
  wifiStage = 0;
  wifiScanAndList();
}

// ---- password keyboard ----
void drawKey(int x, int y, int w, int h, const char* lbl, uint16_t fg) {
  tft.drawRect(x, y, w, h, C_DIM);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(fg, C_BG);
  tft.drawString(lbl, x + w / 2, y + h / 2, 2);
}

void drawPwField() {
  tft.fillRect(14, 46, 292, 26, C_BG);
  tft.drawRect(14, 46, 292, 26, C_ICE);
  tft.setTextDatum(ML_DATUM); tft.setTextColor(C_TXT, C_BG);
  tft.drawString(kbSsid ? inSSID : inPass, 20, 59, 2);
}

void drawWifiKeyboard() {
  tft.fillScreen(C_BG); drawBackArrow(kbSsid ? "NETWORK" : "PASSWORD");
  tft.setTextFont(1); tft.setTextDatum(TL_DATUM); tft.setTextColor(C_DIM, C_BG);
  char s[48]; if (kbSsid) snprintf(s, sizeof(s), "network name"); else snprintf(s, sizeof(s), "for  %s", inSSID);
  tft.drawString(s, 14, 30, 1);

  drawPwField();

  const char** rows = KB_ROWS[kbMode];
  char k[2] = {0, 0};
  for (int c = 0; c < 10; c++) { k[0] = rows[0][c]; drawKey(6 + c * 31, 80, 29, 28, k, C_TXT); }
  for (int c = 0; c < 9;  c++) { k[0] = rows[1][c]; drawKey(21 + c * 31, 110, 29, 28, k, C_TXT); }
  drawKey(KB_SHIFT[0], KB_SHIFT[1], KB_SHIFT[2], KB_SHIFT[3], kbMode == 1 ? "SH" : "sh", kbMode == 1 ? C_ICE : C_TXT);
  for (int c = 0; c < 7;  c++) { k[0] = rows[2][c]; drawKey(54 + c * 31, 140, 29, 28, k, C_TXT); }
  drawKey(KB_BSP[0], KB_BSP[1], KB_BSP[2], KB_BSP[3], "<-", C_TXT);
  drawKey(KB_MODE[0], KB_MODE[1], KB_MODE[2], KB_MODE[3], kbMode == 2 ? "abc" : "123", C_ICE);
  drawKey(KB_SPACE[0], KB_SPACE[1], KB_SPACE[2], KB_SPACE[3], "space", C_TXT);
  drawKey(KB_CONNECT[0], KB_CONNECT[1], KB_CONNECT[2], KB_CONNECT[3], kbSsid ? "NEXT" : "CONNECT", C_OK);
}

void kbAppend(char c) {
  char* buf = kbSsid ? inSSID : inPass;
  int n = strlen(buf);
  if (n < (kbSsid ? 32 : 64)) { buf[n] = c; buf[n + 1] = 0; drawPwField(); }
}

void kbTap(int x, int y) {
  if (inRect(x, y, KB_BSP))   { char* buf = kbSsid ? inSSID : inPass; int n = strlen(buf); if (n > 0) buf[n - 1] = 0; drawPwField(); return; }
  if (inRect(x, y, KB_MODE))  { kbMode = (kbMode == 2) ? 0 : 2; drawWifiKeyboard(); return; }
  if (inRect(x, y, KB_SHIFT)) { kbMode = (kbMode == 2) ? 0 : (kbMode ^ 1); drawWifiKeyboard(); return; }
  if (inRect(x, y, KB_SPACE)) { kbAppend(' '); return; }
  if (inRect(x, y, KB_CONNECT)) {
    if (kbSsid) { if (inSSID[0]) { kbSsid = false; inPass[0] = 0; kbMode = 0; drawWifiKeyboard(); } }
    else wifiConnectFromEntry();
    return;
  }

  const char** rows = KB_ROWS[kbMode];
  if (y >= 80  && y < 108) { int c = (x - 6)  / 31; if (x >= 6  && c >= 0 && c < 10) kbAppend(rows[0][c]); return; }
  if (y >= 110 && y < 138) { int c = (x - 21) / 31; if (x >= 21 && c >= 0 && c < 9)  kbAppend(rows[1][c]); return; }
  if (y >= 140 && y < 168) { if (x >= 54 && x < 271) { int c = (x - 54) / 31; if (c >= 0 && c < 7) kbAppend(rows[2][c]); } return; }
}

// ---- connect ----
void wifiConnectFromEntry() {
  tft.fillScreen(C_BG); drawBackArrow("WIFI");
  tft.setTextDatum(MC_DATUM); tft.setTextColor(C_ICE, C_BG);
  tft.drawString("Connecting...", 160, 110, 4);

  WiFi.disconnect();
  WiFi.begin(inSSID, inPass);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(200);

  tft.fillScreen(C_BG); drawBackArrow("WIFI");
  tft.setTextDatum(MC_DATUM);
  if (WiFi.status() == WL_CONNECTED) {
    tft.setTextColor(C_OK, C_BG);  tft.drawString("Connected", 160, 100, 4);
    tft.setTextColor(C_TXT, C_BG); tft.drawString(WiFi.localIP().toString(), 160, 140, 2);
    strncpy(wifiSSID, inSSID, 32); wifiSSID[32] = 0;      // remember only a network that worked
    strncpy(wifiPass, inPass, 64); wifiPass[64] = 0;
    saveWifi();
  } else {
    tft.setTextColor(C_TEMP, C_BG); tft.drawString("Failed", 160, 110, 4);
    if (wifiSSID[0]) WiFi.begin(wifiSSID, wifiPass);      // go back to the saved network
  }
  delay(1600);
  wifiStage = 0;
  wifiScanAndList();
}

// ---- tap router for the WiFi screen ----
void wifiTap(int x, int y) {
  if (wifiStage == 1) { kbTap(x, y); return; }
  if (inRect(x, y, WRESCAN)) { wifiScanAndList(); return; }
  if (inRect(x, y, WOTHER)) {
    inSSID[0] = 0; inPass[0] = 0; kbMode = 0; kbSsid = true; wifiStage = 1;
    drawWifiKeyboard();
    return;
  }
  for (int i = 0; i < wifiNetCount; i++) {
    int ry = 48 + i * 24;
    if (x >= 14 && x < 306 && y >= ry && y < ry + 22) {
      strncpy(inSSID, WiFi.SSID(i).c_str(), 32); inSSID[32] = 0;
      inPass[0] = 0; kbMode = 0; wifiStage = 1;
      drawWifiKeyboard();
      return;
    }
  }
}

#endif
