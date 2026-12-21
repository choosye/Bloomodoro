// Bloomie: blooming-flower study timer
// Board: Seeed XIAO ESP32-S3 (Arduino core for ESP32)
// Library: Adafruit NeoPixel
//
// How it works
//   SETTING  - turn the knob to pick a study time (5 to 120 min, steps of 5).
//              The ring shows the time you picked (each LED = 5 min, blue).
//   RUNNING  - press the knob to start. The ring fills up in warm white as time
//              passes, and the 8 petals light up one by one (each petal = 1/8 of
//              the session), so the flower "blooms" as you study.
//              Press the knob again to pause / resume.
//   DONE     - all petals glow pink, the ring pulses, and the buzzer chimes.
//              Press the knob to go back to SETTING.
//   Reset button (side of the base) cancels the session from any mode.
//
// Pins (from the Bloomie v1 schematic)
//   D0  LED_IN    -> 74AHCT1G125 level shifter -> 330R -> ring LED 1
//                    chain: 21 ring LEDs on the main board, then 8 petal LEDs
//   D1  ENC_A     EC11 encoder A
//   D2  ENC_B     EC11 encoder B
//   D3  ENC_SW    EC11 push switch (to GND)
//   D4  RESET     right-angle reset button (to GND)
//   D5  BUZZER    MMBT3904 base via 1k, passive 9042 buzzer on 3.3V

#include <Adafruit_NeoPixel.h>

// ---------- hardware ----------
const uint8_t PIN_LED    = D0;
const uint8_t PIN_ENC_A  = D1;
const uint8_t PIN_ENC_B  = D2;
const uint8_t PIN_ENC_SW = D3;
const uint8_t PIN_RESET  = D4;
const uint8_t PIN_BUZZER = D5;

const uint8_t RING_LEDS  = 21;   // progress ring (60 degree gap at the back)
const uint8_t PETAL_LEDS = 8;    // 4 outer + 4 inner petals
const uint8_t TOTAL_LEDS = RING_LEDS + PETAL_LEDS;

// USB power only: keep total current well under the port limit.
// 29 LEDs at full white could pull ~1.7 A, so cap brightness.
const uint8_t MAX_BRIGHTNESS = 60;   // out of 255

Adafruit_NeoPixel leds(TOTAL_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

// ---------- timer settings ----------
const int MIN_MINUTES  = 5;
const int MAX_MINUTES  = 120;
const int STEP_MINUTES = 5;

enum Mode { SETTING, RUNNING, PAUSED, DONE };
Mode mode = SETTING;

int setMinutes = 25;                 // default: one pomodoro
unsigned long sessionMs = 0;         // total session length
unsigned long elapsedMs = 0;         // time studied so far
unsigned long lastTick  = 0;

// ---------- encoder (polled quadrature) ----------
int8_t  encDelta = 0;
uint8_t encState = 0;
const int8_t ENC_TABLE[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};

void readEncoder() {
  encState = ((encState << 2) | (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B)) & 0x0F;
  encDelta += ENC_TABLE[encState];
}

// returns +1 / -1 once per detent (EC11 = 4 steps per detent)
int encoderClicks() {
  if (encDelta >= 4)  { encDelta = 0; return  1; }
  if (encDelta <= -4) { encDelta = 0; return -1; }
  return 0;
}

// ---------- buttons (simple debounce, fires on press) ----------
struct Button {
  uint8_t pin;
  bool last = HIGH;
  unsigned long changedAt = 0;
  bool pressed() {
    bool now = digitalRead(pin);
    if (now != last && millis() - changedAt > 30) {
      changedAt = millis();
      last = now;
      if (now == LOW) return true;
    }
    return false;
  }
};
Button knobBtn  {PIN_ENC_SW};
Button resetBtn {PIN_RESET};

// ---------- sounds ----------
void beep(int freq, int ms) {
  tone(PIN_BUZZER, freq, ms);
  delay(ms + 20);
}
void chimeStart() { beep(880, 60); beep(1320, 80); }
void chimeDone()  { beep(1047, 150); beep(1319, 150); beep(1568, 300); }
void clickSound() { tone(PIN_BUZZER, 2000, 5); }

// ---------- LED helpers ----------
uint32_t scaled(uint8_t r, uint8_t g, uint8_t b, float k) {
  return leds.Color(r * k, g * k, b * k);
}

void showSetting() {
  leds.clear();
  // each ring LED = 5 minutes; 120 min would need 24, so it clamps at 21 (105+ min)
  int lit = setMinutes / STEP_MINUTES;
  for (int i = 0; i < RING_LEDS && i < lit; i++) {
    leds.setPixelColor(i, leds.Color(40, 90, 255));      // blue = time chosen
  }
  // petals softly breathe to show "ready"
  float breathe = 0.15 + 0.15 * sin(millis() / 600.0);
  for (int p = 0; p < PETAL_LEDS; p++) {
    leds.setPixelColor(RING_LEDS + p, scaled(255, 120, 160, breathe));
  }
  leds.show();
}

void showProgress(bool paused) {
  float progress = (float)elapsedMs / sessionMs;          // 0.0 -> 1.0
  leds.clear();

  // ring fills smoothly: whole LEDs plus a fading leading LED
  float ringPos = progress * RING_LEDS;
  for (int i = 0; i < RING_LEDS; i++) {
    float k = constrain(ringPos - i, 0.0f, 1.0f);
    leds.setPixelColor(i, scaled(255, 170, 90, k));       // warm white
  }

  // petals bloom one at a time: outer layer first, then inner
  float petalPos = progress * PETAL_LEDS;
  for (int p = 0; p < PETAL_LEDS; p++) {
    float k = constrain(petalPos - p, 0.0f, 1.0f);
    leds.setPixelColor(RING_LEDS + p, scaled(255, 80, 140, k));  // pink
  }

  // paused: blink the leading ring LED amber
  if (paused && (millis() / 500) % 2 == 0) {
    int lead = min((int)ringPos, RING_LEDS - 1);
    leds.setPixelColor(lead, leds.Color(255, 120, 0));
  }
  leds.show();
}

void showDone() {
  float pulse = 0.5 + 0.5 * sin(millis() / 400.0);
  for (int i = 0; i < RING_LEDS; i++) {
    leds.setPixelColor(i, scaled(255, 170, 90, 0.3 + 0.7 * pulse));
  }
  for (int p = 0; p < PETAL_LEDS; p++) {
    leds.setPixelColor(RING_LEDS + p, leds.Color(255, 80, 140));  // full bloom
  }
  leds.show();
}

// ---------- mode changes ----------
void startSession() {
  sessionMs = (unsigned long)setMinutes * 60UL * 1000UL;
  elapsedMs = 0;
  lastTick  = millis();
  mode = RUNNING;
  chimeStart();
}

void cancelSession() {
  mode = SETTING;
  elapsedMs = 0;
  beep(440, 120);
}

// ---------- setup / loop ----------
void setup() {
  pinMode(PIN_ENC_A,  INPUT_PULLUP);
  pinMode(PIN_ENC_B,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  pinMode(PIN_RESET,  INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  leds.begin();
  leds.setBrightness(MAX_BRIGHTNESS);
  leds.clear();
  leds.show();

  // little hello: sweep the ring, then the petals
  for (int i = 0; i < TOTAL_LEDS; i++) {
    leds.setPixelColor(i, leds.Color(255, 120, 160));
    leds.show();
    delay(25);
  }
  delay(200);
  leds.clear();
  leds.show();
}

void loop() {
  readEncoder();
  int turn = encoderClicks();

  if (resetBtn.pressed() && mode != SETTING) cancelSession();

  switch (mode) {
    case SETTING:
      if (turn != 0) {
        setMinutes = constrain(setMinutes + turn * STEP_MINUTES, MIN_MINUTES, MAX_MINUTES);
        clickSound();
      }
      if (knobBtn.pressed()) startSession();
      showSetting();
      break;

    case RUNNING: {
      unsigned long now = millis();
      elapsedMs += now - lastTick;
      lastTick = now;
      if (elapsedMs >= sessionMs) {
        elapsedMs = sessionMs;
        mode = DONE;
        showDone();
        chimeDone();
        break;
      }
      if (knobBtn.pressed()) { mode = PAUSED; beep(660, 60); }
      showProgress(false);
      break;
    }

    case PAUSED:
      if (knobBtn.pressed()) { lastTick = millis(); mode = RUNNING; beep(880, 60); }
      showProgress(true);
      break;

    case DONE:
      if (knobBtn.pressed()) { mode = SETTING; }
      showDone();
      break;
  }
}
