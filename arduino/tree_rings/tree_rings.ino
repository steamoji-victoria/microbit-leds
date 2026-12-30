/*
  Ring effects for the tree - Arduino Uno R3 + dial panel.

  Uses the ring layout saved by ring_calibrate.ino (read from EEPROM).
  If nothing is saved, it splits the string into 9 equal rings and says so.

  Wiring: same as tree_controller.ino
    Panel: GND -> GND, B -> 13, A -> 12, Dial Enter -> 11, PWR -> 10, GND -> 8
    Lights: pin 6 -> 330 ohm -> DATA, Uno GND -> lights GND

  Modes (press the dial to switch):
    1. Ripple up   - white / red / white / green bands climb the tree one ring per step
    2. Ring fill   - all white, then rings fade to alternating red / green one by one
                     from the bottom up; holds, fades back to white, repeats with the
                     colours swapped
  Turn the dial : speed (clockwise = faster). Printed in the Serial Monitor (9600 baud).
  PWR button    : lights on / off

  Library: "Adafruit NeoPixel".
*/

#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

// ---------- Options ----------
#define NUM_PIXELS        150
#define BRIGHTNESS        60
#define STEPS_PER_CLICK   4
#define REVERSE_DIAL      0
#define DEFAULT_STEP_MS   1000    // time per ring step (1 second)
#define MIN_STEP_MS       100
#define MAX_STEP_MS       5000
#define FADE_PART         0.6     // ripple: share of each step spent fading (0..1)
#define HOLD_STEPS        3       // ring fill: steps to hold when fully coloured
#define FRAME_MS          15

// ---------- Pins ----------
#define DATA_PIN    6
#define ENC_B       13
#define ENC_A       12
#define ENC_SW      11
#define PWR_BTN     10
#define PANEL_GND   8

// ---------- EEPROM layout (same as ring_calibrate.ino) ----------
#define EE_MAGIC_ADDR  0
#define EE_COUNT_ADDR  1
#define EE_START_ADDR  2
#define EE_MAGIC       0xA7
#define MAX_RINGS      20
#define FALLBACK_RINGS 9

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);
uint32_t WHITE, RED, GREEN;

uint8_t ringStart[MAX_RINGS];
uint8_t numRings = 0;

enum { MODE_RIPPLE, MODE_FILL, NUM_MODES };
const char *MODE_NAMES[] = { "Ripple up (white/red/white/green)", "Ring fill (red/green)" };
uint8_t mode = MODE_RIPPLE;
bool lightsOn = true;
float stepMs = DEFAULT_STEP_MS;
float phase = 0;                 // in ring steps; whole number = one step done
unsigned long lastFrame = 0;

// ---------- Dial ----------
volatile int16_t encCount = 0;
volatile uint8_t encState = 0;
const int8_t QUAD[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void encUpdate() {
  uint8_t s = (digitalRead(ENC_B) << 1) | digitalRead(ENC_A);
  encState = ((encState << 2) | s) & 0x0F;
  encCount += QUAD[encState];
}

#if defined(__AVR_ATmega328P__)
ISR(PCINT0_vect) { encUpdate(); }
#endif

int readClicks() {
  noInterrupts();
  int clicks = encCount / STEPS_PER_CLICK;
  encCount -= clicks * STEPS_PER_CLICK;
  interrupts();
  return REVERSE_DIAL ? -clicks : clicks;
}

// ---------- Buttons ----------
enum { BTN_PWR, BTN_DIAL, NUM_BUTTONS };
const uint8_t btnPin[NUM_BUTTONS] = {PWR_BTN, ENC_SW};
bool btnStable[NUM_BUTTONS]       = {HIGH, HIGH};
bool btnLastRead[NUM_BUTTONS]     = {HIGH, HIGH};
unsigned long btnChanged[NUM_BUTTONS] = {0, 0};

bool justPressed(uint8_t i) {
  bool r = digitalRead(btnPin[i]);
  if (r != btnLastRead[i]) { btnLastRead[i] = r; btnChanged[i] = millis(); }
  if (millis() - btnChanged[i] > 30 && r != btnStable[i]) {
    btnStable[i] = r;
    return r == LOW;
  }
  return false;
}

// ---------- Helpers ----------
float ease(float t) { t = constrain(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

uint32_t blend(uint32_t a, uint32_t b, float f) {
  uint8_t r = ((a >> 16) & 0xFF) + (((int)((b >> 16) & 0xFF) - (int)((a >> 16) & 0xFF)) * f);
  uint8_t g = ((a >> 8) & 0xFF)  + (((int)((b >> 8) & 0xFF)  - (int)((a >> 8) & 0xFF)) * f);
  uint8_t bl = (a & 0xFF)        + (((int)(b & 0xFF)         - (int)(a & 0xFF)) * f);
  return strip.Color(r, g, bl);
}

int ringEnd(uint8_t r) {
  return (r + 1 < numRings) ? ringStart[r + 1] - 1 : NUM_PIXELS - 1;
}

void fillRing(uint8_t r, uint32_t c) {
  for (int i = ringStart[r]; i <= ringEnd(r); i++) strip.setPixelColor(i, c);
}

void loadRings() {
  if (EEPROM.read(EE_MAGIC_ADDR) == EE_MAGIC) {
    numRings = EEPROM.read(EE_COUNT_ADDR);
    if (numRings >= 1 && numRings <= MAX_RINGS) {
      for (uint8_t r = 0; r < numRings; r++) ringStart[r] = EEPROM.read(EE_START_ADDR + r);
      Serial.print("Loaded "); Serial.print(numRings); Serial.println(" rings from EEPROM.");
      return;
    }
  }
  numRings = FALLBACK_RINGS;
  for (uint8_t r = 0; r < numRings; r++) ringStart[r] = (uint16_t)r * NUM_PIXELS / numRings;
  Serial.println("No saved rings - using 9 equal rings. Run ring_calibrate.ino to set them.");
}

void printSpeed() {
  Serial.print("Speed: "); Serial.print(stepMs / 1000.0, 2);
  Serial.print(" s per ring  (#define DEFAULT_STEP_MS "); Serial.print((int)stepMs);
  Serial.println(" to make it the default)");
}

// ---------- Effects ----------
// Ripple: bands W, R, W, G climb one ring per step, fading between steps.
void drawRipple() {
  const uint32_t pat[4] = {WHITE, RED, WHITE, GREEN};
  long k = (long)phase;
  float frac = phase - k;
  float f = ease((frac - (1.0f - FADE_PART)) / FADE_PART);
  for (uint8_t r = 0; r < numRings; r++) {
    uint32_t now  = pat[(((k - r) % 4) + 4) % 4];
    uint32_t next = pat[(((k + 1 - r) % 4) + 4) % 4];
    fillRing(r, blend(now, next, f));
  }
}

// Ring fill: white -> rings fade to red/green from the bottom, hold, fade back, swap colours.
float fillCycleSteps() { return numRings + HOLD_STEPS + 1; }

void drawFill() {
  float cyc = fillCycleSteps();
  bool swapColours = ((long)(phase / cyc)) % 2;
  float t = phase - (long)(phase / cyc) * cyc;
  for (uint8_t r = 0; r < numRings; r++) {
    uint32_t target = ((r + swapColours) % 2) ? GREEN : RED;
    float f;
    if (t < numRings + HOLD_STEPS) f = ease(t - r);                    // filling / holding
    else                           f = 1.0f - ease(t - numRings - HOLD_STEPS);  // fading out
    fillRing(r, blend(WHITE, target, f));
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(9600);
  pinMode(PANEL_GND, OUTPUT);
  digitalWrite(PANEL_GND, LOW);
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);
  pinMode(PWR_BTN, INPUT_PULLUP);
#if defined(__AVR_ATmega328P__)
  PCICR  |= _BV(PCIE0);
  PCMSK0 |= _BV(PCINT4) | _BV(PCINT5);
#endif

  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  WHITE = strip.Color(255, 255, 255);
  RED   = strip.Color(255, 0, 0);
  GREEN = strip.Color(0, 255, 0);

  Serial.println();
  Serial.println("=== Tree rings ===");
  loadRings();
  Serial.print("Mode: "); Serial.println(MODE_NAMES[mode]);
  printSpeed();
  lastFrame = millis();
}

// ---------- Loop ----------
void loop() {
#if !defined(__AVR_ATmega328P__)
  encUpdate();
#endif
  unsigned long now = millis();
  float dt = now - lastFrame;
  lastFrame = now;

  if (justPressed(BTN_PWR)) {
    lightsOn = !lightsOn;
    Serial.println(lightsOn ? "Lights on" : "Lights off");
  }
  if (lightsOn && justPressed(BTN_DIAL)) {
    mode = (mode + 1) % NUM_MODES;
    phase = 0;
    Serial.print("Mode: "); Serial.println(MODE_NAMES[mode]);
  }
  int clicks = readClicks();
  if (clicks) {
    // Each click = about 10% faster (clockwise) or slower
    for (int c = 0; c < abs(clicks); c++) stepMs *= (clicks > 0) ? 0.9f : 1.0f / 0.9f;
    stepMs = constrain(stepMs, (float)MIN_STEP_MS, (float)MAX_STEP_MS);
    printSpeed();
  }

  phase += dt / stepMs;
  float wrap = (mode == MODE_RIPPLE) ? 4.0f : 2.0f * fillCycleSteps();
  while (phase >= wrap) phase -= wrap;

  if (!lightsOn)                strip.clear();
  else if (mode == MODE_RIPPLE) drawRipple();
  else                          drawFill();
  strip.show();
  delay(FRAME_MS);
}
