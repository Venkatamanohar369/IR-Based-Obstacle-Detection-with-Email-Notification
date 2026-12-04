#!/usr/bin/env bash
# Build and upload one of the two sketches.
#
#   ./scripts/flash.sh uno [PORT]
#   ./scripts/flash.sh nodemcu [PORT]
#   ./scripts/flash.sh check            # just compile both, no board needed
#
# PORT is something like /dev/ttyUSB0, /dev/ttyACM0 or /dev/cu.usbserial-0001.
# If you leave it out, the script picks the first board arduino-cli can see.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UNO_DIR="$ROOT/src/arduino_uno"
NODE_DIR="$ROOT/src/nodemcu_esp8266"
UNO_FQBN="arduino:avr:uno"
NODE_FQBN="esp8266:esp8266:nodemcuv2"

usage() {
  sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'
  exit 1
}

command -v arduino-cli >/dev/null 2>&1 || { echo "arduino-cli not found. Run ./scripts/setup.sh first."; exit 1; }

[ $# -ge 1 ] || usage
TARGET="$1"
PORT="${2:-}"

need_secrets() {
  if [ ! -f "$NODE_DIR/secrets.h" ]; then
    echo "src/nodemcu_esp8266/secrets.h is missing."
    echo "Copy secrets.example.h to secrets.h and fill it in (or run ./scripts/setup.sh)."
    exit 1
  fi
}

find_port() {
  if [ -n "$PORT" ]; then return; fi
  PORT="$(arduino-cli board list | awk 'NR>1 && $1 ~ /^\// {print $1; exit}')"
  if [ -z "$PORT" ]; then
    echo "No board found. Plug it in, or pass the port: ./scripts/flash.sh $TARGET /dev/ttyUSB0"
    exit 1
  fi
  echo "Using port $PORT"
}

case "$TARGET" in
  uno)
    echo "Reminder: unplug the wire on Uno pin D1 (TX) while uploading."
    find_port
    arduino-cli compile --fqbn "$UNO_FQBN" "$UNO_DIR"
    arduino-cli upload -p "$PORT" --fqbn "$UNO_FQBN" "$UNO_DIR"
    ;;
  nodemcu)
    need_secrets
    echo "Reminder: unplug the wire on NodeMCU RX while uploading."
    find_port
    arduino-cli compile --fqbn "$NODE_FQBN" "$NODE_DIR"
    arduino-cli upload -p "$PORT" --fqbn "$NODE_FQBN" "$NODE_DIR"
    ;;
  check)
    arduino-cli compile --fqbn "$UNO_FQBN" "$UNO_DIR"
    if [ -f "$NODE_DIR/secrets.h" ]; then
      arduino-cli compile --fqbn "$NODE_FQBN" "$NODE_DIR"
    else
      # compile against the template so people without secrets.h can still check the code
      TMP="$(mktemp -d)"
      cp "$NODE_DIR/nodemcu_esp8266.ino" "$TMP/"
      cp "$NODE_DIR/secrets.example.h" "$TMP/secrets.h"
      mkdir -p "$TMP/nodemcu_esp8266" && mv "$TMP"/nodemcu_esp8266.ino "$TMP"/secrets.h "$TMP/nodemcu_esp8266/"
      arduino-cli compile --fqbn "$NODE_FQBN" "$TMP/nodemcu_esp8266"
      rm -rf "$TMP"
    fi
    echo "Both sketches compile."
    ;;
  *)
    usage
    ;;
esac
