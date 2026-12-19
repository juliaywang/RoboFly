// Anxiety Monitor for Robo-fly, connects via ESPNOW with another ESP32 that captures movement data
// Listens for ESP-NOW packets from the fly, counts how many times someone bothered it,
// and draws a live landscape dashboard on ESP32 screen
// the right button resets the counts.

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <TFT_eSPI.h>
#include "fly_message.h"

//settings 
const int NEAR_CM = 60;                   // someone inside this distance = a new swat
const int CLEAR_CM = 90;                  // they have to back off past this point, 
const unsigned long CLEAR_MS = 1500;      // before the next swat counts
const unsigned long OFFLINE_MS = 2000;    // no packets for this long = fly shows offline

const int RESET_BTN = 35;                 // T-Display right button
const unsigned long FRAME_MS = 50;        // ~20 fps

// screen 
const int W = 240, H = 135;
TFT_eSPI tft;
TFT_eSprite spr(&tft);                    // draw off-screen then push = no flicker
uint16_t BG, CARD, TRACK, GREY, WHITE, INK, WING, BODY, BLUSH, SWEAT, MINT;
float wingPhase = 0;

//  data handed from the ESP-NOW callback to loop()
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
FlyMessage latest;
bool hasNew = false;

// fly stats 
uint8_t  anxiety = 0;
int      distanceCm = -1;     // -1 = no valid reading
uint32_t visitors = 0;
int      closestCm = -1;
uint8_t  peakAnxiety = 0;
bool     someoneNear = false;
unsigned long lastCloseMs = 0;
unsigned long lastPacketMs = 0;

// receive callback signature
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
void onRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
#else
void onRecv(const uint8_t* mac, const uint8_t* data, int len) {
#endif
  if (len != sizeof(FlyMessage)) return;
  FlyMessage m;
  memcpy(&m, data, sizeof(m));
  if (m.magic != FLY_MAGIC) return;
  portENTER_CRITICAL(&mux);
  latest = m;
  hasNew = true;
  portEXIT_CRITICAL(&mux);
}

void processReading(const FlyMessage& m) {
  unsigned long now = millis();
  anxiety = m.anxiety;
  if (anxiety > peakAnxiety) peakAnxiety = anxiety;

  bool valid = m.distanceCm > 2 && m.distanceCm < 400;
  distanceCm = valid ? m.distanceCm : -1;
  if (!valid) return;

  if (closestCm < 0 || m.distanceCm < closestCm) closestCm = m.distanceCm;

  // Visitor counting with hysteresis so one person hovering doesn't count 20 times
  if (m.distanceCm <= CLEAR_CM) lastCloseMs = now;
  if (!someoneNear && m.distanceCm < NEAR_CM) {
    someoneNear = true;
    visitors++;
    Serial.printf("Swatted! count = %lu\n", (unsigned long)visitors);
  }
}

void resetCounts() {
  visitors = 0;
  closestCm = -1;
  peakAnxiety = anxiety;
}

// Claude screen drawing

const char* moodFor(uint8_t a) {
  if (a >= 90) return "back off";
  if (a >= 75) return "too close";
  if (a >= 55) return "kinda close";
  if (a >= 35) return "watching you";
  if (a >= 15) return "someone's here";
  return "all good";
}

uint16_t mix(int r1, int g1, int b1, int r2, int g2, int b2, int t) {  // t: 0..255
  return tft.color565(r1 + (r2 - r1) * t / 255, g1 + (g2 - g1) * t / 255, b1 + (b2 - b1) * t / 255);
}

// pastel mint -> butter -> coral
uint16_t anxietyColor(int a) {
  if (a < 50) return mix(110, 231, 183, 255, 209, 102, a * 255 / 50);
  return mix(255, 209, 102, 255, 107, 129, (a - 50) * 255 / 50);
}

void drawFly(int cx, int cy, uint8_t a, bool awake) {
  if (awake && a >= 30) {                       // nervous shiver
    int j = a / 30;
    cx += random(-j, j + 1);
    cy += random(-j, j + 1);
  }

  // wings
  float flap = awake ? sin(wingPhase) : 0;
  int wy = cy - 13 - (int)(flap * 4);
  spr.fillEllipse(cx - 15, wy, 11, 7, WING);
  spr.fillEllipse(cx + 15, wy, 11, 7, WING);

  // round little body
  spr.fillSmoothCircle(cx, cy + 2, 17, BODY, BG);

  // eyes
  for (int s = -1; s <= 1; s += 2) {
    int ex = cx + s * 7, ey = cy - 2;
    if (awake) {
      int pr = a >= 75 ? 2 : 4;                 // tiny pupils = panic
      int dx = a >= 55 ? random(-1, 2) : 0;     // darting eyes
      spr.fillSmoothCircle(ex, ey, 7, WHITE, BODY);
      spr.fillSmoothCircle(ex + dx, ey + 1, pr, INK, WHITE);
      spr.fillCircle(ex + dx - 1, ey - 1, 1, WHITE);   // sparkle
    } else {
      spr.drawWideLine(ex - 4, ey, ex + 4, ey, 2, WHITE, BODY);  // sleepy closed eyes
    }
  }

  // blush
  spr.fillEllipse(cx - 12, cy + 8, 3, 2, BLUSH);
  spr.fillEllipse(cx + 12, cy + 8, 3, 2, BLUSH);

  // mouth changes with mood
  if (!awake || a < 35) {                       // smile
    spr.drawArc(cx, cy + 6, 5, 3, 300, 360, INK, BODY, true);
    spr.drawArc(cx, cy + 6, 5, 3, 0, 60, INK, BODY, true);
  } else if (a < 75) {                          // flat :|
    spr.drawWideLine(cx - 3, cy + 10, cx + 3, cy + 10, 2, INK, BODY);
  } else {                                      // :O
    spr.fillSmoothCircle(cx, cy + 10, 3, INK, BODY);
  }

  // sweat drop
  if (awake && a >= 55) {
    spr.fillSmoothCircle(cx + 21, cy - 4, 3, SWEAT, BG);
    spr.fillTriangle(cx + 18, cy - 4, cx + 24, cy - 4, cx + 21, cy - 11, SWEAT);
  }
  // zzz when the fly is offline
  if (!awake) {
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(GREY, BG);
    spr.drawString("z", cx + 27, cy - 24, 2);
    spr.drawString("z", cx + 35, cy - 31, 1);
  }
}

void drawTile(int x, int y, const char* label, const String& value) {
  spr.fillSmoothRoundRect(x, y, 60, 26, 7, CARD, BG);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(GREY, CARD);
  spr.drawString(label, x + 7, y + 4, 1);
  spr.setTextColor(WHITE, CARD);
  spr.drawString(value, x + 7, y + 12, 2);
}

String cmText(int v) { return v > 0 ? String(v) + "cm" : String("--"); }

void drawScreen() {
  bool online = lastPacketMs != 0 && millis() - lastPacketMs < OFFLINE_MS;
  uint8_t a = online ? anxiety : 0;
  uint16_t col = online ? anxietyColor(a) : GREY;

  spr.fillSprite(BG);

  // ---- left: gauge ring with the fly inside ----
  const int gx = 54, gy = 60;
  spr.drawSmoothArc(gx, gy, 47, 42, 45, 315, TRACK, BG, true);
  if (a > 0) {
    int end = 45 + 270 * a / 100;
    if (end < 48) end = 48;
    spr.drawSmoothArc(gx, gy, 47, 42, 45, end, col, BG, true);
  }
  drawFly(gx, gy + 2, a, online);

  // status under the ring
  spr.fillSmoothCircle(gx - 17, 121, 3, online ? MINT : GREY, BG);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(GREY, BG);
  spr.drawString(online ? "live" : "offline", gx - 10, 117, 1);

  // ---- right: number, mood, stat tiles ----
  const int rx = 112;
  spr.setTextColor(col, BG);
  int nw = spr.drawNumber(a, rx, 6, 6);         // font 6 = big digits
  spr.drawString("%", rx + nw + 3, 12, 4);
  spr.drawString(online ? moodFor(a) : "asleep", rx, 58, 2);

  drawTile(rx,      80,  "NOW",    cmText(distanceCm));
  drawTile(rx + 64, 80,  "BUGGED", String(visitors));
  drawTile(rx,      108, "CLOSEST", cmText(closestCm));
  drawTile(rx + 64, 108, "PEAK",   String(peakAnxiety) + "%");

  spr.pushSprite(0, 0);
}

// setup

void setup() {
  Serial.begin(115200);
  pinMode(RESET_BTN, INPUT);

  tft.init();
  tft.setRotation(1);                  
#ifdef TFT_BL
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);            
#endif
  BG    = tft.color565(22, 36, 82);     
  CARD  = tft.color565(36, 54, 112);
  TRACK = tft.color565(42, 62, 122);
  GREY  = tft.color565(155, 170, 215);
  WHITE = tft.color565(240, 242, 250);
  INK   = tft.color565(20, 26, 56);
  WING  = tft.color565(178, 200, 245);
  BODY  = tft.color565(104, 116, 172);
  BLUSH = tft.color565(255, 150, 175);
  SWEAT = tft.color565(140, 210, 255);
  MINT  = tft.color565(110, 231, 183);

  spr.setColorDepth(16);
  if (!spr.createSprite(W, H)) {          
    spr.setColorDepth(8);
    spr.createSprite(W, H);
  }

  // ESP-NOW needs Wi-Fi switched on, on same channel as the fly
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
  } else {
    esp_now_register_recv_cb(onRecv);
  }
}

void loop() {
  FlyMessage m;
  bool fresh = false;
  portENTER_CRITICAL(&mux);
  if (hasNew) { m = latest; hasNew = false; fresh = true; }
  portEXIT_CRITICAL(&mux);
  if (fresh) {
    lastPacketMs = millis();
    processReading(m);
  }

  // person has backed off long enough, arm for the next swat
  if (someoneNear && millis() - lastCloseMs > CLEAR_MS) someoneNear = false;

  // reset button
  static bool lastBtn = HIGH;
  bool btn = digitalRead(RESET_BTN);
  if (lastBtn == HIGH && btn == LOW) resetCounts();
  lastBtn = btn;

  static unsigned long lastFrame = 0;
  if (millis() - lastFrame >= FRAME_MS) {
    lastFrame = millis();
    wingPhase += 0.15 + anxiety * 0.016;  // calm = slow flutter, panic = frantic
    if (wingPhase > TWO_PI) wingPhase -= TWO_PI;
    drawScreen();
  }
}