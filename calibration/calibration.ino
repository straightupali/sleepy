// Touch calibration — upload, touch the corners when asked,
// then copy the printed calData line into main.ino and hardware_test.h
#include <TFT_eSPI.h>
TFT_eSPI tft;

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);

  uint16_t calData[5];
  tft.calibrateTouch(calData, TFT_WHITE, TFT_BLACK, 15);

  Serial.print("uint16_t calData[5] = { ");
  for (int i = 0; i < 5; i++) {
    Serial.print(calData[i]);
    if (i < 4) Serial.print(", ");
  }
  Serial.println(" };");

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_GREEN);
  tft.drawString("Done - see Serial Monitor", 20, 110, 2);
}

void loop() {}
