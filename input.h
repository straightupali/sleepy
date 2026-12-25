#ifndef INPUT_H
#define INPUT_H

#include "globals.h"

void showPage() {
  if      (windyOn)                   drawWindy();          // she covers it until she is done
  else if (currentPage == PG_CLOCK)   drawClockPage();
  else if (currentPage == PG_SENSORS) drawSensorsPage();
  else if (currentPage == PG_CHART)   drawChartPage();
  else if (currentPage == PG_DECK)    drawDeckPage();
  else if (currentPage == PG_MEDIA)   drawMediaPage();
  else if (currentPage == PG_PC)      drawPcPage();
  else                                drawSettingsMenu();
  pcWant();                                              // the PC only measures what this page shows
}

void goPage(int p) {
  currentPage = (p + PAGES) % PAGES;                     // wraps, so Settings is one tap left of the clock
  settingsView = 0;
  autoFrom = -1; autoArmed = false;
  showPage();
}

void footerTap(int x, int y) {
  if (y <= 200) return;
  if      (x < 80)  goPage(currentPage - 1);
  else if (x > 240) goPage(currentPage + 1);
}

// a new touch / a touch that goes on / the finger is gone
static void touchDown(int x, int y) {
  if      (currentPage == PG_SETTINGS) settingsTap(x, y);
  else if (currentPage == PG_DECK)     deckDown(x, y);
  else if (currentPage == PG_MEDIA)    mediaDown(x, y);
  else                                 footerTap(x, y);
}
static void touchHeld(int x, int y) {
  if      (currentPage == PG_DECK)  deckHold();
  else if (currentPage == PG_MEDIA) mediaHold(x, y);
}
static void touchUp() {
  deckUp(); mediaUp();
}

void handleTouch() {
  uint16_t x, y;
  bool t = tft.getTouch(&x, &y);
  if (t) { x = 320 - x; lastTouchMs = millis(); }                                   // mirror X for flipped panel
  else if (wasTouched && millis() - lastTouchMs < 60) return;                       // one missed reading is not a release

  if (remShow) {                                        // any touch dismisses a reminder
    if (t) { remDismiss(); wasTouched = true; }
    return;
  }
  if (pomoRinging) {                                    // any touch silences the alarm
    if (t) { pomoRinging = false; noTone(BUZZER); pomoAdvance(); wasTouched = true; }
    return;
  }
  if (windyOn) {                                        // any touch sends Windy away
    if (t && !wasTouched) { wasTouched = true; windyTap(); } else if (!t) wasTouched = false;
    return;
  }

  if (t && currentPage == PG_SETTINGS && settingsView == 4) lightDrag(x, y);   // continuous drag
  if (t && currentPage == PG_SETTINGS && settingsView == 7) blDrag(x, y);

  if (t && !wasTouched) {
    wasTouched = true;
    touchDown(x, y);
  } else if (t) {
    touchHeld(x, y);
  } else if (wasTouched) {
    wasTouched = false;
    touchUp();
  }
}

#endif
