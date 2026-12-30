/*
  Ring calibration for the tree - Arduino Uno R3 + dial panel.

  Finds where each ring of lights around the tree starts, without counting.

  Wiring: same as tree_controller.ino
    Panel: GND -> GND, B -> 13, A -> 12, Dial Enter -> 11, PWR -> 10, GND -> 8
    Lights: pin 6 -> 330 ohm -> DATA, Uno GND -> lights GND

  How to use (Serial Monitor open at 9600 baud):
    1. Ring 1 starts at LED 0 automatically.
    2. Turn the dial: a white "cursor" LED moves along the string.
       LEDs of the ring you're on fill in behind it in that ring's colour.
    3. Stop on the FIRST LED of the next ring and press the dial.
       -> registered as the start of the next ring.
    4. Repeat up the tree (8 presses for 9 rings).
    5. Hold PWR for 1 second -> finish: saves to EEPROM, prints the result,
       then lights each ring in turn so you can check it.
       Press the dial to go back to editing.

    Short press PWR = undo the last ring.

  The result is saved in the Uno's EEPROM (it survives power-off and
  re-uploading other sketches), and printed as a line you can paste:
      const uint8_t RING_START[] = {0, 17, 33, ...};

  Library: "Adafruit NeoPixel".
*/

#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

// ---------- Options ----------
#define NUM_PIXELS        150
#define BRIGHTNESS        60
#define STEPS_PER_CLICK   4     // same as tree_controller.ino
#define REVERSE_DIAL      0
#define MAX_RINGS         20
#define LONG_PRESS_MS     1000

// ---------- Pins ----------
#define DATA_PIN    6
#define ENC_B       13
#define ENC_A       12
#define ENC_SW      11
#define PWR_BTN     10
#define PANEL_GND   8

// ---------- EEPROM layout ----------
#define EE_MAGIC_ADDR  0      // 1 byte: 0xA7 when valid
#define EE_COUNT_ADDR  1      // 1 byte: number of rings
#define EE_START_ADDR  2      // MAX_RINGS bytes: first LED of each ring
#define EE_MAGIC       0xA7

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);

uint8_t ringStart[MAX_RINGS];
uint8_t ringCount = 1;        // ring 1 always starts at LED 0
int cursor = 0;
bool reviewing = false;       // true after finishing: showing rings one by one
uint8_t reviewRing = 0;
unsigned long reviewStep = 0;

// ---------- Dial (quadrature encoder) ----------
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
unsigned long btnDownAt[NUM_BUTTONS]  = {0, 0};
bool btnLongDone[NUM_BUTTONS]     = {false, false};

// Returns 0 = nothing, 1 = short press (on release), 2 = long press (while held)
uint8_t buttonEvent(uint8_t i) {
  bool r = digitalRead(btnPin[i]);
  unsigned long now = millis();
  if (r != btnLastRead[i]) { btnLastRead[i] = r; btnChanged[i] = now; }
  if (now - btnChanged[i] > 30 && r != btnStable[i]) {
    btnStable[i] = r;
    if (r == LOW) {                       // pressed
      btnDownAt[i] = now;
      btnLongDone[i] = false;
    } else if (!btnLongDone[i]) {         // released before the long press fired
      return 1;
    }
  }
  if (btnStable[i] == LOW && !btnLongDone[i] && now - btnDownAt[i] >= LONG_PRESS_MS) {
    btnLongDone[i] = true;
    return 2;
  }
  return 0;
}

// ---------- Helpers ----------
uint32_t ringColour(uint8_t ring, uint8_t level) {
  // Distinct hues for neighbouring rings (golden-angle steps around the wheel)
  uint16_t hue = (uint16_t)(ring * 40503UL);
  return strip.gamma32(strip.ColorHSV(hue, 255, level));
}

int ringEnd(uint8_t r) {            // last LED of ring r
  return (r + 1 < ringCount) ? ringStart[r + 1] - 1 : NUM_PIXELS - 1;
}

void printRings() {
  Serial.println();
  Serial.print(ringCount); Serial.println(" rings:");
  for (uint8_t r = 0; r < ringCount; r++) {
    Serial.print("  Ring "); Serial.print(r + 1);
    Serial.print(": LEDs "); Serial.print(ringStart[r]);
    Serial.print("-"); Serial.print(ringEnd(r));
    Serial.print("  ("); Serial.print(ringEnd(r) - ringStart[r] + 1); Serial.println(" LEDs)");
  }
  Serial.print("const uint8_t RING_START[] = {");
  for (uint8_t r = 0; r < ringCount; r++) {
    if (r) Serial.print(", ");
    Serial.print(ringStart[r]);
  }
  Serial.println("};");
  Serial.print("const uint8_t NUM_RINGS = "); Serial.print(ringCount); Serial.println(";");
  Serial.println();
}

void saveRings() {
  EEPROM.update(EE_MAGIC_ADDR, EE_MAGIC);
  EEPROM.update(EE_COUNT_ADDR, ringCount);
  for (uint8_t r = 0; r < ringCount; r++) EEPROM.update(EE_START_ADDR + r, ringStart[r]);
  Serial.println("Saved to EEPROM.");
}

void printSaved() {
  if (EEPROM.read(EE_MAGIC_ADDR) != EE_MAGIC) {
    Serial.println("(Nothing saved yet.)");
    return;
  }
  uint8_t n = EEPROM.read(EE_COUNT_ADDR);
  Serial.print("Previously saved: {");
  for (uint8_t r = 0; r < n && r < MAX_RINGS; r++) {
    if (r) Serial.print(", ");
    Serial.print(EEPROM.read(EE_START_ADDR + r));
  }
  Serial.println("}");
}

void flashCursor() {
  for (uint8_t k = 0; k < 3; k++) {
    strip.setPixelColor(cursor, 0); strip.show(); delay(80);
    strip.setPixelColor(cursor, 0xFFFFFF); strip.show(); delay(80);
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
  ringStart[0] = 0;

  Serial.println();
  Serial.println("=== Ring calibration ===");
  printSaved();
  Serial.println("Turn the dial to the FIRST LED of ring 2, then press the dial.");
  Serial.println("PWR short = undo last ring, PWR hold 1 s = finish + save.");
}

// ---------- Loop ----------
void loop() {
#if !defined(__AVR_ATmega328P__)
  encUpdate();
#endif
  uint8_t pwr = buttonEvent(BTN_PWR);
  uint8_t dial = buttonEvent(BTN_DIAL);
  int clicks = readClicks();

  if (reviewing) {
    // Light one ring at a time, bottom to top, so you can check the split
    if (dial == 1) {
      reviewing = false;
      Serial.println("Back to editing.");
    } else if (millis() - reviewStep > 1200) {
      reviewStep = millis();
      strip.clear();
      for (int i = ringStart[reviewRing]; i <= ringEnd(reviewRing); i++)
        strip.setPixelColor(i, ringColour(reviewRing, 255));
      strip.show();
      Serial.print("Showing ring "); Serial.println(reviewRing + 1);
      reviewRing = (reviewRing + 1) % ringCount;
    }
    delay(10);
    return;
  }

  // Move the cursor (not back past the start of the current ring)
  if (clicks) {
    int lo = ringStart[ringCount - 1];
    cursor = constrain(cursor + clicks, lo, NUM_PIXELS - 1);
    Serial.print("LED "); Serial.println(cursor);
  }

  // Dial press: this LED starts a new ring
  if (dial == 1) {
    if (cursor <= ringStart[ringCount - 1]) {
      Serial.println("Move the dial forward first - a ring needs at least 1 LED.");
    } else if (ringCount >= MAX_RINGS) {
      Serial.println("Too many rings.");
    } else {
      ringStart[ringCount] = cursor;
      Serial.print(">> Ring "); Serial.print(ringCount + 1);
      Serial.print(" starts at LED "); Serial.print(cursor);
      Serial.print("   (ring "); Serial.print(ringCount);
      Serial.print(" = "); Serial.print(cursor - ringStart[ringCount - 1]);
      Serial.println(" LEDs)");
      ringCount++;
      flashCursor();
    }
  }

  // PWR short: undo the last ring
  if (pwr == 1) {
    if (ringCount > 1) {
      ringCount--;
      cursor = ringStart[ringCount];
      Serial.print("Undo: ring "); Serial.print(ringCount + 1);
      Serial.print(" removed. Back at LED "); Serial.println(cursor);
    } else {
      Serial.println("Nothing to undo.");
    }
  }

  // PWR long: finish, save, review
  if (pwr == 2) {
    printRings();
    saveRings();
    Serial.println("Showing each ring in turn. Press the dial to go back to editing.");
    reviewing = true;
    reviewRing = 0;
    reviewStep = 0;
    return;
  }

  // Draw: finished rings dim in their colours, current ring brighter up to the cursor,
  // cursor white, everything past the cursor off.
  strip.clear();
  for (uint8_t r = 0; r + 1 < ringCount; r++)
    for (int i = ringStart[r]; i < ringStart[r + 1]; i++)
      strip.setPixelColor(i, ringColour(r, 70));
  for (int i = ringStart[ringCount - 1]; i < cursor; i++)
    strip.setPixelColor(i, ringColour(ringCount - 1, 200));
  strip.setPixelColor(cursor, (millis() / 250) % 2 ? 0xFFFFFF : 0x404040);
  strip.show();
  delay(15);
}
