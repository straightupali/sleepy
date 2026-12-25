#ifndef CONFIG_H
#define CONFIG_H

// ===== pins =====
#define TFT_BL   27
#define MQ_PIN   34
#define LDR_PIN  32
#define BUZZER   17
#define TONE_SOFT 4          // tone index used for the gentle bedtime cue
#define NEO_PIN   4
#define AP_PASS_DEFAULT "sleepy1234"   // fallback hotspot password (change it on the phone page > Settings)
#define NUM_LEDS  8          // <-- set to your pixel count

// ===== auto backlight (LDR -> TFT_BL PWM) =====
#define BL_MIN       8               // dimmest duty (0-255) in a dark room
#define BL_FLOOR    10               // manual slider never goes darker than this
#define BL_FULL_PCT  80              // LDR % at which the screen is at full brightness

// ===== pages, left to right (the arrows wrap around) =====
enum { PG_CLOCK, PG_SENSORS, PG_CHART, PG_DECK, PG_MEDIA, PG_PC, PG_SETTINGS, PAGES };

// ===== PC link (pc_link.h) =====
#define PC_PORT 7420         // the app in pc/ connects to this TCP port

// ===== MQ135 -> ppm (CO2 curve) =====
//#define RUN_MQ_CAL                 // uncomment to print a calibrated R0
#define RLOAD          10.0          // module load resistor (kOhm)
#define MQ_VCC          5.0          // MQ135 supply voltage
#define MQ_DIVIDER      1.0          // 0.66 if 5V->3.3V divider is fitted
#define CLEAN_AIR_RATIO 3.6          // datasheet Rs/R0 in fresh air
#define MQ_A    116.6020682
#define MQ_B   -2.769034857

// ===== touch =====
//#define RUN_TOUCH_CAL              // uncomment to print calData

// ===== 2-hour history =====
#define HIST       240               // points (240 * 30s = 2h)
#define SAMPLE_MS  30000UL

// ===== chart plot area =====
#define PLOT_X 30
#define PLOT_Y 44
#define PLOT_W 274
#define PLOT_H 148

#endif
