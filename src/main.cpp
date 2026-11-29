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

// ---------- Light thresholds (self-calibrating) ----------
// Readings go from 0 (dark) to 4095 (bright), but they depend on the room.
// My measurements (2026-11-29): about 1500 outside on a cloudy midday,
// 1-50 with my hand over the sensor.
// So instead of fixed numbers, the board learns the room when it powers on:
//   BRIGHT = average reading over the first 3 seconds (leave it uncovered!)
//   DARK   = 15% of BRIGHT
// If the room gets brighter later, BRIGHT goes up to match.
const unsigned long CALIBRATE_MS = 3000;  // how long to learn the room light
const float DARK_FRACTION = 0.15;         // DARK = 15% of BRIGHT
const int MIN_BRIGHT = 300;               // in case it powers on in a dark room

int bright = MIN_BRIGHT;
int dark   = MIN_BRIGHT * DARK_FRACTION;

// ---------- Timing ----------
const unsigned long SEND_EVERY_MS = 200;  // send a reading to the page 5x per second
const unsigned long CHIRP_MS      = 80;   // how long one chirp lasts

float ledLevel = 0;                // smoothed LED brightness (0-255)
unsigned long lastSend = 0;
unsigned long chirpStart = 0;
bool chirping = false;

// Read the room for a few seconds and set BRIGHT and DARK from it.
void calibrate() {
  long total = 0;
  int count = 0;
  unsigned long start = millis();
  while (millis() - start < CALIBRATE_MS) {
    total += analogRead(LDR_PIN);
    count++;
    delay(20);
  }
  bright = max((int)(total / count), MIN_BRIGHT);
  dark = bright * DARK_FRACTION;
  Serial.print("calibrated bright=");
  Serial.print(bright);
  Serial.print(" dark=");
  Serial.println(dark);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  calibrate();
}

void loop() {
  unsigned long now = millis();
  int reading = analogRead(LDR_PIN);

  // If the room is brighter than what we learned, raise BRIGHT to match.
  if (reading > bright) {
    bright = reading;
    dark = bright * DARK_FRACTION;
  }

  // light: 0 = night (at or below DARK), 100 = full room light (BRIGHT)
  int light = map(reading, dark, bright, 0, 100);
  light = constrain(light, 0, 100);

  // 1. LED: darker room = brighter LED.
  int target = map(light, 0, 100, 255, 0);
  ledLevel += (target - ledLevel) * 0.05;  // ease toward target so it fades smoothly
  analogWrite(LED_PIN, (int)ledLevel);

  // 2. Send to the page: "reading,light" e.g. "1480,97"
  if (now - lastSend >= SEND_EVERY_MS) {
    lastSend = now;
    Serial.print(reading);
    Serial.print(",");
    Serial.println(light);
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
