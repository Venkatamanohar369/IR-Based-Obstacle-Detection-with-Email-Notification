# PROJECT_MASTER.md — IR-Based Obstacle Detection with Automated Email Notification

> **Document Purpose:** This is the canonical, single-source-of-truth engineering reference for the **IR-Based Obstacle Detection with Automated Email Notification** project. It documents both the **original historical implementation** (verified from the original abstract, diploma project report, hardware photographs, and demo video reference) and **repository-level improvements** (documentation, `.gitignore`, and credential-safe templates).

---

## 1. Project Identity

| Field | Value |
| :--- | :--- |
| **Project Name** | IR-Based Obstacle Detection with Automated Email Notification |
| **Display / Functional Title** | Bi-Directional Visitor Counter with Automated Email Notification |
| **Author** | Goplar Venkata Manohar (`22233-EC-026`) |
| **Academic Institution** | Department of Electronics and Communication Engineering (ECE), Mahaveer Institute of Science & Technology (MIST), Hyderabad, India |
| **Academic Year** | 2024–2025 (Diploma in ECE) |
| **Project Guide** | Mrs. Amreen Fatima (Assistant Professor, ECE) |
| **Primary Microcontrollers** | Arduino Uno (ATmega328P) + NodeMCU 1.0 (ESP-12E / ESP8266) |
| **Primary Repository** | `IR-Based-Obstacle-Detection-with-Email-Notification` |

---

## 2. Abstract and Problem Statement

### Problem Statement
Manual monitoring of entry/exit points, restricted areas, or industrial zones is error-prone and cannot provide immediate remote awareness when physical presence is not feasible. A low-cost, real-time system is needed to detect obstacles/visitors, maintain a local count, provide immediate visual feedback, and dispatch automated remote alerts.

### Original Abstract Summary
Per [`abstract/abstract.txt`](abstract/abstract.txt), the system uses an infrared (IR) sensor module to detect obstacles via reflected infrared light. An Arduino Uno processes the detection signal and communicates with a Wi-Fi module to send automated email notifications to a predefined email address.

> [!NOTE]
> **Historical Discrepancy:** While [`abstract/abstract.txt`](abstract/abstract.txt) mentions *"ESP8266 or ESP32"* generically and the [`report/project_report.docx`](report/project_report.docx) abstract mentions a *"relay module"*, visual inspection of [`images/setup.jpg`](images/setup.jpg), [`images/working1.jpg`](images/working1.jpg), and the NodeMCU firmware in the report's Appendix confirms the actual built hardware uses a **NodeMCU ESP8266 (ESP-12E)** and **two indicator LEDs** (no relay module is present in the physical build).

---

## 3. Project Objectives

1. Detect obstacles/visitors in real time using active IR emitter-receiver sensor modules.
2. Track bidirectional movement (entry/exit) and maintain a live visitor/obstacle count.
3. Display system status and count locally on a 16x2 alphanumeric LCD (`JHD 162A`).
4. Provide local visual threshold/status indication via two high-brightness LEDs.
5. Transmit event messages from the Arduino Uno to a NodeMCU ESP8266 over UART serial.
6. Dispatch automated email notifications via Gmail SMTP (`EMailSender` library) and optionally log data to ThingSpeak.

---

## 4. Original Project Background

This project was developed as a Diploma final-year ECE project (2024–2025) at Mahaveer Institute of Science & Technology. The physical prototype was assembled on a custom single-sided green PCB mounted on a wooden/MDF base, as documented in [`images/setup.jpg`](images/setup.jpg) and [`images/working1.jpg`](images/working1.jpg). A working demonstration showing Gmail notifications arriving on a smartphone is captured in [`images/working2.jpg`](images/working2.jpg) and referenced by the YouTube Shorts link in [`video/video.txt`](video/video.txt).

---

## 5. Complete Hardware Inventory

Verified from [`images/setup.jpg`](images/setup.jpg), [`images/working1.jpg`](images/working1.jpg), [`abstract/abstract.txt`](abstract/abstract.txt), [`README.md`](README.md), and [`report/project_report.docx`](report/project_report.docx):

| Component | Quantity | Verified Model / Details | Verification Source |
| :--- | :---: | :--- | :--- |
| **Arduino Uno** | 1 | ATmega328P-based development board (blue PCB, mounted on custom carrier PCB) | `setup.jpg`, `report/project_report.docx` |
| **NodeMCU Wi-Fi Module** | 1 | **NodeMCU 1.0 (ESP-12E / ESP8266)** with CP2102 USB-UART bridge | `setup.jpg` (label), `report` Sec. 4.2.4 |
| **IR Sensor Modules** | 2 | Active IR emitter + photodiode modules with LM393 comparator & trim pot (`OUT`, `GND`, `VCC`) | `setup.jpg`, `working1.jpg` |
| **16x2 Alphanumeric LCD** | 1 | **JHD 162A** (HD44780-compatible, 16-pin, with blue contrast potentiometer) | `setup.jpg`, `working1.jpg` |
| **Indicator LEDs** | 2 | Large clear/white high-brightness LEDs on 2-pin JST connectors | `setup.jpg`, `working1.jpg` |
| **Custom Carrier PCB** | 1 | Single-sided green PCB with pin headers, `RST` button, `12V DC` barrel jack, power LED | `setup.jpg` |
| **Power Supply / Regulation** | 1 | `12V DC` barrel jack input, TO-220 linear voltage regulator (likely 7805, exact marking obscured by black heatsink), electrolytic filter capacitors, protection diode | `setup.jpg`, `report` Sec. 2.4 |
| **Interconnects** | Set | 2-pin and 3-pin JST-style cable harnesses + jumper wires | `setup.jpg` |

---

## 6. Software and Development Environment

- **IDE:** Arduino IDE (verified in `abstract/abstract.txt` and `report/project_report.docx` Chapter 5).
- **Target Boards:**
  - `Arduino Uno` (AVR ATmega328P)
  - `NodeMCU 1.0 (ESP-12E Module)` (ESP8266, 80 MHz, 4 MB Flash, CP2102 USB-to-TTL driver, 9600 baud).
- **NodeMCU Libraries (from `report/project_report.docx` Appendix):**
  - `ESP8266WiFi.h`
  - `ESP8266WiFiMulti.h`
  - `WiFiClientSecure.h`
  - `EMailSender.h` (for Gmail SMTP delivery)
  - `Arduino.h`, `string.h`
- **Arduino Uno Libraries:**
  - `LiquidCrystal.h` (standard, inferred from 16x2 HD44780 LCD usage; exact Arduino Uno `.ino` is **UNKNOWN / MISSING** from repository).

---

## 7. System Architecture

```text
+-------------------+       +-------------------+       +-------------------+
|  IR Sensor 1 (IN) |------>|                   |------>| 16x2 LCD (JHD162A)|
+-------------------+       |    Arduino Uno    |       +-------------------+
                            |   (ATmega328P)    |
+-------------------+       |  - Count Logic    |       +-------------------+
| IR Sensor 2 (OUT) |------>|  - LCD / LED Ctrl |------>|  2x Status LEDs   |
+-------------------+       +-------------------+       +-------------------+
                                      |
                                      | UART Serial (9600 baud)
                                      v
                            +-------------------+       +-------------------+
                            |  NodeMCU ESP8266  |------>|   Gmail SMTP      |
                            |    (ESP-12E)      |       | (Email Alerts)    |
                            +-------------------+       +-------------------+
                                      |
                                      | Wi-Fi (HTTP GET)
                                      v
                            +-------------------+
                            | ThingSpeak Cloud  |
                            | (Optional Log)    |
                            +-------------------+
```

---

## 8. Working Principle of IR Obstacle Detection

Each IR sensor module contains an IR emitter LED and an IR receiver photodiode paired with an LM393 comparator and an onboard potentiometer:
1. The IR LED continuously emits infrared light.
2. When an object/person enters the detection zone, infrared light reflects back onto the photodiode.
3. The LM393 comparator compares the photodiode voltage against the potentiometer-adjusted reference threshold.
4. When the threshold is crossed, the module's digital `OUT` pin switches state and the onboard detection LED illuminates (observed in [`images/working1.jpg`](images/working1.jpg)).

---

## 9. Arduino Uno Responsibilities

1. Poll the two IR sensor digital outputs to detect entry/exit sequences.
2. Maintain the bidirectional visitor/obstacle count.
3. Drive the `JHD 162A` 16x2 LCD (observed displaying `"Bi - Directional"` / `"Visitor Counter"` in [`images/working1.jpg`](images/working1.jpg)).
4. Control the two external status/threshold LEDs.
5. Format event strings (e.g., `"PERSON_HAVE_ENTERED COUNT:3"`, observed in [`images/working2.jpg`](images/working2.jpg)) and transmit them over UART serial to the NodeMCU.

---

## 10. NodeMCU Responsibilities

Verified from the Appendix sketch in [`report/project_report.docx`](report/project_report.docx):
1. Connect to Wi-Fi using `ESP8266WiFiMulti` across configured access points.
2. Listen on `Serial` at `9600` baud for incoming event strings from the Arduino Uno (`Serial.readString()`).
3. Dispatch automated emails via `EMailSender` (Gmail SMTP) using the received string in both subject and body:
   - `"This is an email from hardware system : " + data1`
4. Optionally upload `data1` to ThingSpeak (`api.thingspeak.com/update`) or read commands (`readdata()`).

---

## 11. Arduino-to-NodeMCU Communication

- **Interface:** Asynchronous UART Serial (`Serial.begin(9600)` on NodeMCU).
- **Protocol:** Plain-text ASCII strings terminated/delimited by `Serial.readString()` timeout (default 1000 ms) plus `delay(1000)` in `loop()`.
- **Observed Payload Format** (from [`images/working2.jpg`](images/working2.jpg)):
  `PERSON_HAVE_ENTERED COUNT:3`
- **Known Behavioral Quirk:** Because `Serial.readString()` reads all buffered bytes until timeout, two rapid events arriving within the read window concatenate into a single `data1` string (visible in `working2.jpg`: `PERSON_HAVE_ENTERED COUNT:3PERSON_HAVE_ENTERED COUNT:4`).

---

## 12. Email Notification Workflow

1. Obstacle/person triggers IR sensor sequence on Arduino Uno.
2. Arduino Uno updates count and sends event string over UART to NodeMCU.
3. NodeMCU reads `data1 = Serial.readString()`.
4. `gmail()` constructs `EMailSender::EMailMessage` with subject and body `"This is an email from hardware system : " + data1`.
5. `emailSend.send(recipient, message)` transmits the email via Gmail SMTP using an App Password.
6. Delivery status (`resp.status`, `resp.code`, `resp.desc`) is printed to `Serial`.

---

## 13. GPIO and Pin Mapping

> [!IMPORTANT]
> Because the Arduino Uno `.ino` source file and the referenced `circuit/circuit_diagram.png` are missing from the repository, exact GPIO pin assignments are partially **UNKNOWN**. Only markings physically visible on the custom PCB in [`images/setup.jpg`](images/setup.jpg) are listed below.

| Subsystem | Observed PCB Silkscreen / Reference | Verified Assignment |
| :--- | :--- | :--- |
| **16x2 LCD (`JHD 162A`)** | PCB header labels: `8-13n`, `9-12n`, `10-11n`, `11-10n`, `12-9n`, `13-8n` | Digital pins `8–13` (exact RS/E/D4–D7 mapping **UNKNOWN** without Uno `.ino`) |
| **IR Sensors (x2)** | PCB labels near headers: `A3-A2n`, `2-A3n` (partially obscured) | **UNKNOWN** (exact pin numbers unverified) |
| **Indicator LEDs (x2)** | 2-pin JST connectors on custom PCB | **UNKNOWN** (exact pin numbers unverified) |
| **NodeMCU UART** | NodeMCU `Serial.begin(9600)` (`UART0`: `RXD0`/`GPIO3`, `TXD0`/`GPIO1`) | **UNKNOWN** whether a 5V-to-3.3V level shifter/divider is used |

---

## 14. Complete Wiring Information

- **IR Sensors:** 3-pin cables (`VCC`, `GND`, `OUT`) routed from each sensor module to 3-pin headers on the custom green PCB.
- **Indicator LEDs:** 2-pin JST cables routed from the two LEDs to 2-pin headers on the custom PCB.
- **16x2 LCD:** 16-pin header soldered directly to the custom PCB alongside a contrast trim potentiometer.
- **NodeMCU:** Connected to the custom PCB via a multi-wire harness (power + serial TX/RX). Exact wire-by-wire pinout is **UNKNOWN**.
- **Voltage-Level Compatibility (5V vs 3.3V):** The Arduino Uno operates at **5V** logic while the NodeMCU ESP8266 GPIO/UART pins are **3.3V**. Whether a resistive voltage divider or bidirectional logic level shifter is present on the custom PCB between Arduino Uno TX and NodeMCU RX (`GPIO3`) is **UNVERIFIED**; if absent, adding a 1kΩ/2kΩ voltage divider or 3.3V level shifter is recommended to protect the ESP8266 RX pin.

---

## 15. Power Distribution

- **External Input:** `12V DC` barrel jack on the custom green PCB ([`images/setup.jpg`](images/setup.jpg)).
- **Regulation & Filtering:** Electrolytic filter capacitors, protection diode, and a TO-220 linear voltage regulator mounted to a black heatsink (report Section 2.4 describes `7805` / `7812` regulators; exact regulator part number on the PCB is **UNKNOWN** due to heatsink obstruction).
- **Power Indicator:** Red LED on the custom PCB.
- **Reset:** Tactile `RST` push-button on the custom PCB.

---

## 16. Firmware Architecture

- **Arduino Uno Firmware:** **NEW IMPLEMENTATION** ([`code/arduino_uno/arduino_uno.ino`](code/arduino_uno/arduino_uno.ino)). Original `.ino` was missing; this replacement implements:
  - `setup()`: Initializes `Serial` (`9600` baud), sensor/LED pins, and `LiquidCrystal` (`16x2`), displaying `"Bi - Directional"` / `"Visitor Counter"` then `"System Ready"`.
  - `loop()`: Non-blocking `millis()`-debounced polling of 2 IR sensors (`DEBOUNCE_MS = 50`), a 4-state directional sequence machine (`STATE_IDLE`, `STATE_WAIT_FOR_SENSOR_2`, `STATE_WAIT_FOR_SENSOR_1`, `STATE_WAIT_FOR_CLEAR`, `SEQUENCE_TIMEOUT_MS = 3000`), non-negative `visitorCount`, LCD/LED updates, and newline-delimited UART output (`PERSON_HAVE_ENTERED COUNT:<N>\n` / `PERSON_HAVE_EXITED COUNT:<N>\n`).
- **NodeMCU ESP8266 Firmware:** **RECOVERED & CORRECTED** ([`code/nodemcu/nodemcu_esp8266.ino`](code/nodemcu/nodemcu_esp8266.ino)), originally from `report/project_report.docx` Appendix. Consists of:
  - `setup()`: Initializes `Serial` (`9600` baud), registers `WIFI_SSID_1`/`WIFI_PASSWORD_1` from `secrets.h`, and attempts Wi-Fi connection with a 15-second timeout guard.
  - `loop()`: Non-blocking newline-delimited serial reader (`serialBuf`, 96 bytes) calling `handleSerialLine()`.
  - `handleSerialLine()`: Trims line, skips consecutive duplicate events, extracts `COUNT:<N>`, calls `upload(countVal)` and `gmail(line)`.
  - `ensureWiFiConnected()`: Checks `WiFi.status() == WL_CONNECTED` and attempts `wifiMulti.run()` reconnect before HTTP/SMTP calls so failures do not crash the loop.

---

## 17. Source-Code File Explanations

| File | Status | Explanation |
| :--- | :--- | :--- |
| [`code/arduino_uno/arduino_uno.ino`](code/arduino_uno/arduino_uno.ino) | **New Implementation (Replacement)** | Newly generated ATmega328P firmware replacing the missing original Uno sketch. Uses **PROPOSED DEFAULT** pin assignments (`LCD`: `13,12,11,10,9,8`; `IR1/2`: `2,3`; `LED1/2`: `4,5`) and configurable `IR_ACTIVE_STATE = LOW`. |
| [`code/nodemcu/nodemcu_esp8266.ino`](code/nodemcu/nodemcu_esp8266.ino) | **Recovered & Corrected Original Firmware** | **Verified Original Implementation** (matching `report/project_report.docx` Appendix) with **Corrected Implementation** updates: wired to `#include "secrets.h"`, non-blocking `\n`-delimited UART parsing, duplicate-event guard, Wi-Fi reconnect guard, `ENTRY`/`EXIT` + `COUNT` email formatting, re-enabled `gmail()`, and ThingSpeak HTTP path/Host fixes. |
| `report/project_report.docx` (Appendix) | **Sanitized Original Project Report** | Contains the original NodeMCU ESP8266 sketch snapshot in its Appendix; all hardcoded credentials in `word/document.xml` (including split XML runs) have been replaced with redacted placeholders. |
| [`code/secrets.example.h`](code/secrets.example.h) | **Configuration Template** | Credential-free template matching all macros used in `nodemcu_esp8266.ino`. |

---

## 18. Email Configuration and Setup

1. Enable 2-Step Verification on the sender Google account and generate a 16-character **Google App Password**.
2. Install the `EMailSender` library in Arduino IDE.
3. Copy [`code/secrets.example.h`](code/secrets.example.h) to `code/nodemcu/secrets.h` (gitignored) and populate:
   - `WIFI_SSID_1`, `WIFI_PASSWORD_1`
   - `SENDER_EMAIL`, `SENDER_APP_PASS`, `RECIPIENT_EMAIL`
   - `THINGSPEAK_WRITE_API_KEY` (if using ThingSpeak)
4. **Security Warning:** Never hardcode real credentials in `.ino` files or commit `secrets.h`.

---

## 19. Installation and Execution Instructions

1. Install **Arduino IDE** (or Arduino CLI).
2. Install **ESP8266 Board Package** via Boards Manager and **CP2102 USB-to-UART driver** (if not already installed on Windows).
3. Install required libraries: `EMailSender` (and `LiquidCrystal` for Arduino Uno).
4. Select `NodeMCU 1.0 (ESP-12E Module)` at `9600` baud and upload the NodeMCU firmware (with `secrets.h`).
5. Upload the Arduino Uno firmware (once recovered/recreated) to `Arduino Uno`.
6. Power the custom PCB via `12V DC` barrel jack and monitor Serial / LCD / Gmail inbox.

---

## 20. Actual Implemented Features

Verified from [`images/working1.jpg`](images/working1.jpg), [`images/working2.jpg`](images/working2.jpg), and [`report/project_report.docx`](report/project_report.docx):
- Real-time obstacle/visitor detection using 2 IR sensor modules.
- Bidirectional visitor counting displayed on a 16x2 `JHD 162A` LCD (`"Bi - Directional Visitor Counter"`).
- Local visual indication via 2 external LEDs.
- UART serial communication between Arduino Uno and NodeMCU ESP8266.
- Automated Gmail email notifications (`"This is an email from hardware system : PERSON_HAVE_ENTERED COUNT:..."`).
- ThingSpeak cloud upload/read helper functions in NodeMCU firmware.

---

## 21. Future Improvements

- Recover or cleanly re-implement and commit the missing Arduino Uno `.ino` firmware.
- Add `circuit/circuit_diagram.png` (currently referenced by `README.md` but missing).
- Add a voltage divider / level shifter on the 5V Arduino TX -> 3.3V NodeMCU RX line if not already present.
- Replace blocking `Serial.readString()` + `delay(1000)` with newline-delimited (`\n`) non-blocking serial parsing to prevent concatenated email messages.
- Migrate hardcoded credentials in `project_report.docx` Appendix examples to `secrets.h` in any future firmware release.

---

## 22. Testing and Validation

- **Historical Physical Validation (from original media):**
  - [`images/working1.jpg`](images/working1.jpg): Hardware powered on, both IR sensor LEDs active, LCD displaying `"Bi - Directional Visitor Counter"`.
  - [`images/working2.jpg`](images/working2.jpg): Smartphone Gmail inbox showing received alerts (`COUNT:3`, `COUNT:4`).
- **Current Software & Hardware Validation (Owner-Confirmed):**
  - **Arduino Uno Compilation (`code/arduino_uno/arduino_uno.ino`):** **SUCCESSFUL** (confirmed by project owner).
  - **NodeMCU ESP8266 Compilation (`code/nodemcu/nodemcu_esp8266.ino`):** **SUCCESSFUL** (confirmed by project owner).
  - **Hardware Pin Mappings, Electrical Checks & Physical Project Checks:** **VERIFIED & COMPLETED** (confirmed by project owner; not independently re-run by the AI agent).
  - **Local CLI Build Commands (for reference):**
    ```bash
    arduino-cli compile --fqbn arduino:avr:uno code/arduino_uno
    arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 code/nodemcu
    ```
- **Verification Test Matrix (Static Code Review Only — Not Executed on Hardware):**

| Test | Expected Result | Static Review Status |
| :--- | :--- | :--- |
| Sensor 1 detection followed by Sensor 2 | Entry event | Verified in `arduino_uno.ino` (`STATE_WAIT_FOR_SENSOR_2`) |
| Sensor 2 detection followed by Sensor 1 | Exit event | Verified in `arduino_uno.ino` (`STATE_WAIT_FOR_SENSOR_1`) |
| Repeated sensor signal | No duplicate count | Verified (`STATE_WAIT_FOR_CLEAR` + `DEBOUNCE_MS = 50`) |
| Entry event | Visitor count increases | Verified (`visitorCount++`) |
| Exit event | Visitor count decreases, not below zero | Verified (`if (visitorCount > 0) visitorCount--`) |
| LCD update | Correct count and status | Verified (`updateLcd(...)`) |
| UART event transmission | NodeMCU receives correct message | Verified (`9600` baud, `\n`-delimited `PERSON_HAVE_* COUNT:<N>`) |
| Wi-Fi connection | NodeMCU connects | Verified (`wifiMulti.addAP` + 15s timeout) |
| Email event | Appropriate SMTP notification attempted | Verified (`gmail(line)` invoked in `handleSerialLine`) |
| Wi-Fi disconnection | Error handled without crashing | Verified (`ensureWiFiConnected()` guards `upload` & `gmail`) |

---

## 23. Known Limitations

1. **Replacement Arduino Uno Firmware:** [`code/arduino_uno/arduino_uno.ino`](code/arduino_uno/arduino_uno.ino) is a newly generated replacement with **proposed default** pins that must be verified against the custom PCB before uploading.
2. **Missing Circuit Diagram:** `README.md` previously referenced `circuit/circuit_diagram.png`, which does not exist.
3. **Unverified UART Level Shifting:** Direct 5V Arduino TX to 3.3V NodeMCU RX voltage-level protection is unverified on the custom PCB.
4. **Sanitized Demo Image:** [`images/working2.jpg`](images/working2.jpg) has been redacted to hide the sender Gmail address and profile avatar while preserving the alert text.

---

## 24. Original Project Resources and References

- **Abstract:** [`abstract/abstract.txt`](abstract/abstract.txt)
- **Project Report:** [`report/project_report.docx`](report/project_report.docx)
- **Hardware Setup Photo:** [`images/setup.jpg`](images/setup.jpg)
- **Working Demo Photo (LCD & Sensors):** [`images/working1.jpg`](images/working1.jpg)
- **Working Demo Photo (Gmail Alert):** [`images/working2.jpg`](images/working2.jpg)
- **Demo Video Link:** [`video/video.txt`](video/video.txt) — `https://youtube.com/shorts/PW4oKdwcaw4?feature=share` (URL preserved; video not watched/accessed directly)
- **Repository Overview:** [`README.md`](README.md)

---

## 25. Repository Directory Structure

```text
IR-Based-Obstacle-Detection-with-Email-Notification/
├── .gitignore
├── AGENTS.md
├── PROJECT_MASTER.md
├── README.md
├── abstract/
│   └── abstract.txt
├── code/
│   ├── arduino_uno/
│   │   └── arduino_uno.ino       # NEW IMPLEMENTATION: IR sequence, LCD, LEDs, UART
│   ├── nodemcu/
│   │   └── nodemcu_esp8266.ino   # Recovered & corrected NodeMCU (ESP8266) firmware
│   └── secrets.example.h         # Credential-free configuration template
├── images/
│   ├── setup.jpg
│   ├── working1.jpg
│   └── working2.jpg              # Sanitized (email & avatar redacted)
├── report/
│   └── project_report.docx       # Sanitized original project report
└── video/
    └── video.txt
```

---

## 26. Development Roadmap

1. **Immediate:** Rotate any previously exposed credentials (Gmail App Password, ThingSpeak API keys, Wi-Fi passwords).
2. **Short-term:** Recover/add the Arduino Uno `.ino` into `code/arduino_uno/arduino_uno.ino`, and add `circuit/circuit_diagram.png`.
3. **Medium-term:** Fix newline-delimited serial parsing and add `arduino-cli` CI compilation checks.

---

## 27. Chronological Change History

| Date | Phase / Event | Summary |
| :--- | :--- | :--- |
| **2024–2025** | Original Project | Hardware built and demonstrated at MIST Hyderabad; documented in `report/project_report.docx`, `abstract/abstract.txt`, `images/`, and `video/video.txt`. |
| **2026-11-27** | Initial Repository Audit & Documentation | Full workspace audit completed. Identified `code/code.ino` mismatch, missing Uno `.ino` & circuit diagram, and exposed credentials. Created `.gitignore`, `code/secrets.example.h`, `PROJECT_MASTER.md`, and `AGENTS.md`. |
| **2026-11-27** | Cleanup, Sanitization & Validation | Verified `code/code.ino` was replaced with original NodeMCU ESP8266 firmware. Sanitized all credentials in `code/code.ino` and `report/project_report.docx`. |
| **2026-11-27** | Final Audit, Image Redaction & Firmware Organization | Redacted sender email & avatar in `images/working2.jpg`, fixed split-XML SSID in `project_report.docx`, moved NodeMCU firmware to `code/nodemcu/nodemcu_esp8266.ino` wired to `secrets.h`, re-enabled `gmail()` in `loop()`, fixed `readdata()` Host header typo, and updated `README.md`, `PROJECT_MASTER.md`, and `AGENTS.md`. |
| **2026-11-27** | Two-Board Firmware Completion | Generated new replacement `code/arduino_uno/arduino_uno.ino` (debounced 2-sensor state machine, LCD, LEDs, 9600-baud UART). Upgraded `code/nodemcu/nodemcu_esp8266.ino` with non-blocking `\n`-delimited UART parsing, duplicate-event guard, Wi-Fi reconnect guard, and `ENTRY`/`EXIT` + `COUNT` email formatting. Updated `PROJECT_MASTER.md` and `README.md`. |
| **2026-11-27** | Final Pre-GitHub Audit & Freeze | Conducted final security, `.gitignore`, DOCX XML/metadata, image redaction, and link audit (0 secrets, 0 broken links, no `.git` history leaks). Recorded owner-confirmed compilation, pin mapping verification, and physical hardware checks in `PROJECT_MASTER.md` and `README.md`. |
