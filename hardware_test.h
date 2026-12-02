// ============================================================
//  hardware_test.h
//  Wiring test — enable by uncommenting  #define HARDWARE_TEST
//  in main.ino. Tests: TFT, touch, SHT3x, DS3231, MQ135, LDR,
//  NeoPixel. Uses its own wt_ prefixed names (no clashes).
// ============================================================

#ifndef HARDWARE_TEST_H
#define HARDWARE_TEST_H

#ifdef HARDWARE_TEST

#define WT_PIN_MQ135   34
#define WT_PIN_LDR     32
#define WT_PIN_PIXEL    4
#define WT_PIN_BL      27

bool     wt_shtOk = false, wt_rtcOk = false;
uint32_t wt_lastRead = 0, wt_lastPixel = 0;
uint8_t  wt_pixelStep = 0;
String   wt_touchName = "touch the screen";

void HARDWARE_TEST_SETUP() {
  Serial.begin(115200);
  ledcAttach(WT_PIN_BL, 5000, 8);
  ledcWrite(WT_PIN_BL, 220);

  tft.init();
  tft.setRotation(3);
  uint16_t calData[5] = { 698, 895, 2968, 248, 6 };
  tft.setTouch(calData);
  tft.fillScreen(TFT_BLACK);

  Wire.begin(21, 22);
  wt_shtOk = sht31.begin(0x44);
  wt_rtcOk = rtc.begin();
  pinMode(WT_PIN_MQ135, INPUT);
  pinMode(WT_PIN_LDR, INPUT);
  pixel.begin();
  pixel.setBrightness(60);
  pixel.clear();
  pixel.show();

  tft.setTextDatum(TL_DATUM);
  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("HARDWARE TEST", 10, 6);
  tft.setTextSize(1);
  tft.setTextColor(wt_shtOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawString(wt_shtOk ? "SHT3x   OK" : "SHT3x   FAILED", 10, 32);
  tft.setTextColor(wt_rtcOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawString(wt_rtcOk ? "DS3231  OK" : "DS3231  FAILED", 10, 44);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("TFT     OK", 10, 56);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.drawString("Touch any quadrant to test touch", 10, 70);

  // quadrant lines
  tft.drawFastHLine(0, 160, 320, TFT_DARKGREY);
  tft.drawFastVLine(160, 80, 160, TFT_DARKGREY);
}

void HARDWARE_TEST_LOOP() {
  uint32_t now = millis();

  // NeoPixel R -> G -> B
  if (now - wt_lastPixel >= 600) {
    wt_lastPixel = now;
    uint32_t cols[3] = { pixel.Color(255,0,0), pixel.Color(0,255,0), pixel.Color(0,0,255) };
    pixel.setPixelColor(0, cols[wt_pixelStep]);
    pixel.show();
    wt_pixelStep = (wt_pixelStep + 1) % 3;
  }

  // Touch quadrants
  uint16_t tx, ty;
  if (tft.getTouch(&tx, &ty)) {
    wt_touchName = String(ty < 120 ? "TOP " : "BOTTOM ") + (tx < 160 ? "LEFT" : "RIGHT");
    tft.fillRect(0, 84, 320, 70, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(2);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString(wt_touchName, 160, 110);
    tft.setTextSize(1);
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.drawString(String(tx) + ", " + String(ty), 160, 135);
    tft.setTextDatum(TL_DATUM);
  }

  // Live readings
  if (now - wt_lastRead >= 2000) {
    wt_lastRead = now;
    float t  = wt_shtOk ? sht31.readTemperature() : NAN;
    float h  = wt_shtOk ? sht31.readHumidity()    : NAN;
    int   mq = analogRead(WT_PIN_MQ135);
    int   ld = analogRead(WT_PIN_LDR);
    DateTime dt = wt_rtcOk ? rtc.now() : DateTime(2000, 1, 1, 0, 0, 0);

    char line[48];
    tft.setTextSize(1);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.fillRect(0, 164, 320, 76, TFT_BLACK);
    snprintf(line, sizeof(line), "Temp %.1f C   Hum %.1f %%", t, h);
    tft.drawString(line, 10, 168);
    snprintf(line, sizeof(line), "MQ135 %d   LDR %d", mq, ld);
    tft.drawString(line, 10, 184);
    snprintf(line, sizeof(line), "RTC %02d:%02d:%02d  %02d/%02d/%04d",
             dt.hour(), dt.minute(), dt.second(), dt.day(), dt.month(), dt.year());
    tft.drawString(line, 10, 200);

    Serial.printf("T=%.1f H=%.1f MQ=%d LDR=%d RTC=%02d:%02d:%02d\n",
                  t, h, mq, ld, dt.hour(), dt.minute(), dt.second());
  }
}

#endif // HARDWARE_TEST
#endif // HARDWARE_TEST_H
