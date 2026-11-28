// ============================================================================
// NEW IMPLEMENTATION — ARDUINO UNO (ATmega328P) FIRMWARE
// ============================================================================
// Provenance: Newly generated replacement implementation.
//   The original Arduino Uno `.ino` sketch was not present in the repository
//   or project report. Hardware pin assignments below are PROPOSED DEFAULTS
//   and must be verified against your physical PCB before flashing.
//
// Functionality:
//   - Reads 2 active IR obstacle sensor modules with software debouncing.
//   - Detects bidirectional ENTRY (Sensor 1 -> Sensor 2) and EXIT (Sensor 2 -> Sensor 1).
//   - Prevents duplicate counts while an obstacle remains in the beam and clamps count >= 0.
//   - Updates a 16x2 HD44780 LCD (JHD 162A) and 2 status indicator LEDs.
//   - Sends newline-delimited UART messages at 9600 baud to NodeMCU ESP8266:
//       PERSON_HAVE_ENTERED COUNT:<N>\n
//       PERSON_HAVE_EXITED COUNT:<N>\n
// ============================================================================

#include <LiquidCrystal.h>

// ----------------------------------------------------------------------------
// PROPOSED DEFAULT PIN MAPPINGS (UNVERIFIED — verify against your custom PCB)
// Note: PCB silkscreen in `images/setup.jpg` shows `8-13n`..`13-8n` near LCD.
// ----------------------------------------------------------------------------
const uint8_t LCD_RS_PIN = 13;  // Proposed default
const uint8_t LCD_EN_PIN = 12;  // Proposed default
const uint8_t LCD_D4_PIN = 11;  // Proposed default
const uint8_t LCD_D5_PIN = 10;  // Proposed default
const uint8_t LCD_D6_PIN = 9;   // Proposed default
const uint8_t LCD_D7_PIN = 8;   // Proposed default

const uint8_t IR_SENSOR_1_PIN = 2; // Proposed default (Entry-side IR sensor)
const uint8_t IR_SENSOR_2_PIN = 3; // Proposed default (Exit-side IR sensor)

const uint8_t LED_ENTRY_PIN = 4;   // Proposed default (Entry indicator LED)
const uint8_t LED_EXIT_PIN  = 5;   // Proposed default (Exit indicator LED)

// ----------------------------------------------------------------------------
// SENSOR & UART CONFIGURATION
// ----------------------------------------------------------------------------
// Most LM393 IR obstacle modules output LOW when an obstacle is detected.
// Change to HIGH if your module is active-HIGH.
const uint8_t IR_ACTIVE_STATE = LOW;

const unsigned long UART_BAUD_RATE      = 9600;
const unsigned long DEBOUNCE_MS         = 50;
const unsigned long SEQUENCE_TIMEOUT_MS = 3000;
const unsigned long LED_PULSE_MS        = 500;

LiquidCrystal lcd(LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

// ----------------------------------------------------------------------------
// STATE MACHINE & DEBOUNCE TRACKING
// ----------------------------------------------------------------------------
enum SequenceState {
  STATE_IDLE,
  STATE_WAIT_FOR_SENSOR_2, // Sensor 1 triggered first -> potential ENTRY
  STATE_WAIT_FOR_SENSOR_1, // Sensor 2 triggered first -> potential EXIT
  STATE_WAIT_FOR_CLEAR     // Wait until both sensors clear before next event
};

SequenceState currentState = STATE_IDLE;
unsigned long stateStartTime = 0;

struct DebouncedSensor {
  uint8_t pin;
  uint8_t lastRawState;
  uint8_t stableState;
  unsigned long lastChangeTime;
};

DebouncedSensor sensor1 = {IR_SENSOR_1_PIN, !IR_ACTIVE_STATE, !IR_ACTIVE_STATE, 0};
DebouncedSensor sensor2 = {IR_SENSOR_2_PIN, !IR_ACTIVE_STATE, !IR_ACTIVE_STATE, 0};

unsigned int visitorCount = 0;
unsigned long ledActiveUntil = 0;

bool readDebouncedActive(DebouncedSensor &s, unsigned long now) {
  uint8_t raw = digitalRead(s.pin);
  if (raw != s.lastRawState) {
    s.lastRawState = raw;
    s.lastChangeTime = now;
  }
  if ((now - s.lastChangeTime) >= DEBOUNCE_MS) {
    s.stableState = raw;
  }
  return (s.stableState == IR_ACTIVE_STATE);
}

void updateLcd(const char* statusLine) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(statusLine);
  lcd.setCursor(0, 1);
  lcd.print("Count: ");
  lcd.print(visitorCount);
}

void triggerLed(uint8_t pin, unsigned long now) {
  digitalWrite(LED_ENTRY_PIN, pin == LED_ENTRY_PIN ? HIGH : LOW);
  digitalWrite(LED_EXIT_PIN,  pin == LED_EXIT_PIN  ? HIGH : LOW);
  ledActiveUntil = now + LED_PULSE_MS;
}

void sendUartEvent(const char* eventName) {
  Serial.print(eventName);
  Serial.print(" COUNT:");
  Serial.println(visitorCount); // Newline-delimited for reliable NodeMCU parsing
}

void setup() {
  Serial.begin(UART_BAUD_RATE);

  pinMode(IR_SENSOR_1_PIN, INPUT);
  pinMode(IR_SENSOR_2_PIN, INPUT);
  pinMode(LED_ENTRY_PIN, OUTPUT);
  pinMode(LED_EXIT_PIN, OUTPUT);

  digitalWrite(LED_ENTRY_PIN, LOW);
  digitalWrite(LED_EXIT_PIN, LOW);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Bi - Directional");
  lcd.setCursor(0, 1);
  lcd.print("Visitor Counter");
  delay(1500);

  updateLcd("System Ready");
}

void loop() {
  unsigned long now = millis();

  // Turn off indicator LEDs after pulse duration
  if (ledActiveUntil != 0 && now >= ledActiveUntil) {
    digitalWrite(LED_ENTRY_PIN, LOW);
    digitalWrite(LED_EXIT_PIN, LOW);
    ledActiveUntil = 0;
  }

  bool s1Active = readDebouncedActive(sensor1, now);
  bool s2Active = readDebouncedActive(sensor2, now);

  switch (currentState) {
    case STATE_IDLE:
      if (s1Active && !s2Active) {
        currentState = STATE_WAIT_FOR_SENSOR_2;
        stateStartTime = now;
      } else if (s2Active && !s1Active) {
        currentState = STATE_WAIT_FOR_SENSOR_1;
        stateStartTime = now;
      }
      break;

    case STATE_WAIT_FOR_SENSOR_2:
      if (s2Active) {
        visitorCount++;
        updateLcd("Status: ENTERED");
        triggerLed(LED_ENTRY_PIN, now);
        sendUartEvent("PERSON_HAVE_ENTERED");
        currentState = STATE_WAIT_FOR_CLEAR;
      } else if ((now - stateStartTime) >= SEQUENCE_TIMEOUT_MS) {
        currentState = STATE_IDLE;
      }
      break;

    case STATE_WAIT_FOR_SENSOR_1:
      if (s1Active) {
        if (visitorCount > 0) {
          visitorCount--;
        }
        updateLcd("Status: EXITED");
        triggerLed(LED_EXIT_PIN, now);
        sendUartEvent("PERSON_HAVE_EXITED");
        currentState = STATE_WAIT_FOR_CLEAR;
      } else if ((now - stateStartTime) >= SEQUENCE_TIMEOUT_MS) {
        currentState = STATE_IDLE;
      }
      break;

    case STATE_WAIT_FOR_CLEAR:
      if (!s1Active && !s2Active) {
        currentState = STATE_IDLE;
      }
      break;
  }
}
