/*
  ===========================================================================
  Astro Rush: a tiny space shooter on ESP8266 + 0.96 inch OLED
  by OLED Animator

  Website    : https://www.oledanimationmaker.com
  Free tools : make OLED animations, convert images and GIFs to Arduino code
  Instagram  : https://www.instagram.com/oled_animator
  YouTube    : https://www.youtube.com/@oled_animator
  Threads    : https://www.threads.net/@oled_animator
  Facebook   : https://www.facebook.com/profile.php?id=61592347571337
  GitHub     : https://github.com/AshishY794

  Built this? Tag @oled_animator, we would love to see it.
  ===========================================================================
*/

/*
  ASTRO RUSH - a tiny space shooter for ESP-12E (NodeMCU ESP8266) + 0.96" SSD1306 OLED

  Libraries (Arduino IDE > Library Manager):
    - Adafruit SSD1306
    - Adafruit GFX Library

  Board: "NodeMCU 1.0 (ESP-12E Module)"

  WIRING
    OLED VCC -> 3V3        OLED GND -> GND
    OLED SCL -> D1 (GPIO5) OLED SDA -> D2 (GPIO4)

    UP   button -> D5 (GPIO14) and GND
    DOWN button -> D6 (GPIO12) and GND
    FIRE button -> D7 (GPIO13) and GND
    (no resistors needed - internal pull-ups are used)

    Buzzer (optional, passive) + -> D8 (GPIO15), - -> GND
*/
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com

#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- pins ----------
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
const uint8_t PIN_UP     = 14;  // D5
const uint8_t PIN_DOWN   = 12;  // D6
const uint8_t PIN_FIRE   = 13;  // D7
const uint8_t PIN_BUZZER = 15;  // D8

// ---------- display ----------
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
const int16_t SCREEN_W = 128;
const int16_t SCREEN_H = 64;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------- game tuning ----------
const int16_t PLAY_TOP    = 10;   // below the HUD line
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
const int16_t SHIP_X      = 4;
const int16_t SHIP_W      = 9;
const int16_t SHIP_H      = 7;
const uint8_t MAX_ROCKS   = 8;
const uint8_t MAX_BULLETS = 4;
const uint8_t MAX_BOOMS   = 4;
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
const uint8_t MAX_STARS   = 14;
const uint16_t FRAME_MS   = 33;   // ~30 fps
const uint16_t FIRE_GAP_MS = 220;       // while FIRE is held
const uint16_t AUTO_FIRE_GAP_MS = 380;  // automatic fire

struct Rock   { float x; int16_t y; uint8_t r; float vx; bool alive; };
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
struct Bullet { int16_t x; int16_t y; bool alive; };
struct Boom   { int16_t x; int16_t y; uint8_t age; bool alive; };
struct Star   { int16_t x; int16_t y; uint8_t spd; };

Rock   rocks[MAX_ROCKS];
Bullet bullets[MAX_BULLETS];
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
Boom   booms[MAX_BOOMS];
Star   stars[MAX_STARS];

enum GameState { TITLE, PLAYING, GAME_OVER };
GameState state = TITLE;

int16_t  shipY;
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
uint16_t score;
uint16_t highScore = 0;
uint8_t  lives;
uint8_t  level;
bool     newBest;
uint32_t lastFrame, lastSpawn, lastFire, hitUntil, levelMsgUntil, stateSince;
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com

// ---------- helpers ----------
bool pressed(uint8_t pin) { return digitalRead(pin) == LOW; }
bool anyPressed() { return pressed(PIN_UP) || pressed(PIN_DOWN) || pressed(PIN_FIRE); }

void beep(uint16_t freq, uint16_t ms) { tone(PIN_BUZZER, freq, ms); }
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com

void loadHighScore() {
  EEPROM.begin(8);
  if (EEPROM.read(0) == 0xA7) {
    highScore = EEPROM.read(1) | (EEPROM.read(2) << 8);
  }
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
}

void saveHighScore() {
  EEPROM.write(0, 0xA7);
  EEPROM.write(1, highScore & 0xFF);
  EEPROM.write(2, highScore >> 8);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  EEPROM.commit();
}

void printCentered(const char *txt, int16_t y, uint8_t size) {
  display.setTextSize(size);
  int16_t w = strlen(txt) * 6 * size;
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  display.setCursor((SCREEN_W - w) / 2, y);
  display.print(txt);
}

void initStars() {
  for (uint8_t i = 0; i < MAX_STARS; i++) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    stars[i].x = random(0, SCREEN_W);
    stars[i].y = random(PLAY_TOP, SCREEN_H);
    stars[i].spd = random(1, 3);
  }
}

void updateAndDrawStars() {
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  for (uint8_t i = 0; i < MAX_STARS; i++) {
    stars[i].x -= stars[i].spd;
    if (stars[i].x < 0) {
      stars[i].x = SCREEN_W - 1;
      stars[i].y = random(PLAY_TOP, SCREEN_H);
    }
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    display.drawPixel(stars[i].x, stars[i].y, SSD1306_WHITE);
  }
}

void drawShip(int16_t x, int16_t y) {
  display.fillTriangle(x, y, x, y + SHIP_H - 1, x + SHIP_W - 1, y + SHIP_H / 2, SSD1306_WHITE);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  display.drawPixel(x + 2, y + SHIP_H / 2, SSD1306_BLACK);  // cockpit
}

void addBoom(int16_t x, int16_t y) {
  for (uint8_t i = 0; i < MAX_BOOMS; i++) {
    if (!booms[i].alive) {
      // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
      booms[i] = { x, y, 0, true };
      return;
    }
  }
}

// ---------- game flow ----------
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
void startGame() {
  randomSeed(micros() ^ ESP.getCycleCount());
  for (uint8_t i = 0; i < MAX_ROCKS; i++)   rocks[i].alive = false;
  for (uint8_t i = 0; i < MAX_BULLETS; i++) bullets[i].alive = false;
  for (uint8_t i = 0; i < MAX_BOOMS; i++)   booms[i].alive = false;
  shipY = (SCREEN_H + PLAY_TOP) / 2 - SHIP_H / 2;
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  score = 0;
  lives = 3;
  level = 1;
  newBest = false;
  hitUntil = 0;
  lastSpawn = millis();
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  lastFire = 0;
  levelMsgUntil = millis() + 900;
  state = PLAYING;
  beep(1200, 80);
}

void endGame() {
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  if (score > highScore) {
    highScore = score;
    newBest = true;
    saveHighScore();
  }
  state = GAME_OVER;
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  stateSince = millis();
  beep(180, 500);
}

void spawnRock() {
  for (uint8_t i = 0; i < MAX_ROCKS; i++) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    if (!rocks[i].alive) {
      uint8_t r = random(3, 6);
      float v = 1.2f + level * 0.2f + random(0, 10) / 10.0f;
      if (v > 4.5f) v = 4.5f;
      rocks[i] = { (float)(SCREEN_W + r), (int16_t)random(PLAY_TOP + r, SCREEN_H - r), r, v, true };
      return;
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    }
  }
}

void fireBullet() {
  for (uint8_t i = 0; i < MAX_BULLETS; i++) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    if (!bullets[i].alive) {
      bullets[i] = { (int16_t)(SHIP_X + SHIP_W), (int16_t)(shipY + SHIP_H / 2), true };
      beep(2000, 25);
      return;
    }
  }
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com
}

void updatePlaying() {
  uint32_t now = millis();

  // --- input ---
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  if (pressed(PIN_UP))   shipY -= 2;
  if (pressed(PIN_DOWN)) shipY += 2;
  shipY = constrain(shipY, PLAY_TOP, SCREEN_H - SHIP_H);
  // The ship fires by itself; holding FIRE (if you have that button) fires faster
  uint16_t fireGap = pressed(PIN_FIRE) ? FIRE_GAP_MS : AUTO_FIRE_GAP_MS;
  if (now - lastFire >= fireGap) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    lastFire = now;
    fireBullet();
  }

  // --- spawn rocks, faster as the level rises ---
  int32_t gap = 900 - (int32_t)level * 70;
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  if (gap < 260) gap = 260;
  if (now - lastSpawn >= (uint32_t)gap) {
    lastSpawn = now;
    spawnRock();
  }

  // --- move bullets ---
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  for (uint8_t i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].alive) continue;
    bullets[i].x += 5;
    if (bullets[i].x >= SCREEN_W) bullets[i].alive = false;
  }

  // --- move rocks + collisions ---
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  int16_t shipCx = SHIP_X + SHIP_W / 2;
  int16_t shipCy = shipY + SHIP_H / 2;
  for (uint8_t i = 0; i < MAX_ROCKS; i++) {
    Rock &rk = rocks[i];
    if (!rk.alive) continue;
    rk.x -= rk.vx;
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    if (rk.x < -rk.r) { rk.alive = false; continue; }

    // bullet hits rock
    for (uint8_t b = 0; b < MAX_BULLETS; b++) {
      if (!bullets[b].alive) continue;
      if (abs(bullets[b].x - (int16_t)rk.x) <= rk.r + 3 && abs(bullets[b].y - rk.y) <= rk.r + 1) {
        // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
        bullets[b].alive = false;
        rk.alive = false;
        addBoom((int16_t)rk.x, rk.y);
        score++;
        beep(700, 40);
        if (score % 10 == 0) {
          // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
          level++;
          levelMsgUntil = now + 900;
          beep(1500, 120);
        }
        break;
      }
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    }
    if (!rk.alive) continue;

    // rock hits ship (ignored while blinking after a hit)
    if (now >= hitUntil) {
      int16_t dx = (int16_t)rk.x - shipCx;
      // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
      int16_t dy = rk.y - shipCy;
      int16_t reach = rk.r + 3;
      if (dx * dx + dy * dy <= reach * reach) {
        rk.alive = false;
        addBoom(shipCx, shipCy);
        hitUntil = now + 1200;
        // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
        beep(250, 200);
        if (--lives == 0) { endGame(); return; }
      }
    }
  }
}
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com

void drawPlaying() {
  uint32_t now = millis();
  display.clearDisplay();
  updateAndDrawStars();

  // HUD
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(score);
  display.setCursor(52, 0);
  display.print(F("L"));
  display.print(level);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  for (uint8_t i = 0; i < lives; i++) {
    int16_t x = SCREEN_W - 7 - i * 9;
    display.fillTriangle(x, 0, x, 6, x + 6, 3, SSD1306_WHITE);
  }
  display.drawFastHLine(0, 8, SCREEN_W, SSD1306_WHITE);

  // ship blinks while invulnerable
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  if (now >= hitUntil || (now / 100) % 2) drawShip(SHIP_X, shipY);

  for (uint8_t i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].alive) display.drawFastHLine(bullets[i].x, bullets[i].y, 4, SSD1306_WHITE);
  }

  for (uint8_t i = 0; i < MAX_ROCKS; i++) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    if (!rocks[i].alive) continue;
    int16_t x = (int16_t)rocks[i].x;
    display.drawCircle(x, rocks[i].y, rocks[i].r, SSD1306_WHITE);
    display.drawPixel(x - 1, rocks[i].y - 1, SSD1306_WHITE);
    display.drawPixel(x + 1, rocks[i].y + 1, SSD1306_WHITE);
  }
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com

  for (uint8_t i = 0; i < MAX_BOOMS; i++) {
    if (!booms[i].alive) continue;
    display.drawCircle(booms[i].x, booms[i].y, 2 + booms[i].age * 2, SSD1306_WHITE);
    if (++booms[i].age > 4) booms[i].alive = false;
  }
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com

  if (now < levelMsgUntil) {
    char buf[12];
    snprintf(buf, sizeof(buf), "LEVEL %u", level);
    printCentered(buf, 30, 1);
  }
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com

  display.display();
}

void drawTitle() {
  display.clearDisplay();
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  updateAndDrawStars();
  printCentered("ASTRO RUSH", 12, 2);
  if ((millis() / 400) % 2) printCentered("Press any button", 36, 1);
  char buf[16];
  snprintf(buf, sizeof(buf), "Best: %u", highScore);
  printCentered(buf, 52, 1);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  display.display();
}

void drawGameOver() {
  display.clearDisplay();
  printCentered("GAME OVER", 4, 2);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  char buf[16];
  snprintf(buf, sizeof(buf), "Score: %u", score);
  printCentered(buf, 26, 1);
  if (newBest) {
    if ((millis() / 300) % 2) printCentered("NEW BEST!", 38, 1);
  } else {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    snprintf(buf, sizeof(buf), "Best: %u", highScore);
    printCentered(buf, 38, 1);
  }
  printCentered("Any button = retry", 54, 1);
  display.display();
}
// More free OLED and ESP32 projects: https://www.oledanimationmaker.com

// ---------- arduino ----------
void setup() {
  pinMode(PIN_UP, INPUT_PULLUP);
  pinMode(PIN_DOWN, INPUT_PULLUP);
  pinMode(PIN_FIRE, INPUT_PULLUP);
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Serial.begin(115200);
  // Find the OLED: most are at 0x3C, some at 0x3D.
  // Also works if SDA and SCL are swapped (tries both ways round).
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  uint8_t addr = 0;
  bool swapped = true;
  for (uint8_t attempt = 0; attempt < 4 && addr == 0; attempt++) {
    swapped = !swapped;
    if (swapped) Wire.begin(5, 4);  // SDA = D1, SCL = D2
    else         Wire.begin(4, 5);  // SDA = D2, SCL = D1 (normal)
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    Serial.println();
    Serial.println(swapped ? F("Scanning: SDA=D1 SCL=D2") : F("Scanning: SDA=D2 SCL=D1"));
    for (uint8_t a = 1; a < 127; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) {
        Serial.printf("I2C device found at 0x%02X\n", a);
        // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
        if (a == 0x3C || a == 0x3D) addr = a;
      }
    }
    if (addr == 0) {
      Serial.println(F("no reply"));
      delay(150);
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    }
  }
  if (addr == 0) {
    // Some OLED modules don't answer the scan but still work - use the usual setup
    Serial.println(F("OLED did not answer - using 0x3C on SDA=D2 SCL=D1 anyway"));
    Wire.begin(4, 5);
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    addr = 0x3C;
  } else {
    Serial.printf("OLED OK at 0x%02X\n", addr);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) {
    // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
    Serial.println(F("OLED init failed"));
    while (true) delay(100);
  }
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  loadHighScore();
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  initStars();
  stateSince = millis();
}

void loop() {
  uint32_t now = millis();
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  if (now - lastFrame < FRAME_MS) return;
  lastFrame = now;

  switch (state) {
    case TITLE:
      drawTitle();
      // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
      if (anyPressed() && now - stateSince > 300) startGame();
      break;

    case PLAYING:
      updatePlaying();
      if (state == PLAYING) drawPlaying();
      // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
      break;

    case GAME_OVER:
      drawGameOver();
      if (anyPressed() && now - stateSince > 900) startGame();
      break;
  // More free OLED and ESP32 projects: https://www.oledanimationmaker.com
  }
}

// Astro Rush: a tiny space shooter on ESP8266 + 0.96 inch OLED by OLED Animator: https://www.oledanimationmaker.com
