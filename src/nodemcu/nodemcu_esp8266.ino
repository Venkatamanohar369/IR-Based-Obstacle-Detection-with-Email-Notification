// ============================================================================
// RECOVERED & CORRECTED NODEMCU (ESP8266) FIRMWARE
// ============================================================================
// Provenance: Recovered from `report/project_report.docx` (Appendix) and
//   updated with credential externalization (`secrets.h`), non-blocking
//   newline-delimited UART parsing, Wi-Fi reconnect guard, HTTP path fixes,
//   and re-enabled `gmail()` notifications.
//
// Configuration:
//   Copy `../secrets.example.h` to `secrets.h` inside `code/nodemcu/`
//   and enter your Wi-Fi, Gmail App Password, and ThingSpeak credentials.
// ============================================================================

#include <string.h>
#include <WiFiClientSecure.h>   // HTTPS/TLS client for SMTP
#include <ESP8266WiFi.h>        // ESP8266 Wi-Fi library
#include <ESP8266WiFiMulti.h>   // Multi-AP Wi-Fi helper
#include "Arduino.h"
#include <EMailSender.h>        // Gmail SMTP email sender library
#include "secrets.h"            // Local credentials (copy from ../secrets.example.h)

ESP8266WiFiMulti wifiMulti;
WiFiClient client;

const unsigned long UART_BAUD_RATE = 9600;
const size_t SERIAL_BUF_SIZE = 96;
char serialBuf[SERIAL_BUF_SIZE];
size_t serialIdx = 0;

String lastProcessedEvent = "";

EMailSender emailSend(SENDER_EMAIL, SENDER_APP_PASS);

bool ensureWiFiConnected()
{
  if (WiFi.status() == WL_CONNECTED)
  {
    return true;
  }
  Serial.println("Wi-Fi disconnected. Attempting reconnect...");
  if (wifiMulti.run() == WL_CONNECTED)
  {
    Serial.print("Reconnected. IP: ");
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println("Wi-Fi reconnect failed.");
  return false;
}

String extractCountValue(const String& eventLine)
{
  int idx = eventLine.indexOf("COUNT:");
  if (idx >= 0)
  {
    String val = eventLine.substring(idx + 6);
    val.trim();
    return val;
  }
  return "0";
}

void gmail(const String& eventLine)
{
  if (!ensureWiFiConnected())
  {
    Serial.println("Skipping email: Wi-Fi unavailable.");
    return;
  }

  String eventType = "OBSTACLE_EVENT";
  if (eventLine.indexOf("ENTERED") >= 0)
  {
    eventType = "ENTRY";
  }
  else if (eventLine.indexOf("EXITED") >= 0)
  {
    eventType = "EXIT";
  }
  String countVal = extractCountValue(eventLine);

  EMailSender::EMailMessage message;
  message.subject = "This is an email from hardware system : " + eventLine;
  message.message = "Obstacle/Visitor Alert\nEvent: " + eventType +
                    "\nVisitor Count: " + countVal +
                    "\nRaw Payload: " + eventLine;

  EMailSender::Response resp = emailSend.send(RECIPIENT_EMAIL, message);
  Serial.println("Email sending status:");
  Serial.println(resp.status);
  Serial.println(resp.code);
  Serial.println(resp.desc);
}

void upload(const String& countVal)
{
  if (!ensureWiFiConnected())
  {
    return;
  }

  const char* server4 = "api.thingspeak.com";
  String getStr4 = String("/update?api_key=") + THINGSPEAK_WRITE_API_KEY + "&field1=" + countVal;

  if (client.connect(server4, 80))
  {
    client.print("GET " + getStr4 + " HTTP/1.1\r\n");
    client.print("Host: api.thingspeak.com\r\n");
    client.print("Connection: close\r\n\r\n");
  }
  client.stop();
}

void handleSerialLine(String line)
{
  line.trim();
  if (line.length() == 0)
  {
    return;
  }

  // Avoid repeatedly sending identical consecutive events
  if (line == lastProcessedEvent)
  {
    return;
  }
  lastProcessedEvent = line;

  Serial.print("Received UART event: ");
  Serial.println(line);

  String countVal = extractCountValue(line);
  upload(countVal);
  gmail(line);
}

void setup()
{
  Serial.begin(UART_BAUD_RATE);
  delay(10);

  wifiMulti.addAP(WIFI_SSID_1, WIFI_PASSWORD_1);

  Serial.println("Connecting to Wi-Fi...");
  unsigned long startAttempt = millis();
  while (wifiMulti.run() != WL_CONNECTED && (millis() - startAttempt) < 15000UL)
  {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.print("Connected to ");
    Serial.println(WiFi.SSID());
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  }
  else
  {
    Serial.println("Initial Wi-Fi connection timed out; will retry on events.");
  }
}

void loop()
{
  while (Serial.available() > 0)
  {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (serialIdx > 0)
      {
        serialBuf[serialIdx] = '\0';
        handleSerialLine(String(serialBuf));
        serialIdx = 0;
      }
    }
    else if (serialIdx < SERIAL_BUF_SIZE - 1)
    {
      serialBuf[serialIdx++] = c;
    }
  }
}
