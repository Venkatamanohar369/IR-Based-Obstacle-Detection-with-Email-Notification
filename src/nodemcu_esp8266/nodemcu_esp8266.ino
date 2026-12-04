/*
  Bi-directional visitor counter - NodeMCU (ESP8266) side

  Listens on the serial port for lines coming from the Arduino Uno, like

      PERSON_HAVE_ENTERED COUNT:3
      PERSON_HAVE_EXITED COUNT:2

  and for each event it
    - sends an email through Gmail SMTP, and
    - (optionally) pushes the count to a ThingSpeak channel.

  Setup:
    1. Copy secrets.example.h to secrets.h (same folder) and fill it in.
    2. Board: "NodeMCU 1.0 (ESP-12E Module)", library: EMailSender.
    3. The Uno's TX wire goes to the NodeMCU RX pin through a voltage divider
       (docs/wiring.md). Unplug that wire while uploading, because RX is also
       the USB upload line.

  Debug messages come out on the same serial port, so open the Serial Monitor
  at 9600 baud (same speed as the link to the Uno) to watch what's happening.
*/

#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <EMailSender.h>

#if __has_include("secrets.h")
  #include "secrets.h"
#else
  #error "secrets.h not found. Copy secrets.example.h to secrets.h in this folder and fill it in."
#endif

// ---------------------------------------------------------------- settings --
const unsigned long UART_BAUD_RATE = 9600;   // must match the Uno sketch
const size_t        LINE_BUF_SIZE  = 96;

#ifndef EMAIL_MIN_INTERVAL_MS
#define EMAIL_MIN_INTERVAL_MS 10000UL        // Gmail doesn't like email floods
#endif
const unsigned long THINGSPEAK_MIN_INTERVAL_MS = 16000UL;  // free plan: 1 update / 15 s
const unsigned long WIFI_FIRST_TRY_MS          = 15000UL;
const unsigned long WIFI_RETRY_GAP_MS          = 10000UL;
// -----------------------------------------------------------------------------

ESP8266WiFiMulti wifiMulti;
EMailSender emailSend(SENDER_EMAIL, SENDER_APP_PASS);

char lineBuf[LINE_BUF_SIZE];
size_t lineLen = 0;

bool emailEnabled = true;
bool thingspeakEnabled = true;

// Latest event waiting to be emailed / uploaded.
struct Event {
  bool isEntry;
  long count;
};

bool emailPending = false;
Event emailEvent = {true, 0};
unsigned int emailMerged = 0;        // how many earlier events got folded into this email
unsigned long lastEmailAt = 0;
bool emailEverSent = false;

bool uploadPending = false;
long uploadCount = 0;
unsigned long lastUploadAt = 0;
bool uploadEverSent = false;

unsigned long lastWifiTryAt = 0;

// A value still starting with '<' is the untouched placeholder from secrets.example.h.
bool isPlaceholder(const char *s) {
  return s == nullptr || s[0] == '\0' || s[0] == '<';
}

bool ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }
  if (lastWifiTryAt != 0 && (millis() - lastWifiTryAt) < WIFI_RETRY_GAP_MS) {
    return false;   // tried recently, don't hammer the router
  }
  lastWifiTryAt = millis();
  Serial.println(F("Wi-Fi is down, reconnecting..."));
  if (wifiMulti.run(5000) == WL_CONNECTED) {
    Serial.print(F("Back online, IP: "));
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println(F("Reconnect failed, will try again later."));
  return false;
}

// Turns "PERSON_HAVE_ENTERED COUNT:3" into an Event. Returns false for anything else
// (boot garbage, half-received lines, ...).
bool parseEvent(const String &line, Event &out) {
  if (line.startsWith("PERSON_HAVE_ENTERED")) {
    out.isEntry = true;
  } else if (line.startsWith("PERSON_HAVE_EXITED")) {
    out.isEntry = false;
  } else {
    return false;
  }

  int idx = line.indexOf("COUNT:");
  if (idx < 0) {
    return false;
  }
  String num = line.substring(idx + 6);
  num.trim();
  if (num.length() == 0) {
    return false;
  }
  for (unsigned int i = 0; i < num.length(); i++) {
    if (!isDigit(num[i])) {
      return false;
    }
  }
  out.count = num.toInt();
  return true;
}

void sendEmail(const Event &ev, unsigned int merged) {
  if (!ensureWiFi()) {
    Serial.println(F("No Wi-Fi, email skipped."));
    return;
  }

  const char *what = ev.isEntry ? "entered" : "exited";

  EMailSender::EMailMessage message;
  message.subject = String("[Visitor Counter] Someone ") + what + " (count: " + ev.count + ")";
  message.message = String("Visitor counter alert\n\n") +
                    "Event : someone " + what + "\n" +
                    "Count : " + ev.count + "\n";
  if (merged > 0) {
    message.message += String("\n") + merged + " earlier event(s) happened in the last few seconds and were merged into this email.\n";
  }

  EMailSender::Response resp = emailSend.send(RECIPIENT_EMAIL, message);
  Serial.print(F("Email: "));
  Serial.print(resp.status ? F("sent") : F("FAILED"));
  Serial.print(F(" - "));
  Serial.print(resp.code);
  Serial.print(F(" "));
  Serial.println(resp.desc);
}

void uploadToThingSpeak(long count) {
  if (!ensureWiFi()) {
    return;
  }

  WiFiClient client;
  client.setTimeout(3000);
  if (!client.connect("api.thingspeak.com", 80)) {
    Serial.println(F("ThingSpeak: could not connect."));
    return;
  }

  client.print(String("GET /update?api_key=") + THINGSPEAK_WRITE_API_KEY + "&field1=" + count + " HTTP/1.1\r\n");
  client.print("Host: api.thingspeak.com\r\n");
  client.print("Connection: close\r\n\r\n");

  // First line is the HTTP status, e.g. "HTTP/1.1 200 OK".
  String status = client.readStringUntil('\n');
  status.trim();
  Serial.print(F("ThingSpeak: "));
  Serial.println(status.length() ? status : String("no answer"));
  client.stop();
}

void handleLine(const char *raw) {
  String line(raw);
  line.trim();
  if (line.length() == 0) {
    return;
  }

  Event ev;
  if (!parseEvent(line, ev)) {
    Serial.print(F("Ignored: "));
    Serial.println(line);
    return;
  }

  Serial.print(F("Event: "));
  Serial.println(line);

  if (emailEnabled) {
    if (emailPending) {
      emailMerged++;      // an older event was still waiting, fold it in
    }
    emailEvent = ev;
    emailPending = true;
  }
  if (thingspeakEnabled) {
    uploadCount = ev.count;   // only the newest count matters for the chart
    uploadPending = true;
  }
}

void serviceQueues() {
  unsigned long now = millis();

  if (emailPending && (!emailEverSent || (now - lastEmailAt) >= EMAIL_MIN_INTERVAL_MS)) {
    Event ev = emailEvent;
    unsigned int merged = emailMerged;
    emailPending = false;
    emailMerged = 0;
    sendEmail(ev, merged);
    lastEmailAt = millis();
    emailEverSent = true;
  }

  now = millis();
  if (uploadPending && (!uploadEverSent || (now - lastUploadAt) >= THINGSPEAK_MIN_INTERVAL_MS)) {
    uploadPending = false;
    uploadToThingSpeak(uploadCount);
    lastUploadAt = millis();
    uploadEverSent = true;
  }
}

void readSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineLen > 0) {
        lineBuf[lineLen] = '\0';
        handleLine(lineBuf);
        lineLen = 0;
      }
    } else if (lineLen < LINE_BUF_SIZE - 1) {
      lineBuf[lineLen++] = c;
    }
    // too long for the buffer: drop the extra chars, the newline will reset us
  }
}

void setup() {
  Serial.setRxBufferSize(512);   // sending an email takes seconds; keep events that arrive meanwhile
  Serial.begin(UART_BAUD_RATE);
  delay(10);
  Serial.println();
  Serial.println(F("Visitor counter - NodeMCU starting"));

  if (isPlaceholder(SENDER_EMAIL) || isPlaceholder(SENDER_APP_PASS) || isPlaceholder(RECIPIENT_EMAIL)) {
    emailEnabled = false;
    Serial.println(F("Email details not filled in secrets.h, email is OFF."));
  }
  if (isPlaceholder(THINGSPEAK_WRITE_API_KEY)) {
    thingspeakEnabled = false;
    Serial.println(F("No ThingSpeak key, cloud logging is OFF."));
  }

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  wifiMulti.addAP(WIFI_SSID_1, WIFI_PASSWORD_1);

  Serial.println(F("Connecting to Wi-Fi..."));
  unsigned long start = millis();
  while (wifiMulti.run() != WL_CONNECTED && (millis() - start) < WIFI_FIRST_TRY_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("Connected to "));
    Serial.print(WiFi.SSID());
    Serial.print(F(", IP "));
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("Not connected yet, will keep retrying when an event comes in."));
  }
}

void loop() {
  readSerial();
  serviceQueues();
}
