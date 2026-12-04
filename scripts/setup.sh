#!/usr/bin/env bash
# One-time setup for macOS / Linux (also works in Git Bash / WSL).
# Installs the board packages + libraries with arduino-cli and creates secrets.h.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ESP_URL="https://arduino.esp8266.com/stable/package_esp8266com_index.json"

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "arduino-cli is not installed."
  echo "Get it from https://arduino.github.io/arduino-cli/latest/installation/"
  echo "  macOS:  brew install arduino-cli"
  echo "  Linux:  curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh"
  echo "Then run this script again."
  exit 1
fi

echo "==> Updating board index"
arduino-cli config init --overwrite >/dev/null 2>&1 || true
arduino-cli config add board_manager.additional_urls "$ESP_URL" 2>/dev/null || true
arduino-cli core update-index

echo "==> Installing Arduino AVR core (for the Uno)"
arduino-cli core install arduino:avr

echo "==> Installing ESP8266 core (for the NodeMCU)"
arduino-cli core install esp8266:esp8266

echo "==> Installing libraries (LiquidCrystal for the Uno, EMailSender for the NodeMCU)"
arduino-cli lib install "LiquidCrystal"
arduino-cli lib install "EMailSender"

SECRETS="$ROOT/src/nodemcu_esp8266/secrets.h"
if [ -f "$SECRETS" ]; then
  echo "==> secrets.h already exists, leaving it alone"
else
  cp "$ROOT/src/nodemcu_esp8266/secrets.example.h" "$SECRETS"
  echo "==> Created $SECRETS"
fi

echo
echo "Done. Next:"
echo "  1. Open src/nodemcu_esp8266/secrets.h and fill in Wi-Fi + Gmail details"
echo "  2. ./scripts/flash.sh uno        (unplug the NodeMCU wire from Uno TX first)"
echo "  3. ./scripts/flash.sh nodemcu    (unplug the Uno wire from NodeMCU RX first)"
