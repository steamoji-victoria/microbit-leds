/*
  Candy-cane ripples that react to the doorbell - Arduino Uno (R3/R4) or ESP32.

  Normal: a white strip with a red/white/green wave every WAVE_EVERY_MS.
  Doorbell: a gold sparkle plus a quick burst of waves, then back to normal.

  Libraries: "Adafruit NeoPixel" and "rc-switch" (by sui77).

  Wiring:
    Lights  : Uno pin 6 / ESP32 GPIO16 -> 330 ohm -> string DATA, GND -> string GND
    Receiver: VCC -> 5V, GND -> GND, DATA -> Uno pin 2 / ESP32 GPIO4, 17.3 cm wire antenna

  Step 1: run chime_sniffer.ino and put your doorbell's code(s) in CHIME_CODES below.
*/

#include <Adafruit_NeoPixel.h>
#include <RCSwitch.h>

#if defined(ESP32)
  #define DATA_PIN 16
  #define RX_PIN   4
#else
  #define DATA_PIN 6
  #define RX_PIN   2
#endif

// ---------- Your doorbell (from chime_sniffer) ----------
// Add every transmitter you want to react to: the button, a motion sensor, etc.
const unsigned long CHIME_CODES[] = { 1234567 };   // <-- replace with your code(s)
const int NUM_CHIME_CODES = sizeof(CHIME_CODES) / sizeof(CHIME_CODES[0]);

// ---------- Light settings ----------
#define NUM_PIXELS     50      // 150 once all three strings are chained
#define BRIGHTNESS     60
#define WAVE_LENGTH    24
#define STEP_MS        40
#define WAVE_EVERY_MS  3000
#define MAX_WAVES      10

// ---------- Doorbell reaction ----------
#define BURST_WAVES    4       // extra waves launched on a chime
#define BURST_GAP_MS   1000    // spacing between burst waves (keep > WAVE_LENGTH * STEP_MS)
#define SPARKLE_MS     4000    // how long the gold sparkle lasts
#define COOLDOWN_MS    5000    // ignore repeat signals for this long (doorbells repeat their code)
#define FRAME_MS       20      // redraw interval; 20 leaves time for the receiver to listen

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);
RCSwitch receiver = RCSwitch();

struct Key { float pos; uint8_t r, g, b; };
const Key KEYS[] = {
  {0.00, 255, 255, 255},
  {0.25, 255,   0,   0},
  {0.50, 255, 255, 255},
  {0.75,   0, 255,   0},
  {1.00, 255, 255, 255},
};
const int NUM_KEYS = sizeof(KEYS) / sizeof(KEYS[0]);

unsigned long waveStart[MAX_WAVES];
unsigned long lastLaunch = 0;
unsigned long lastChime = 0;
unsigned long sparkleUntil = 0;
unsigned long nextBurst = 0;
int burstLeft = 0;

float ease(float t) { return t * t * (3.0f - 2.0f * t); }

uint32_t waveColour(float t) {
  for (int k = 0; k < NUM_KEYS - 1; k++) {
    if (t <= KEYS[k + 1].pos) {
      float f = ease((t - KEYS[k].pos) / (KEYS[k + 1].pos - KEYS[k].pos));
      return strip.Color(KEYS[k].r + (KEYS[k + 1].r - KEYS[k].r) * f,
                         KEYS[k].g + (KEYS[k + 1].g - KEYS[k].g) * f,
                         KEYS[k].b + (KEYS[k + 1].b - KEYS[k].b) * f);
    }
  }
  return strip.Color(255, 255, 255);
}

void launchWave(unsigned long now) {
  for (int w = 0; w < MAX_WAVES; w++) {
    if (waveStart[w] == 0) { waveStart[w] = now; return; }
  }
}

bool isChimeCode(unsigned long code) {
  for (int i = 0; i < NUM_CHIME_CODES; i++) if (CHIME_CODES[i] == code) return true;
  return false;
}

void onChime(unsigned long now) {
  sparkleUntil = now + SPARKLE_MS;
  burstLeft = BURST_WAVES;
  nextBurst = now;
}

void setup() {
  Serial.begin(9600);
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  for (int w = 0; w < MAX_WAVES; w++) waveStart[w] = 0;
  receiver.enableReceive(digitalPinToInterrupt(RX_PIN));
  randomSeed(analogRead(A0));
  lastLaunch = millis();
  launchWave(lastLaunch | 1);
}

void loop() {
  unsigned long now = millis() | 1;   // never 0 (0 marks an unused wave slot)

  // --- Doorbell ---
  if (receiver.available()) {
    unsigned long code = receiver.getReceivedValue();
    receiver.resetAvailable();
    if (isChimeCode(code) && now - lastChime > COOLDOWN_MS) {
      lastChime = now;
      Serial.println("Doorbell!");
      onChime(now);
    }
  }

  // --- Wave scheduling: burst waves first, otherwise the regular rhythm ---
  if (burstLeft > 0 && now >= nextBurst) {
    launchWave(now);
    burstLeft--;
    nextBurst = now + BURST_GAP_MS;
    lastLaunch = now;                 // regular waves resume after the burst
  } else if (burstLeft == 0 && now - lastLaunch >= WAVE_EVERY_MS) {
    lastLaunch = now;
    launchWave(now);
  }

  // --- Draw: white background, then waves ---
  for (int i = 0; i < NUM_PIXELS; i++) strip.setPixelColor(i, strip.Color(255, 255, 255));

  for (int w = 0; w < MAX_WAVES; w++) {
    if (waveStart[w] == 0) continue;
    float head = (float)(now - waveStart[w]) / STEP_MS;
    if (head > NUM_PIXELS + WAVE_LENGTH) { waveStart[w] = 0; continue; }
    for (int i = 0; i < NUM_PIXELS; i++) {
      float behind = head - i;
      if (behind >= 0 && behind <= WAVE_LENGTH) {
        strip.setPixelColor(i, waveColour(behind / WAVE_LENGTH));
      }
    }
  }

  // --- Gold sparkle on top while the chime effect is active ---
  if ((long)(sparkleUntil - now) > 0) {
    int sparks = NUM_PIXELS / 6;
    for (int s = 0; s < sparks; s++) {
      strip.setPixelColor(random(NUM_PIXELS), strip.Color(255, 170, 20));
    }
  }

  strip.show();
  delay(FRAME_MS);
}
