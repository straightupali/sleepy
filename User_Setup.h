// ============================================================
//  User_Setup.h  — TFT_eSPI (replace the ENTIRE file contents)
//  Location: Documents/Arduino/libraries/TFT_eSPI/User_Setup.h
//  ILI9341 2.4" + XPT2046 touch, ESP32 DevKit
// ============================================================

#define ILI9341_DRIVER

#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   15
#define TFT_DC    5
#define TFT_RST   2

#define TOUCH_CS 13

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000
