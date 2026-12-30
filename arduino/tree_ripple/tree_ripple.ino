/*
  Candy-cane ripples for WS2811 pixel strings - Arduino Uno (R3/R4) or ESP32.

  The strip rests on white. Every WAVE_EVERY_MS a new soft wave sets off
  from the start of the strip, so several can be travelling at once:
    white -> fades to RED -> back to white -> fades to GREEN -> back to white

  Library: Adafruit NeoPixel (Tools -> Manage Libraries).
  Wiring is the same as the rainbow test:
    Uno pin 6 / ESP32 GPIO16 -> 330 ohm -> string DATA, board GND -> string GND.
*/

#include <Adafruit_NeoPixel.h>

#if defined(ESP32)
  #define DATA_PIN 16
#else
  #define DATA_PIN 6
#endif

// ---------- Settings to play with ----------
#define NUM_PIXELS     50     // 150 once all three strings are chained
#define BRIGHTNESS     60     // 0-255. White uses the most power, so keep this moderate
#define WAVE_LENGTH    24     // pixels from the start of the red fade to the end of the green fade
#define STEP_MS        40     // ms for a wave to move one pixel. Smaller = faster
#define WAVE_EVERY_MS  3000   // a new wave starts this often (the "X seconds")
#define MAX_WAVES      10     // most waves on the strip at once
// -------------------------------------------

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);

// Colour "keyframes" across one wave, from its front edge (0.0) to its tail (1.0).
struct Key { float pos; uint8_t r, g, b; };
const Key KEYS[] = {
  {0.00, 255, 255, 255},   // white
  {0.25, 255,   0,   0},   // red
  {0.50, 255, 255, 255},   // white
  {0.75,   0, 255,   0},   // green
  {1.00, 255, 255, 255},   // white
};
const int NUM_KEYS = sizeof(KEYS) / sizeof(KEYS[0]);

// Start time of each wave currently on the strip (0 = slot unused).
unsigned long waveStart[MAX_WAVES];
unsigned long lastLaunch = 0;

// Smooth S-curve so the fades ease in and out instead of changing linearly.
float ease(float t) { return t * t * (3.0f - 2.0f * t); }

// Colour at a point t (0..1) inside a wave.
uint32_t waveColour(float t) {
  for (int k = 0; k < NUM_KEYS - 1; k++) {
    if (t <= KEYS[k + 1].pos) {
      float span = KEYS[k + 1].pos - KEYS[k].pos;
      float f = ease((t - KEYS[k].pos) / span);
      uint8_t r = KEYS[k].r + (KEYS[k + 1].r - KEYS[k].r) * f;
      uint8_t g = KEYS[k].g + (KEYS[k + 1].g - KEYS[k].g) * f;
      uint8_t b = KEYS[k].b + (KEYS[k + 1].b - KEYS[k].b) * f;
      return strip.Color(r, g, b);
    }
  }
  return strip.Color(255, 255, 255);
}

void launchWave(unsigned long now) {
  for (int w = 0; w < MAX_WAVES; w++) {
    if (waveStart[w] == 0) { waveStart[w] = now; return; }
  }
  // All slots busy: the newest wave is skipped rather than breaking older ones.
}

void setup() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  for (int w = 0; w < MAX_WAVES; w++) waveStart[w] = 0;
  strip.fill(strip.Color(255, 255, 255));
  strip.show();
  lastLaunch = millis();
  launchWave(lastLaunch);          // first wave straight away
}

void loop() {
  unsigned long now = millis();
  if (now == 0) now = 1;           // 0 means "unused slot"

  // Start a new wave every WAVE_EVERY_MS.
  if (now - lastLaunch >= WAVE_EVERY_MS) {
    lastLaunch += WAVE_EVERY_MS;
    launchWave(now);
  }

  // Background: plain white.
  for (int i = 0; i < NUM_PIXELS; i++) {
    strip.setPixelColor(i, strip.Color(255, 255, 255));
  }

  // Draw each active wave (older first, so a newer wave wins if they overlap).
  for (int w = 0; w < MAX_WAVES; w++) {
    if (waveStart[w] == 0) continue;
    float head = (float)(now - waveStart[w]) / STEP_MS;   // front edge position, in pixels

    if (head > NUM_PIXELS + WAVE_LENGTH) {                // fully off the end
      waveStart[w] = 0;
      continue;
    }

    for (int i = 0; i < NUM_PIXELS; i++) {
      float behind = head - i;                             // 0 = at the front edge
      if (behind >= 0 && behind <= WAVE_LENGTH) {
        strip.setPixelColor(i, waveColour(behind / WAVE_LENGTH));
      }
    }
  }

  strip.show();
  delay(10);                       // ~100 updates a second keeps motion smooth
}
