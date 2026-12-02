// ============================================================
//  ESP32 Sensor Test
//  Sensors : MQ135, SHT3x, DS3231, LDR
//  Output  : Serial monitor @ 115200 baud
//  Extra   : NeoPixel blinks Red → Green → Blue on loop
// ============================================================
//
//  Required libraries (install via Arduino Library Manager):
//    - Adafruit SHT31 Library   (by Adafruit)
//    - RTClib                   (by Adafruit)
//    - Adafruit NeoPixel        (by Adafruit)
//
//  No dedicated library needed for MQ135 or LDR — raw ADC reads.
// ============================================================

#include <Wire.h>
#include <Adafruit_SHT31.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>

// ── Pin definitions ─────────────────────────────────────────
#define MQ135_PIN       34   // ADC1 ch6  — analog air quality
#define LDR_PIN         32   // ADC1 ch4  — analog light intensity
#define NEOPIXEL_PIN     4   // NeoPixel data line
#define NEOPIXEL_COUNT   1   // number of pixels in your strip/ring

// ── I2C ─────────────────────────────────────────────────────
// SDA → GPIO 21 | SCL → GPIO 22  (ESP32 default I2C)
// SHT3x address : 0x44 (ADDR pin to GND)
// DS3231 address: 0x68

// ── Objects ─────────────────────────────────────────────────
Adafruit_SHT31   sht31;
RTC_DS3231       rtc;
Adafruit_NeoPixel pixel(NEOPIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// ── NeoPixel blink state ─────────────────────────────────────
enum PixelColor { RED, GREEN, BLUE };
PixelColor  currentColor    = RED;
uint32_t    lastPixelChange = 0;
const uint16_t PIXEL_INTERVAL = 600;   // ms per color

// ── Sensor read interval ─────────────────────────────────────
uint32_t    lastSensorRead  = 0;
const uint16_t SENSOR_INTERVAL = 2000; // ms between serial prints

// ── Days-of-week lookup ──────────────────────────────────────
const char* DAYS[] = {
  "Sunday", "Monday", "Tuesday", "Wednesday",
  "Thursday", "Friday", "Saturday"
};

// ── Helpers ──────────────────────────────────────────────────

// Map raw 12-bit ADC to a 0–100 percentage
float adcToPercent(int raw) {
  return (raw / 4095.0f) * 100.0f;
}

// MQ135: raw ADC → approximate ppm (very rough, no load-resistor calibration)
// For accurate ppm you need the sensor's RS/R0 curve and a known clean-air R0.
// This just gives a proportional voltage reading until you calibrate.
float mq135ToPpm(int raw) {
  // Vout = raw * (3.3 / 4095)
  float voltage = raw * (3.3f / 4095.0f);
  // Placeholder linear estimate — replace with proper log curve after calibration
  return voltage * 200.0f;
}

void printSeparator() {
  Serial.println(F("─────────────────────────────────────────"));
}

// ── Setup ────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("╔═══════════════════════════════════════╗"));
  Serial.println(F("║       ESP32 Sensor Test — Boot        ║"));
  Serial.println(F("╚═══════════════════════════════════════╝"));

  // I2C
  Wire.begin(21, 22);

  // SHT3x
  Serial.print(F("[SHT3x]  Init... "));
  if (!sht31.begin(0x44)) {
    Serial.println(F("FAILED — check wiring / ADDR pin"));
  } else {
    Serial.println(F("OK"));
  }

  // DS3231
  Serial.print(F("[DS3231] Init... "));
  if (!rtc.begin()) {
    Serial.println(F("FAILED — check wiring"));
  } else {
    Serial.println(F("OK"));
    if (rtc.lostPower()) {
      Serial.println(F("[DS3231] Power lost — setting time to compile time"));
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  }

  // ADC pins (input by default, but explicit is cleaner)
  pinMode(MQ135_PIN, INPUT);
  pinMode(LDR_PIN,   INPUT);

  // NeoPixel
  pixel.begin();
  pixel.setBrightness(80);   // 0–255
  pixel.clear();
  pixel.show();
  Serial.println(F("[NeoPixel] Init OK"));

  printSeparator();
  Serial.println(F("Starting sensor loop...\n"));
}

// ── Loop ─────────────────────────────────────────────────────
void loop() {
  uint32_t now = millis();

  // ── NeoPixel color cycling (non-blocking) ──
  if (now - lastPixelChange >= PIXEL_INTERVAL) {
    lastPixelChange = now;

    switch (currentColor) {
      case RED:
        pixel.setPixelColor(0, pixel.Color(255, 0, 0));
        currentColor = GREEN;
        break;
      case GREEN:
        pixel.setPixelColor(0, pixel.Color(0, 255, 0));
        currentColor = BLUE;
        break;
      case BLUE:
        pixel.setPixelColor(0, pixel.Color(0, 0, 255));
        currentColor = RED;
        break;
    }
    pixel.show();
  }

  // ── Sensor reads & serial print ──
  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = now;

    // ── Timestamp from DS3231 ──
    DateTime dt = rtc.now();
    Serial.print(F("⏰  "));
    Serial.print(DAYS[dt.dayOfTheWeek()]);
    Serial.print(F("  "));
    // Zero-pad HH:MM:SS
    if (dt.hour()   < 10) Serial.print('0'); Serial.print(dt.hour());   Serial.print(':');
    if (dt.minute() < 10) Serial.print('0'); Serial.print(dt.minute()); Serial.print(':');
    if (dt.second() < 10) Serial.print('0'); Serial.print(dt.second());
    Serial.print(F("  "));
    Serial.print(dt.day()); Serial.print('/');
    Serial.print(dt.month()); Serial.print('/');
    Serial.println(dt.year());

    // ── SHT3x ──
    float temp = sht31.readTemperature();
    float hum  = sht31.readHumidity();

    Serial.print(F("🌡  Temp     : "));
    if (!isnan(temp)) {
      Serial.print(temp, 1); Serial.println(F(" °C"));
    } else {
      Serial.println(F("Read error"));
    }

    Serial.print(F("💧  Humidity : "));
    if (!isnan(hum)) {
      Serial.print(hum, 1); Serial.println(F(" %RH"));
    } else {
      Serial.println(F("Read error"));
    }

    // ── MQ135 ──
    int mq135Raw = analogRead(MQ135_PIN);
    float mq135ppm = mq135ToPpm(mq135Raw);
    Serial.print(F("🌫  MQ135    : "));
    Serial.print(mq135Raw);
    Serial.print(F(" raw  (~"));
    Serial.print(mq135ppm, 0);
    Serial.println(F(" ppm est.)"));

    // ── LDR ──
    int ldrRaw = analogRead(LDR_PIN);
    float ldrPct = adcToPercent(ldrRaw);
    Serial.print(F("☀  LDR      : "));
    Serial.print(ldrRaw);
    Serial.print(F(" raw  ("));
    Serial.print(ldrPct, 1);
    Serial.println(F("% intensity)"));

    // ── DS3231 temperature (onboard sensor) ──
    float rtcTemp = rtc.getTemperature();
    Serial.print(F("🔧  RTC temp : "));
    Serial.print(rtcTemp, 2);
    Serial.println(F(" °C  (DS3231 onboard)"));

    printSeparator();
  }
}
