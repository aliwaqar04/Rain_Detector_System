/*
  ============================================================
   RAIN DETECTOR  -  Automatic Window Closer (Proteus project)
  ============================================================
   Controller : ATmega328P @ 16 MHz (Arduino Uno pin numbering)
   Sensor     : Potentiometer on A0 (stands in for a rain sensor)
   Actuator   : PWM servo on D9   (stands in for the window)
   Alarm      : Active buzzer on D8 (+ optional LED in parallel)
   Display    : 16x2 HD44780 LCD (Proteus LM016L), 4-bit mode
                RS=D12, E=D11, D4=D5, D5=D4, D6=D3, D7=D2

   Behaviour
   ---------
   * Pot turned TOWARD +5V (reading goes UP)  -> more "rain".
     Reading >= 600 (about 2.9 V) -> RAIN.
     Reading <= 450 (about 2.2 V) -> DRY.
     Between 450 and 600 the last decision is kept (hysteresis),
     so the system does not chatter near the threshold.
   * On a new rain event: servo -> CLOSED, buzzer ON for exactly
     3 s, LCD "RAIN DETECTED -" / "WINDOW CLOSED".
   * The buzzer sounds ONCE per rain event (when the window
     closes). It does not restart while rain continues.
   * When it turns DRY, a 10 s countdown starts. Rain before the
     countdown ends cancels it and the window stays closed.
   * After 10 s of continuous DRY the servo -> OPEN.
   * All timing uses millis() (no blocking delay()), so the
     sensor and LCD keep working while timers run.
*/

#include <LiquidCrystal.h>
#include <Servo.h>

// ---------------- Pin assignments (match the wiring table) --
const uint8_t PIN_SENSOR = A0;   // potentiometer wiper
const uint8_t PIN_SERVO  = 9;    // servo control (signal) pin
const uint8_t PIN_BUZZER = 8;    // buzzer + (and optional LED)

// LiquidCrystal(rs, enable, d4, d5, d6, d7)
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
Servo windowServo;

// ---------------- Easy-to-change settings --------------------
const int RAIN_ON_LEVEL  = 600;   // >= this -> RAIN  (0..1023)
const int DRY_OFF_LEVEL  = 450;   // <= this -> DRY   (0..1023)

const unsigned long BUZZER_MS      = 3000UL;   // 3 s alarm
const unsigned long DRY_CONFIRM_MS = 10000UL;  // 10 s dry wait

// Servo pulse widths in microseconds.
// Proteus MOTOR-PWMSERVO default: 1.0 ms = -90 deg, 1.5 ms = 0 deg,
// 2.0 ms = +90 deg. So OPEN shows 0 deg, CLOSED shows +90 deg.
const int SERVO_OPEN_US   = 1500;  // window OPEN   (0 deg)
const int SERVO_CLOSED_US = 2000;  // window CLOSED (+90 deg)

// If rain returns during the 10 s dry countdown the window is
// still closed, so by default the alarm does NOT sound again.
// Set to true if you want a new 3 s beep in that case too.
const bool BEEP_IF_RAIN_RETURNS_DURING_WAIT = false;

// ---------------- State machine ------------------------------
enum WindowState { WINDOW_OPEN, RAIN_CLOSED, DRY_WAITING };
WindowState state = WINDOW_OPEN;

bool raining   = false;          // filtered (hysteresis) result
bool buzzerOn  = false;
unsigned long buzzerStart = 0;
unsigned long dryStart    = 0;
int lastSecondsShown      = -1;  // avoids LCD flicker

// ---------------- Helpers ------------------------------------

// Average 8 readings to smooth noise.
int readSensor() {
  long sum = 0;
  for (uint8_t i = 0; i < 8; i++) sum += analogRead(PIN_SENSOR);
  return (int)(sum / 8);
}

// Hysteresis: switch to RAIN only above the upper level and back
// to DRY only below the lower level.
void updateRainFlag(int level) {
  if (!raining && level >= RAIN_ON_LEVEL)  raining = true;
  else if (raining && level <= DRY_OFF_LEVEL) raining = false;
}

// Print one full 16-character line (pads with spaces so old
// characters are overwritten - no lcd.clear() flicker).
void printLine(uint8_t row, const char *text) {
  char buf[17];
  uint8_t i = 0;
  for (; i < 16 && text[i] != '\0'; i++) buf[i] = text[i];
  for (; i < 16; i++) buf[i] = ' ';
  buf[16] = '\0';
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void showScreen(const char *line1, const char *line2) {
  printLine(0, line1);
  printLine(1, line2);
}

void startBuzzer(unsigned long now) {
  digitalWrite(PIN_BUZZER, HIGH);
  buzzerOn = true;
  buzzerStart = now;
}

void serviceBuzzer(unsigned long now) {
  if (buzzerOn && (now - buzzerStart >= BUZZER_MS)) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerOn = false;
    Serial.println(F("Buzzer OFF (3 s elapsed)"));
  }
}

// Called once per new rain event.
void closeWindow(unsigned long now) {
  windowServo.writeMicroseconds(SERVO_CLOSED_US);   // move once
  startBuzzer(now);
  showScreen("RAIN DETECTED -", "WINDOW CLOSED");
  state = RAIN_CLOSED;
  Serial.println(F("RAIN -> window CLOSED, buzzer ON"));
}

void openWindow() {
  windowServo.writeMicroseconds(SERVO_OPEN_US);     // move once
  showScreen("NO RAIN", "WINDOW OPEN");
  state = WINDOW_OPEN;
  Serial.println(F("DRY for 10 s -> window OPEN"));
}

// ---------------- Setup --------------------------------------
void setup() {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Serial.begin(9600);          // optional Proteus VIRTUAL TERMINAL
  lcd.begin(16, 2);

  windowServo.attach(PIN_SERVO);
  windowServo.writeMicroseconds(SERVO_OPEN_US);    // start OPEN

  showScreen("RAIN DETECTOR", "Starting...");
  unsigned long t0 = millis();
  while (millis() - t0 < 1000UL) { }   // 1 s splash at power-up only

  showScreen("NO RAIN", "WINDOW OPEN");
  state = WINDOW_OPEN;
  Serial.println(F("System ready: window OPEN"));
}

// ---------------- Main loop ----------------------------------
void loop() {
  unsigned long now = millis();
  updateRainFlag(readSensor());

  switch (state) {

    case WINDOW_OPEN:
      if (raining) closeWindow(now);
      break;

    case RAIN_CLOSED:
      if (!raining) {                    // rain just stopped
        state = DRY_WAITING;
        dryStart = now;
        lastSecondsShown = -1;
        printLine(0, "DRY - WAITING");
        Serial.println(F("DRY -> 10 s countdown started"));
      }
      break;

    case DRY_WAITING:
      if (raining) {                     // rain came back: cancel
        state = RAIN_CLOSED;
        showScreen("RAIN DETECTED -", "WINDOW CLOSED");
        if (BEEP_IF_RAIN_RETURNS_DURING_WAIT) startBuzzer(now);
        Serial.println(F("Rain returned -> reopening cancelled"));
      } else {
        unsigned long elapsed = now - dryStart;
        if (elapsed >= DRY_CONFIRM_MS) {
          openWindow();
        } else {
          // seconds remaining, rounded up (10 ... 1)
          int secsLeft = (int)((DRY_CONFIRM_MS - elapsed + 999UL) / 1000UL);
          if (secsLeft != lastSecondsShown) {      // update once/sec
            char msg[17];
            snprintf(msg, sizeof(msg), "OPEN IN %2d s", secsLeft);
            printLine(1, msg);
            lastSecondsShown = secsLeft;
          }
        }
      }
      break;
  }

  serviceBuzzer(now);   // turns the buzzer off after 3 s
}
