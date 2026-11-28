# IR-Based Obstacle Detection with Automated Email Notification

An embedded IoT system that detects obstacles/visitors using two infrared (IR) sensor modules, displays a live bidirectional count on a 16×2 LCD, indicates status with LEDs, and sends automated email alerts over Wi-Fi via a NodeMCU ESP8266.

## Summary

**Problem**

Get a remote notification when an obstacle is detected.

**Built**

IR sensors with an Arduino Uno and a NodeMCU, with status shown on an LCD on a single demo board.

**Outcome**

The NodeMCU sends an email alert over SMTP, so the system can be monitored remotely.

---

## System Architecture

```text
2x IR Sensors ──► Arduino Uno (ATmega328P) ──► 16x2 LCD (JHD 162A) & 2x Status LEDs
                         │
                         │ UART Serial (9600 baud)
                         ▼
               NodeMCU ESP8266 (ESP-12E) ──► Wi-Fi ──► Gmail SMTP Email + ThingSpeak
```

## Working Principle

1. Two active IR sensor modules (IR emitter + photodiode + LM393 comparator) detect obstacles or passersby by sensing reflected infrared light.
2. The **Arduino Uno** processes the sensor signals, updates the bidirectional count, displays `"Bi - Directional Visitor Counter"` and counts on the **16×2 LCD**, and drives two **indicator LEDs**.
3. The Arduino Uno transmits event strings (e.g., `PERSON_HAVE_ENTERED COUNT:3`) over UART serial (`9600` baud) to the **NodeMCU ESP8266**.
4. The NodeMCU connects to Wi-Fi, dispatches an automated email alert via Gmail SMTP (`EMailSender`), and optionally logs data to ThingSpeak.

## Hardware Components

- **Arduino Uno** (ATmega328P)
- **NodeMCU 1.0 (ESP-12E / ESP8266)** with CP2102 USB-UART bridge
- **2× IR Obstacle Sensor Modules** (LM393 comparator + potentiometer)
- **16×2 Alphanumeric LCD** (`JHD 162A`, HD44780-compatible) with contrast potentiometer
- **2× High-Brightness Indicator LEDs**
- **Custom Carrier PCB** with `12V DC` barrel jack, TO-220 linear voltage regulator with heatsink, filter capacitors, power LED, and reset button

> [!NOTE]
> A dedicated circuit diagram image is not included in the repository. See [`PROJECT_MASTER.md`](PROJECT_MASTER.md) for verified PCB markings and remaining hardware uncertainties.

## Software & Dependencies

- **IDE:** Arduino IDE (AVR Boards for Arduino Uno + ESP8266 Board Package for NodeMCU)
- **Arduino Uno Libraries:** `LiquidCrystal` (built-in)
- **NodeMCU Libraries:** `ESP8266WiFi`, `ESP8266WiFiMulti`, `WiFiClientSecure`, `EMailSender`

## Features

- Real-time IR obstacle/visitor detection
- Bidirectional counting displayed on a 16×2 LCD
- Local visual indication via 2 status LEDs
- Automated Gmail SMTP email alerts via NodeMCU ESP8266
- ThingSpeak HTTP data upload helper (`upload()`)

## Project Structure

```text
IR-Based-Obstacle-Detection-with-Email-Notification/
├── README.md
├── PROJECT_MASTER.md           # Authoritative technical documentation
├── AGENTS.md                   # Permanent maintenance rules for AI agents
├── .gitignore
├── docs/
│   ├── abstract/
│   │   └── abstract.txt            # Original project abstract
│   ├── images/
│   │   ├── setup.jpg               # Hardware assembly
│   │   ├── working1.jpg            # Powered demo (LCD & IR sensors)
│   │   └── working2.jpg            # Sanitized email alert proof
│   ├── report/
│   │   └── project_report.docx     # Sanitized original diploma project report
│   └── video/
│       └── video.txt               # Demo video link
├── src/
│   ├── arduino_uno/
│   │   └── arduino_uno.ino         # NEW IMPLEMENTATION: IR sequence, LCD, LEDs, UART
│   ├── nodemcu/
│   │   └── nodemcu_esp8266.ino     # Recovered & corrected NodeMCU ESP8266 firmware
│   └── secrets.example.h           # Credential template (copy to nodemcu/secrets.h)
```

## Setup & Configuration

1. Install **Arduino IDE**, the **Arduino AVR Boards** package (`Arduino Uno`), and the **ESP8266 Board Package** (`NodeMCU 1.0 (ESP-12E Module)`).
2. Install the `EMailSender` library in Arduino IDE.
3. Copy [`src/secrets.example.h`](src/secrets.example.h) to `src/nodemcu/secrets.h` (gitignored) and enter your Wi-Fi SSID/password, sender Gmail + Google App Password, recipient email, and ThingSpeak Write API key.
4. Open [`src/arduino_uno/arduino_uno.ino`](src/arduino_uno/arduino_uno.ino) in Arduino IDE and upload to **Arduino Uno**.
5. Open [`code/nodemcu/nodemcu_esp8266.ino`](code/nodemcu/nodemcu_esp8266.ino) in Arduino IDE and upload at `9600` baud to **NodeMCU 1.0 (ESP-12E Module)**.

## Project Images

![Hardware Setup](docs/images/setup.jpg)
![Working LCD and Sensors](images/working1.jpg)
![Email Alert Notification](images/working2.jpg)

## Original Project Materials

- **Master Technical Reference:** [`PROJECT_MASTER.md`](PROJECT_MASTER.md)
- **Original Abstract:** [`abstract/abstract.txt`](abstract/abstract.txt)
- **Project Report:** [`report/project_report.docx`](report/project_report.docx)
- **Demo Video Link:** [`video/video.txt`](video/video.txt)

## Known Limitations

- **Replacement Arduino Uno Firmware:** The original Arduino Uno `.ino` was missing from the repository; [`code/arduino_uno/arduino_uno.ino`](code/arduino_uno/arduino_uno.ino) is a **new implementation** (compilation and hardware pin mappings verified by the project owner).
- **Missing Circuit Diagram:** A schematic/circuit diagram image is not present in the repository.
- **UART Level Shifting:** Arduino Uno operates at 5V logic while NodeMCU ESP8266 GPIO pins are 3.3V-tolerant only; ensure a voltage divider or logic level shifter is used on Uno TX → NodeMCU RX with a common ground.
- **Validation Scope:** Both firmware builds, pin mappings, and physical hardware checks were confirmed by the project owner; automated CI compilation is not configured in this repository.
