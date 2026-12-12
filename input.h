#ifndef INPUT_H
#define INPUT_H

#include "globals.h"

void showPage() {
  if      (currentPage == 0) drawClockPage();
  else if (currentPage == 1) drawSensorsPage();
  else if (currentPage == 2) drawChartPage();
  else                       drawSettingsMenu();
}

void footerTap(int x, int y) {
  if (y > 200) {
    if (x < 80 && currentPage > 0) {
      currentPage--; if (currentPage == 3) settingsView = 0; showPage();
    } else if (x > 240 && currentPage < PAGES - 1) {
      currentPage++; if (currentPage == 3) settingsView = 0; showPage();
    }
  }
}

void handleTouch() {
  uint16_t x, y;
  bool t = tft.getTouch(&x, &y);
  if (t) { x = 320 - x; lastTouchMs = millis(); }                                   // mirror X for flipped panel

  if (remShow) {                                        // any touch dismisses a reminder
    if (t) { remDismiss(); wasTouched = true; }
    return;
  }
  if (pomoRinging) {                                    // any touch silences the alarm
    if (t) { pomoRinging = false; noTone(BUZZER); pomoAdvance(); wasTouched = true; }
    return;
  }

  if (t && currentPage == 3 && settingsView == 4) lightDrag(x, y);   // continuous drag
  if (t && currentPage == 3 && settingsView == 7) blDrag(x, y);

  if (t && !wasTouched) {
    wasTouched = true;
    if (currentPage == 3) settingsTap(x, y);
    else                  footerTap(x, y);
  } else if (!t) {
    wasTouched = false;
  }
}

#endif
