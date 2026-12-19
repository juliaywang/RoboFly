// fly_board.ino
//  the fly movement of the fly for ESP32 
// Reads the ultrasonic "eyes", turns distance into an anxiety level (0-100),
// flaps both wing servos based on it, and sends it to the dashboard over ESP-NOW.
//
// DEMO mode included: if the sensor gives no readings for 3 seconds, the fly simulates a person
// walking up and backing off, so the wings and dashboard keep working for a demo.
// Press the left button to force demo mode on/off.
//
// Needs: "ESP32Servo" library (Library Manager) + fly_message.h in this sketch folder.
// Claude Opus 5.5 assisted

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <ESP32Servo.h>
#include "fly_message.h"

// ---------- pins ----------
const int TRIG_PIN = 26;
const int ECHO_PIN = 27;          // through the 1k / 1.5k voltage divider
const int LEFT_SERVO_PIN = 25;
const int RIGHT_SERVO_PIN = 33;
const int DEMO_BTN = 0;           // left button on the TTGO

// ---------- tuning ----------
const int CALM_CM  = 150;         // farther than this = 0% anxiety
const int PANIC_CM = 15;          // closer than this = 100% anxiety
const float RISE   = 0.35;        // how fast anxiety spikes (0 to 1)
const float FALL   = 1.5;         // how fast it calms down (points per reading)
const unsigned long SENSE_MS = 100;        // read sensor + send 10x per second
const unsigned long WING_MS  = 20;         // update servos 50x per second
const unsigned long NO_ECHO_DEMO_MS = 3000; // switch to demo after this long with no readings

// ---------- state ----------
uint8_t broadcastAddr[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
Servo leftWing, rightWing;
float anxiety = 0;
float wingPhase = 0;
uint32_t seq = 0;
unsigned long lastGoodEchoMs = 0;
bool forcedDemo = false;

int readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 25000);  // ~4 m max
  if (us == 0) return 0;                              // no echo
  return us / 58;
}

// Fake visitor: walks up over 6 s, hovers 2 s, backs off 4 s, gone 2 s, repeat
int fakeDistanceCm() {
  float t = (millis() % 14000) / 1000.0;
  if (t < 6)  return 220 - t * 33;
  if (t < 8)  return 20 + random(0, 8);
  if (t < 12) return 25 + (t - 8) * 50;
  return 0;   // nobody there
}

void updateAnxiety(int d) {
  float target = 0;
  if (d > 0) {
    target = (float)(CALM_CM - d) / (CALM_CM - PANIC_CM) * 100.0;
    target = constrain(target, 0, 100);
  }
  if (target > anxiety) anxiety += (target - anxiety) * RISE;
  else anxiety = max(target, anxiety - FALL);
}

void updateWings() {
  // calm = barely moving, closer = faster and bigger flaps
  wingPhase += 0.06 + anxiety * 0.0032;
  if (wingPhase > TWO_PI) wingPhase -= TWO_PI;
  int amp = 5 + anxiety * 0.4;                 // 5 to 45 degrees
  int angle = 90 + amp * sin(wingPhase);
  leftWing.write(angle);
  rightWing.write(180 - angle);                // mirrored. If both flap the same way, use angle here
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(DEMO_BTN, INPUT_PULLUP);

  leftWing.setPeriodHertz(50);
  rightWing.setPeriodHertz(50);
  leftWing.attach(LEFT_SERVO_PIN, 500, 2400);
  rightWing.attach(RIGHT_SERVO_PIN, 500, 2400);
  leftWing.write(90);
  rightWing.write(90);

  // ESP-NOW on channel 1 (must match the dashboard)
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
  } else {
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, broadcastAddr, 6);
    peer.channel = WIFI_CHANNEL;
    peer.encrypt = false;
    esp_now_add_peer(&peer);
    Serial.println("ESP-NOW ready, broadcasting on channel 1");
  }
}

void loop() {
  unsigned long now = millis();

  // demo button toggles forced demo mode
  static bool lastBtn = HIGH;
  bool btn = digitalRead(DEMO_BTN);
  if (lastBtn == HIGH && btn == LOW) {
    forcedDemo = !forcedDemo;
    Serial.println(forcedDemo ? ">> demo mode ON" : ">> demo mode OFF");
  }
  lastBtn = btn;

  // wings: smooth, 50x per second
  static unsigned long lastWing = 0;
  if (now - lastWing >= WING_MS) {
    lastWing = now;
    updateWings();
  }

  // sensor + send: 10x per second
  static unsigned long lastSense = 0;
  if (now - lastSense >= SENSE_MS) {
    lastSense = now;

    int real = readDistanceCm();
    if (real > 2 && real < 400) lastGoodEchoMs = now;
    bool demo = forcedDemo || (now - lastGoodEchoMs > NO_ECHO_DEMO_MS);
    int d = demo ? fakeDistanceCm() : real;

    updateAnxiety(d);

    FlyMessage m;
    m.magic = FLY_MAGIC;
    m.anxiety = (uint8_t)round(anxiety);
    m.distanceCm = (uint16_t)d;
    m.seq = seq++;
    esp_now_send(broadcastAddr, (uint8_t*)&m, sizeof(m));

    Serial.printf("%s dist %3d cm  anxiety %3d  sent #%lu\n",
                  demo ? "[DEMO]" : "[REAL]", d, m.anxiety, (unsigned long)m.seq);
  }
}
