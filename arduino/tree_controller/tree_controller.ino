/*
  Tree light controller with the salvaged dial panel - Arduino Uno R3.

  Panel plugged in as mapped:
    GND -> GND      B -> 13      A -> 12      Dial Enter -> 11
    PWR -> 10       GND -> 8     (GREEN on 9 and YELLOW on 7 are not used)
  Lights: pin 6 -> 330 ohm -> string DATA, Uno GND -> string GND.

  Controls:
    PWR button   : lights on / off
    Press dial   : next mode  (ripple -> solid colour -> rainbow)
    Turn dial    : ripple + solid -> change colour; rainbow -> change speed

  Library: "Adafruit NeoPixel".
*/

#include <Adafruit_NeoPixel.h>

// ---------- Dial options ----------
#define STEPS_PER_CLICK   4     // try 2 if one click does nothing
#define REVERSE_DIAL      0     // 1 if turning clockwise goes the wrong way

// ---------- Pins ----------
#define DATA_PIN    6
#define ENC_B       13
#define ENC_A       12
#define ENC_SW      11
#define PWR_BTN     10
#define PANEL_GND   8     // the panel's second ground wire: held LOW

// ---------- Light settings ----------
#define NUM_PIXELS     50      // 150 once all three strings are chained
#define BRIGHTNESS     60
#define WAVE_LENGTH    24
#define STEP_MS        40
#define WAVE_EVERY_MS  3000
#define MAX_WAVES      10
#define FRAME_MS       20
#define HUE_STEP       1365    // colour change per click (48 clicks = full colour wheel)

Adafruit_NeoPixel strip(NUM_PIXELS, DATA_PIN, NEO_RGB + NEO_KHZ800);
const uint32_t WHITE = 0xFFFFFF;

enum Mode { RIPPLE, SOLID, RAINBOW, NUM_MODES };
const char *MODE_NAMES[] = { "Ripple", "Solid colour", "Rainbow" };

bool lightsOn = true;
uint8_t mode = RIPPLE;
uint16_t hue = 0;                // 0 = red/green ripple, red solid
int rainbowSpeed = 256;
uint16_t rainbowOffset = 0;

unsigned long waveStart[MAX_WAVES];
unsigned long lastLaunch = 0;

// Defined before any function: the Arduino IDE adds function declarations
// above the first function, and they need this type to already exist.
struct Button { uint8_t pin; bool stable; bool lastRead; unsigned long changed; };
Button pwrBtn = {PWR_BTN, HIGH, HIGH, 0};
Button dialBtn = {ENC_SW, HIGH, HIGH, 0};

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
// Pins 12 and 13 share a pin-change interrupt, so no dial steps are missed while drawing.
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
bool justPressed(Button &b) {
  bool r = digitalRead(b.pin);
  if (r != b.lastRead) { b.lastRead = r; b.changed = millis(); }
  if (millis() - b.changed > 30 && r != b.stable) {
    b.stable = r;
    return r == LOW;
  }
  return false;
}

// ---------- Colours ----------
float ease(float t) { return t * t * (3.0f - 2.0f * t); }

uint32_t blend(uint32_t a, uint32_t b, float f) {
  uint8_t r = ((a >> 16) & 0xFF) + (((int)((b >> 16) & 0xFF) - (int)((a >> 16) & 0xFF)) * f);
  uint8_t g = ((a >> 8) & 0xFF)  + (((int)((b >> 8) & 0xFF)  - (int)((a >> 8) & 0xFF)) * f);
  uint8_t bl = (a & 0xFF)        + (((int)(b & 0xFF)         - (int)(a & 0xFF)) * f);
  return strip.Color(r, g, bl);
}

// t = 0..1 across one wave: white -> colour A -> white -> colour B -> white
uint32_t waveColour(float t, uint32_t cA, uint32_t cB) {
  const uint32_t from[4] = {WHITE, cA, WHITE, cB};
  const uint32_t to[4]   = {cA, WHITE, cB, WHITE};
  int seg = min(3, (int)(t * 4));
  return blend(from[seg], to[seg], ease(t * 4 - seg));
}

uint32_t hueColour(uint16_t h) { return strip.gamma32(strip.ColorHSV(h)); }

void launchWave(unsigned long now) {
  for (int w = 0; w < MAX_WAVES; w++) {
    if (waveStart[w] == 0) { waveStart[w] = now; return; }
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
  PCICR  |= _BV(PCIE0);                    // pin-change interrupts for pins 8-13
  PCMSK0 |= _BV(PCINT4) | _BV(PCINT5);     // pin 12 (PB4) and pin 13 (PB5)
#endif

  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  for (int w = 0; w < MAX_WAVES; w++) waveStart[w] = 0;
  lastLaunch = millis();
  launchWave(lastLaunch | 1);
  Serial.println("Ready. Mode: Ripple");
}

// ---------- Loop ----------
void loop() {
  unsigned long now = millis() | 1;   // never 0 (0 marks an unused wave slot)

#if !defined(__AVR_ATmega328P__)
  encUpdate();                        // other boards: poll the dial
#endif

  // Controls
  if (justPressed(pwrBtn)) {
    lightsOn = !lightsOn;
    Serial.println(lightsOn ? "Lights on" : "Lights off");
  }
  if (lightsOn && justPressed(dialBtn)) {
    mode = (mode + 1) % NUM_MODES;
    Serial.print("Mode: "); Serial.println(MODE_NAMES[mode]);
  }
  int clicks = readClicks();
  if (clicks && lightsOn) {
    if (mode == RAINBOW) {
      rainbowSpeed = constrain(rainbowSpeed + clicks * 64, 0, 2048);
      Serial.print("Rainbow speed: "); Serial.println(rainbowSpeed);
    } else {
      hue += clicks * HUE_STEP;
      Serial.print("Hue: "); Serial.println(hue);
    }
  }

  // A new wave every WAVE_EVERY_MS (used in ripple mode)
  if (now - lastLaunch >= WAVE_EVERY_MS) {
    lastLaunch = now;
    launchWave(now);
  }

  // Draw
  if (!lightsOn) {
    strip.clear();
  } else if (mode == SOLID) {
    strip.fill(hueColour(hue));
  } else if (mode == RAINBOW) {
    rainbowOffset += rainbowSpeed;
    for (int i = 0; i < NUM_PIXELS; i++) {
      strip.setPixelColor(i, hueColour(rainbowOffset + (uint32_t)i * 65536L / NUM_PIXELS));
    }
  } else {   // RIPPLE
    uint32_t cA = hueColour(hue), cB = hueColour(hue + 21845);   // 21845 = a third of the wheel
    strip.fill(WHITE);
    for (int w = 0; w < MAX_WAVES; w++) {
      if (waveStart[w] == 0) continue;
      float head = (float)(now - waveStart[w]) / STEP_MS;
      if (head > NUM_PIXELS + WAVE_LENGTH) { waveStart[w] = 0; continue; }
      for (int i = 0; i < NUM_PIXELS; i++) {
        float behind = head - i;
        if (behind >= 0 && behind <= WAVE_LENGTH) {
          strip.setPixelColor(i, waveColour(behind / WAVE_LENGTH, cA, cB));
        }
      }
    }
  }

  strip.show();
  delay(FRAME_MS);
}
