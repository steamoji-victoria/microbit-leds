/*
  Rainbow test for WS2811 12 V pixel strings - Arduino Uno (R3/R4) or ESP32.

  Library: Arduino IDE -> Tools -> Manage Libraries -> install "Adafruit NeoPixel".

  Wiring (board powered by USB - NEVER connect 12 V to the board):
    Uno  : pin 6  -> 330 ohm -> string DATA   (5 V logic - no level shifter needed)
    ESP32: GPIO16 -> 330 ohm -> string DATA   (3.3 V logic - short wire; level shifter for final build)
    Board GND -> string GND (shared with the 12 V supply's GND)

  If pixel 1 shows GREEN instead of RED, change NEO_RGB to NEO_GRB below.
*/

#include <Adafruit_NeoPixel.h>

#if defined(ESP32)
  #define DATA_PIN 16
#else
  #define DATA_PIN 6
#endif

#define NUM_PIXELS 50      // one string; 150 once all three are chained
#define BRIGHTNESS 50      // 0-255; keep low for bench tests

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);

void setup() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);

  // Colour check: pixels 1-3 should be red, green, blue.
  strip.clear();
  strip.setPixelColor(0, strip.Color(255, 0, 0));
  strip.setPixelColor(1, strip.Color(0, 255, 0));
  strip.setPixelColor(2, strip.Color(0, 0, 255));
  strip.show();
  delay(3000);
}

void loop() {
  // Moving rainbow across the whole string.
  static uint16_t offset = 0;
  for (int i = 0; i < NUM_PIXELS; i++) {
    uint16_t hue = offset + (uint32_t)i * 65536L / NUM_PIXELS;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue)));
  }
  strip.show();
  offset += 256;
  delay(20);
}
