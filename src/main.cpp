#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

// ---------- Wiring ----------
// LDR:    3.3V -> LDR -> GPIO 34 -> 10k -> GND
// RGB LED (common cathode, longest leg -> GND), red + green = firefly yellow:
//   GPIO 25 -> 220 ohm -> red leg
//   GPIO 33 -> 220 ohm -> green leg
//   GPIO 13 -> resistor -> blue leg
// Buzzer module: S -> GPIO 32, + -> 3.3V, - -> GND
// (GPIO 26/27 are wired to the camera on the Freenove WROVER board,
//  and the GPIO 26 breadboard hole was damaged)
const int LDR_PIN    = 34;
const int RED_PIN    = 25;
const int GREEN_PIN  = 33;
const int BLUE_PIN   = 13;   // blue leg: red + green + blue = white (brightest)
const int BUZZER_PIN = 32;

// ---------- Firefly colour ----------
// How much of each colour to mix in (0.0 = off, 1.0 = full).
// Too orange? Lower RED_AMOUNT. Too green? Lower GREEN_AMOUNT.
const float RED_AMOUNT   = 1.0;
const float GREEN_AMOUNT = 0.8;   // lots of green for brightness through the frost (100% looked too green)
const float BLUE_AMOUNT  = 1.0;

// The LED reaches full brightness once the light level drops to this (0-100),
// so it glows fully in a room that's dim but not pitch black.
const int FULL_GLOW_BELOW = 50;

// ---------- WiFi ----------
// The jar makes its own WiFi network. Join it, then open http://192.168.4.1
const char* WIFI_NAME     = "FireflyField";
const char* WIFI_PASSWORD = "fireflies";   // must be at least 8 characters
WebServer server(80);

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
const unsigned long SEND_EVERY_MS = 200;  // send a reading over USB 5x per second

// ---------- Cricket song (played when night falls) ----------
// Fireflies are silent, so the jar sounds like the crickets in a night field.
// One song = 3 trills. One trill = 4 tiny clicks close together ("tr-r-r-rt").
const int TRILLS           = 3;
const int CLICKS_PER_TRILL = 4;
const unsigned long CLICK_ON_MS  = 15;    // buzzer on for each click
const unsigned long CLICK_OFF_MS = 25;    // gap between clicks
const unsigned long TRILL_GAP_MS = 300;   // pause between trills
const unsigned long TRILL_MS = CLICKS_PER_TRILL * (CLICK_ON_MS + CLICK_OFF_MS);
const unsigned long SONG_MS  = TRILLS * (TRILL_MS + TRILL_GAP_MS);

int reading = 0;                   // latest raw reading (0-4095)
int light = 100;                   // latest light level (0 = night, 100 = room light)
float ledLevel = 0;                // smoothed LED brightness (0-255)
unsigned long lastSend = 0;
unsigned long songStart = 0;
bool singing = false;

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

void startCricketSong() {
  songStart = millis();
  singing = true;
}

// Called every loop: works out whether the buzzer should be on right now.
void updateCricketSong() {
  if (!singing) return;
  unsigned long elapsed = millis() - songStart;
  if (elapsed >= SONG_MS) {                // song finished
    digitalWrite(BUZZER_PIN, LOW);
    singing = false;
    return;
  }
  unsigned long inTrill = elapsed % (TRILL_MS + TRILL_GAP_MS);  // where we are in this trill
  bool clickOn = inTrill < TRILL_MS &&
                 inTrill % (CLICK_ON_MS + CLICK_OFF_MS) < CLICK_ON_MS;
  digitalWrite(BUZZER_PIN, clickOn ? HIGH : LOW);
}

// Lets a page opened from somewhere else (like Live Server) talk to the jar.
void allowOtherPages() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
}

// ---------- Web pages the jar answers ----------
void setupWebServer() {
  // The Firefly Field page itself.
  server.on("/", []() {
    File page = LittleFS.open("/index.html", "r");
    if (!page) {
      server.send(500, "text/plain",
                  "The page files aren't on the jar yet. Run 'Upload Filesystem Image' in PlatformIO.");
      return;
    }
    server.streamFile(page, "text/html");
    page.close();
  });

  // The artwork (kept in the browser for a day so it only downloads once).
  server.serveStatic("/images", LittleFS, "/images", "max-age=86400");

  // The page asks for the light 5x per second: answers "reading,light", e.g. "1200,92".
  server.on("/light", []() {
    allowOtherPages();
    server.send(200, "text/plain", String(reading) + "," + String(light));
  });

  // The page asks for the cricket song when night falls.
  server.on("/chirp", []() {
    allowOtherPages();
    startCricketSong();
    server.send(200, "text/plain", "ok");
  });

  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  calibrate();

  if (!LittleFS.begin()) {
    Serial.println("error: could not open the page files");
  }

  WiFi.softAP(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("WiFi ready: join ");
  Serial.print(WIFI_NAME);
  Serial.print(", then open http://");
  Serial.println(WiFi.softAPIP());

  setupWebServer();
}

void loop() {
  unsigned long now = millis();
  reading = analogRead(LDR_PIN);

  // If the room is brighter than what we learned, raise BRIGHT to match.
  if (reading > bright) {
    bright = reading;
    dark = bright * DARK_FRACTION;
  }

  // light: 0 = night (at or below DARK), 100 = full room light (BRIGHT)
  light = map(reading, dark, bright, 0, 100);
  light = constrain(light, 0, 100);

  // 1. LED: darker room = brighter LED.
  int target = map(light, 0, FULL_GLOW_BELOW, 255, 0);
  target = constrain(target, 0, 255);
  ledLevel += (target - ledLevel) * 0.05;  // ease toward target so it fades smoothly
  analogWrite(RED_PIN,   (int)(ledLevel * RED_AMOUNT));
  analogWrite(GREEN_PIN, (int)(ledLevel * GREEN_AMOUNT));
  analogWrite(BLUE_PIN,  (int)(ledLevel * BLUE_AMOUNT));

  // 2. Answer the page over WiFi.
  server.handleClient();

  // 3. Also send over USB (backup): "reading,light" e.g. "1480,97"
  if (now - lastSend >= SEND_EVERY_MS) {
    lastSend = now;
    Serial.print(reading);
    Serial.print(",");
    Serial.println(light);
  }

  // 4. Listen over USB too: "C" means play the cricket song.
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'C' || c == 'c') {
      startCricketSong();
    }
  }

  // 5. Play the cricket song (if one is going).
  updateCricketSong();

  delay(5);
}
