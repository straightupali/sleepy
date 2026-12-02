// TFT_eSPI setup for Sleepy (ESP32 + ILI9341 2.4" + XPT2046 touch).
// Replace the ENTIRE contents of Documents/Arduino/libraries/TFT_eSPI/User_Setup.h with this file.

#define ILI9341_DRIVER

#define TFT_CS    15
#define TFT_DC     5
#define TFT_RST    2
#define TFT_MOSI  23
#define TFT_SCLK  18
#define TFT_MISO  19
#define TOUCH_CS  13

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

#define SPI_FREQUENCY       40000000
#define SPI_TOUCH_FREQUENCY  2500000
