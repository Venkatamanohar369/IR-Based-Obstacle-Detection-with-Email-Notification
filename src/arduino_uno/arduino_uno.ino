/*
  Bi-directional visitor counter - Arduino Uno side

  Two IR obstacle sensors sit a few cm apart across a doorway.
    - sensor 1 trips first, then sensor 2  -> someone ENTERED
    - sensor 2 trips first, then sensor 1  -> someone EXITED

  The Uno keeps the count, shows it on a 16x2 LCD, blinks an LED, and sends
  one line per event over the serial port (9600 baud) to the NodeMCU:

      PERSON_HAVE_ENTERED COUNT:3
      PERSON_HAVE_EXITED COUNT:2

  The NodeMCU does the Wi-Fi / email part, see ../nodemcu_esp8266/.

  Wiring (change the pins below if yours are different):
    LCD  RS=13  EN=12  D4=11  D5=10  D6=9  D7=8
    IR sensor 1 OUT -> D2, IR sensor 2 OUT -> D3
    Entry LED -> D4, Exit LED -> D5 (through a resistor if the LED has none)
    Uno TX (D1) -> NodeMCU RX through a voltage divider (see docs/wiring.md)

  Heads up: D0/D1 are also the USB serial lines. Unplug the wire from D1
  while uploading, otherwise the upload can fail.
*/

#include <LiquidCrystal.h>

// ---------------------------------------------------------------- settings --
const uint8_t LCD_RS_PIN = 13;
const uint8_t LCD_EN_PIN = 12;
const uint8_t LCD_D4_PIN = 11;
const uint8_t LCD_D5_PIN = 10;
const uint8_t LCD_D6_PIN = 9;
const uint8_t LCD_D7_PIN = 8;

const uint8_t IR_SENSOR_1_PIN = 2;   // the sensor a person reaches first when entering
const uint8_t IR_SENSOR_2_PIN = 3;   // the sensor a person reaches first when leaving

const uint8_t LED_ENTRY_PIN = 4;
const uint8_t LED_EXIT_PIN  = 5;

// Most LM393 IR modules pull OUT low when something is in front of them.
// If your counts never change, try HIGH here.
const uint8_t IR_ACTIVE_STATE = LOW;

const unsigned long UART_BAUD_RATE      = 9600;
const unsigned long DEBOUNCE_MS         = 50;    // ignore flicker shorter than this
const unsigned long SEQUENCE_TIMEOUT_MS = 3000;  // give up if the 2nd sensor never trips
const unsigned long LED_PULSE_MS        = 500;
// -----------------------------------------------------------------------------

LiquidCrystal lcd(LCD_RS_PIN, LCD_EN_PIN, LCD_D4_PIN, LCD_D5_PIN, LCD_D6_PIN, LCD_D7_PIN);

enum SequenceState {
  STATE_IDLE,
  STATE_WAIT_FOR_SENSOR_2,  // sensor 1 tripped first, maybe an entry
  STATE_WAIT_FOR_SENSOR_1,  // sensor 2 tripped first, maybe an exit
  STATE_WAIT_FOR_CLEAR      // counted (or gave up), wait until both beams are free
};

struct DebouncedSensor {
  uint8_t pin;
  uint8_t lastRawState;
  uint8_t stableState;
  unsigned long lastChangeTime;
};

SequenceState currentState = STATE_IDLE;
unsigned long stateStartTime = 0;

DebouncedSensor sensor1 = {IR_SENSOR_1_PIN, !IR_ACTIVE_STATE, !IR_ACTIVE_STATE, 0};
DebouncedSensor sensor2 = {IR_SENSOR_2_PIN, !IR_ACTIVE_STATE, !IR_ACTIVE_STATE, 0};

unsigned int visitorCount = 0;
bool ledIsOn = false;
unsigned long ledOffTime = 0;

// Returns true while the sensor is (stably) blocked.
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

// Writes a line padded to 16 chars so we never need lcd.clear() (which flickers).
void lcdLine(uint8_t row, const char *text) {
  lcd.setCursor(0, row);
  uint8_t i = 0;
  while (text[i] != '\0' && i < 16) {
    lcd.write(text[i]);
    i++;
  }
  while (i < 16) {
    lcd.write(' ');
    i++;
  }
}

void updateLcd(const char *statusLine) {
  char countLine[17];
  snprintf(countLine, sizeof(countLine), "Count: %u", visitorCount);
  lcdLine(0, statusLine);
  lcdLine(1, countLine);
}

void pulseLed(uint8_t pin, unsigned long now) {
  digitalWrite(LED_ENTRY_PIN, pin == LED_ENTRY_PIN ? HIGH : LOW);
  digitalWrite(LED_EXIT_PIN,  pin == LED_EXIT_PIN  ? HIGH : LOW);
  ledIsOn = true;
  ledOffTime = now + LED_PULSE_MS;
}

void sendEvent(const char *eventName) {
  Serial.print(eventName);
  Serial.print(F(" COUNT:"));
  Serial.println(visitorCount);   // newline marks the end of a message
}

void registerEntry(unsigned long now) {
  visitorCount++;
  updateLcd("Status: ENTERED");
  pulseLed(LED_ENTRY_PIN, now);
  sendEvent("PERSON_HAVE_ENTERED");
}

void registerExit(unsigned long now) {
  if (visitorCount > 0) {
    visitorCount--;
  }
  updateLcd("Status: EXITED");
  pulseLed(LED_EXIT_PIN, now);
  sendEvent("PERSON_HAVE_EXITED");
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
  lcdLine(0, "Bi - Directional");
  lcdLine(1, "Visitor Counter");
  delay(1500);

  updateLcd("System Ready");
}

void loop() {
  unsigned long now = millis();

  if (ledIsOn && (long)(now - ledOffTime) >= 0) {
    digitalWrite(LED_ENTRY_PIN, LOW);
    digitalWrite(LED_EXIT_PIN, LOW);
    ledIsOn = false;
  }

  bool s1 = readDebouncedActive(sensor1, now);
  bool s2 = readDebouncedActive(sensor2, now);

  switch (currentState) {
    case STATE_IDLE:
      if (s1 && s2) {
        // Both beams blocked at once (hand over both, sensor knocked...).
        // Can't tell the direction, so ignore it until things clear.
        currentState = STATE_WAIT_FOR_CLEAR;
      } else if (s1) {
        currentState = STATE_WAIT_FOR_SENSOR_2;
        stateStartTime = now;
      } else if (s2) {
        currentState = STATE_WAIT_FOR_SENSOR_1;
        stateStartTime = now;
      }
      break;

    case STATE_WAIT_FOR_SENSOR_2:
      if (s2) {
        registerEntry(now);
        currentState = STATE_WAIT_FOR_CLEAR;
      } else if ((now - stateStartTime) >= SEQUENCE_TIMEOUT_MS) {
        // Someone turned back (or is just standing there). Don't restart the
        // sequence until the beam is free again.
        currentState = s1 ? STATE_WAIT_FOR_CLEAR : STATE_IDLE;
      }
      break;

    case STATE_WAIT_FOR_SENSOR_1:
      if (s1) {
        registerExit(now);
        currentState = STATE_WAIT_FOR_CLEAR;
      } else if ((now - stateStartTime) >= SEQUENCE_TIMEOUT_MS) {
        currentState = s2 ? STATE_WAIT_FOR_CLEAR : STATE_IDLE;
      }
      break;

    case STATE_WAIT_FOR_CLEAR:
      if (!s1 && !s2) {
        currentState = STATE_IDLE;
      }
      break;
  }
}
