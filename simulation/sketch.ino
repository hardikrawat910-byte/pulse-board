#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C
#define MAX30102_ADDR 0x57

// Alert thresholds
#define HR_MIN_ALERT   50
#define HR_MAX_ALERT   120
#define SPO2_MIN_ALERT 92

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Pin definitions
const uint8_t BTN_PINS[3] = {2, 3, 4}; // D2=Hold, D3=Screen, D4=Reset/Mute
const uint8_t LED_PIN = 12;            // D12=Heartbeat / Alert LED

// Button debounce state
int lastBtn[3] = {HIGH, HIGH, HIGH};
int stableBtn[3] = {HIGH, HIGH, HIGH};
unsigned long lastDebounce[3] = {0, 0, 0};
const unsigned long DEBOUNCE_MS = 30;

// UI & device state
enum ScreenMode { SCREEN_LIVE = 0, SCREEN_STATS = 1, SCREEN_ALERTS = 2 };
uint8_t currentScreen = SCREEN_LIVE;
bool isHeld = false;
bool ledEnabled = true;

// Sensor & session statistics
uint8_t currentBpm = 0;
uint8_t currentSpo2 = 0;
bool sensorOk = false;

uint8_t minBpm = 255;
uint8_t maxBpm = 0;
uint32_t bpmSum = 0;
uint32_t sampleCount = 0;

// Timing
unsigned long lastReadMs = 0;
unsigned long lastLedMs = 0;
bool alertBlinkState = false;

void recoverI2CBus() {
  pinMode(A4, INPUT_PULLUP); // SDA
  pinMode(A5, OUTPUT);       // SCL

  for (uint8_t i = 0; i < 9; i++) {
    digitalWrite(A5, LOW);
    delayMicroseconds(5);
    digitalWrite(A5, HIGH);
    delayMicroseconds(5);
  }

  pinMode(A4, OUTPUT);
  digitalWrite(A4, LOW);
  delayMicroseconds(5);
  digitalWrite(A5, HIGH);
  delayMicroseconds(5);
  digitalWrite(A4, HIGH);
  delayMicroseconds(5);
}

bool readMax30102(uint8_t &bpm, uint8_t &spo2) {
  Wire.beginTransmission(MAX30102_ADDR);
  Wire.write(0x00); // 0x00 = Heart Rate, 0x01 = SpO2
  if (Wire.endTransmission() != 0) {
    return false;
  }

  if (Wire.requestFrom((uint8_t)MAX30102_ADDR, (uint8_t)2) == 2) {
    bpm = Wire.read();
    spo2 = Wire.read();
    return true;
  }
  return false;
}

bool isAlertActive() {
  if (!sensorOk || currentBpm == 0) return false;
  return (currentBpm < HR_MIN_ALERT || currentBpm > HR_MAX_ALERT || currentSpo2 < SPO2_MIN_ALERT);
}

void resetStats() {
  minBpm = 255;
  maxBpm = 0;
  bpmSum = 0;
  sampleCount = 0;
  Serial.println(F("Stats reset"));
}

void updateStats(uint8_t bpm) {
  if (bpm == 0) return;
  if (bpm < minBpm) minBpm = bpm;
  if (bpm > maxBpm) maxBpm = bpm;
  bpmSum += bpm;
  sampleCount++;
}

void drawFooter() {
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print(isHeld ? F("B1:RUN ") : F("B1:HLD "));
  display.print(F("B2:SCR "));
  display.print(currentScreen == SCREEN_STATS ? F("B3:RST") : F("B3:LED"));
}

void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  if (currentScreen == SCREEN_LIVE) {
    display.print(F("LIVE MONITOR"));
  } else if (currentScreen == SCREEN_STATS) {
    display.print(F("SESSION STATS"));
  } else {
    display.print(F("ALERTS & LED"));
  }

  if (isHeld) {
    display.setCursor(90, 0);
    display.print(F("[HOLD]"));
  } else if (isAlertActive()) {
    display.setCursor(96, 0);
    display.print(F("[ALT]"));
  }
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  if (!sensorOk && currentScreen != SCREEN_ALERTS) {
    display.setCursor(0, 24);
    display.println(F("MAX30102 NOT FOUND"));
    display.setCursor(0, 36);
    display.println(F("Check I2C 0x57"));
  } else if (currentScreen == SCREEN_LIVE) {
    display.setTextSize(2);
    display.setCursor(0, 15);
    display.print(F("HR:"));
    display.print(currentBpm);
    display.setTextSize(1);
    display.setCursor(86, 21);
    display.print(F("BPM"));

    display.setTextSize(2);
    display.setCursor(0, 35);
    display.print(F("O2:"));
    display.print(currentSpo2);
    display.print(F("%"));
  } else if (currentScreen == SCREEN_STATS) {
    display.setCursor(0, 14);
    display.print(F("MIN BPM : "));
    if (sampleCount > 0) display.print(minBpm); else display.print(F("--"));

    display.setCursor(0, 24);
    display.print(F("MAX BPM : "));
    if (sampleCount > 0) display.print(maxBpm); else display.print(F("--"));

    display.setCursor(0, 34);
    display.print(F("AVG BPM : "));
    if (sampleCount > 0) display.print(bpmSum / sampleCount); else display.print(F("--"));

    display.setCursor(0, 44);
    display.print(F("SAMPLES : "));
    display.print(sampleCount);
  } else {
    display.setCursor(0, 14);
    display.print(F("STATUS : "));
    display.print(isAlertActive() ? F("ALERT!") : F("NORMAL"));

    display.setCursor(0, 24);
    display.print(F("HR LIM : 50-120 BPM"));

    display.setCursor(0, 34);
    display.print(F("O2 LIM : >= 92%"));

    display.setCursor(0, 44);
    display.print(F("LED D12: "));
    display.print(ledEnabled ? F("ON") : F("MUTED"));
  }

  drawFooter();
  display.display();
}

void handleButtonPress(uint8_t idx) {
  if (idx == 0) {
    isHeld = !isHeld;
    Serial.println(isHeld ? F("Mode: HOLD (Frozen)") : F("Mode: LIVE"));
  } else if (idx == 1) {
    currentScreen = (currentScreen + 1) % 3;
    Serial.print(F("Screen -> "));
    Serial.println(currentScreen);
  } else if (idx == 2) {
    if (currentScreen == SCREEN_STATS) {
      resetStats();
    } else {
      ledEnabled = !ledEnabled;
      if (!ledEnabled) digitalWrite(LED_PIN, LOW);
      Serial.println(ledEnabled ? F("LED: ON") : F("LED: MUTED"));
    }
  }
}

void updateLed() {
  if (!ledEnabled || !sensorOk || currentBpm == 0) {
    digitalWrite(LED_PIN, LOW);
    return;
  }

  unsigned long now = millis();
  if (isAlertActive()) {
    if (now - lastLedMs >= 150) {
      lastLedMs = now;
      alertBlinkState = !alertBlinkState;
      digitalWrite(LED_PIN, alertBlinkState ? HIGH : LOW);
    }
  } else if (!isHeld) {
    unsigned long beatInterval = 60000UL / currentBpm;
    unsigned long elapsed = now - lastLedMs;
    if (elapsed >= beatInterval) {
      lastLedMs = now;
      digitalWrite(LED_PIN, HIGH);
    } else if (elapsed >= 80) {
      digitalWrite(LED_PIN, LOW);
    }
  } else {
    digitalWrite(LED_PIN, LOW);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("=== NANO BOOT ==="));

  recoverI2CBus();
  Wire.begin();
  Wire.setClock(400000);

  for (uint8_t i = 0; i < 3; i++) {
    pinMode(BTN_PINS[i], INPUT_PULLUP);
  }
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("SSD1306 init failed"));
    for (;;);
  }

  display.clearDisplay();
  display.display();

  delay(50);
  sensorOk = readMax30102(currentBpm, currentSpo2);
  if (sensorOk) {
    updateStats(currentBpm);
  }
  drawScreen();
}

void loop() {
  bool dirty = false;

  for (uint8_t i = 0; i < 3; i++) {
    int reading = digitalRead(BTN_PINS[i]);
    if (reading != lastBtn[i]) {
      lastDebounce[i] = millis();
    }
    if ((millis() - lastDebounce[i]) > DEBOUNCE_MS) {
      if (reading != stableBtn[i]) {
        stableBtn[i] = reading;
        if (stableBtn[i] == LOW) {
          handleButtonPress(i);
          dirty = true;
        }
      }
    }
    lastBtn[i] = reading;
  }

  if (!isHeld && (millis() - lastReadMs >= 500)) {
    lastReadMs = millis();
    uint8_t bpm = 0, spo2 = 0;
    bool ok = readMax30102(bpm, spo2);

    if (ok) {
      updateStats(bpm);
    }

    if (ok != sensorOk || bpm != currentBpm || spo2 != currentSpo2 || currentScreen == SCREEN_STATS) {
      sensorOk = ok;
      currentBpm = bpm;
      currentSpo2 = spo2;
      dirty = true;

      if (sensorOk) {
        Serial.print(F("BPM: "));
        Serial.print(currentBpm);
        Serial.print(F(" | SpO2: "));
        Serial.print(currentSpo2);
        Serial.println(F("%"));
      }
    }
  }

  updateLed();

  if (dirty) {
    drawScreen();
  }
}