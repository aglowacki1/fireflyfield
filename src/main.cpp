#include <Arduino.h>

// ---------- Wiring ----------
// LDR:    3.3V -> LDR -> GPIO 34 -> 10k -> GND
// LED:    GPIO 25 -> 220 ohm -> LED long leg, LED short leg -> GND
// Buzzer module: S -> GPIO 32, + -> 3.3V, - -> GND
// (GPIO 26/27 are wired to the camera on the Freenove WROVER board,
//  and the GPIO 26 breadboard hole was damaged)
const int LDR_PIN    = 34;
const int LED_PIN    = 25;
const int BUZZER_PIN = 32;

// ---------- Light thresholds ----------
// Readings go from 0 (dark) to 4095 (bright).
// Replace these with your own numbers after testing:
//   DARK   = reading with the sensor fully covered
//   BRIGHT = reading in full room light
const int DARK   = 500;
const int BRIGHT = 3650;

// ---------- Timing ----------
const unsigned long SEND_EVERY_MS = 200;  // send a reading to the page 5x per second
const unsigned long CHIRP_MS      = 80;   // how long one chirp lasts

float ledLevel = 0;                // smoothed LED brightness (0-255)
unsigned long lastSend = 0;
unsigned long chirpStart = 0;
bool chirping = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  unsigned long now = millis();
  int reading = analogRead(LDR_PIN);

  // 1. LED: darker room = brighter LED.
  int target = map(reading, DARK, BRIGHT, 255, 0);
  target = constrain(target, 0, 255);
  ledLevel += (target - ledLevel) * 0.05;  // ease toward target so it fades smoothly
  analogWrite(LED_PIN, (int)ledLevel);

  // 2. Send the light reading to the page.
  if (now - lastSend >= SEND_EVERY_MS) {
    lastSend = now;
    Serial.println(reading);
  }

  // 3. Listen for the page: "C" means chirp.
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'C' || c == 'c') {
      digitalWrite(BUZZER_PIN, HIGH);
      chirpStart = now;
      chirping = true;
    }
  }

  // Turn the buzzer off once the chirp is done.
  if (chirping && now - chirpStart >= CHIRP_MS) {
    digitalWrite(BUZZER_PIN, LOW);
    chirping = false;
  }

  delay(10);
}
