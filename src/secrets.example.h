// Configuration Template for NodeMCU ESP8266 Firmware
// Copy this file to `secrets.h` (which is gitignored) and fill in your own credentials.

#ifndef SECRETS_H
#define SECRETS_H

// Wi-Fi Credentials
#define WIFI_SSID_1      "<YOUR_WIFI_SSID>"
#define WIFI_PASSWORD_1  "<YOUR_WIFI_PASSWORD>"

// Gmail SMTP Credentials (use a Google App Password, not your account password)
#define SENDER_EMAIL     "<YOUR_SENDER_EMAIL@gmail.com>"
#define SENDER_APP_PASS  "<YOUR_16_CHAR_APP_PASSWORD>"
#define RECIPIENT_EMAIL  "<YOUR_RECIPIENT_EMAIL@gmail.com>"

// ThingSpeak API Configuration (optional cloud logging)
#define THINGSPEAK_WRITE_API_KEY "<YOUR_THINGSPEAK_WRITE_API_KEY>"
#define THINGSPEAK_CHANNEL_ID    "<YOUR_THINGSPEAK_CHANNEL_ID>"

#endif // SECRETS_H
