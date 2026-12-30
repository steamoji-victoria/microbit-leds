/*
  Chime sniffer: step 1 of training the Arduino to recognise your doorbell.

  Library: Tools -> Manage Libraries -> install "rc-switch" (by sui77).

  Wiring (433 MHz receiver, e.g. RXB6):
    VCC  -> 5V
    GND  -> GND
    DATA -> Uno pin 2  (ESP32: GPIO4)
    ANT  -> a 17.3 cm piece of straight wire (makes a big difference to range)

  Use:
    1. Upload, then open Tools -> Serial Monitor at 9600 baud.
    2. Press the doorbell button (or walk past the chime's motion sensor) a few times.
    3. Note the CODE, BITS and PROTOCOL that repeat. Copy them into tree_ripple_chime.ino.
*/

#include <RCSwitch.h>

#if defined(ESP32)
  #define RX_PIN 4
#else
  #define RX_PIN 2          // must be an interrupt pin on the Uno (2 or 3)
#endif

RCSwitch receiver = RCSwitch();

void setup() {
  Serial.begin(9600);
  receiver.enableReceive(digitalPinToInterrupt(RX_PIN));
  Serial.println("Listening on 433 MHz... press the doorbell.");
}

void loop() {
  if (receiver.available()) {
    unsigned long code = receiver.getReceivedValue();
    if (code == 0) {
      Serial.println("Got a signal but couldn't decode it (unknown encoding).");
    } else {
      Serial.print("CODE: ");      Serial.print(code);
      Serial.print("   BITS: ");   Serial.print(receiver.getReceivedBitlength());
      Serial.print("   PROTOCOL: "); Serial.print(receiver.getReceivedProtocol());
      Serial.print("   PULSE: ");  Serial.print(receiver.getReceivedDelay());
      Serial.println(" us");
    }
    receiver.resetAvailable();
  }
}
