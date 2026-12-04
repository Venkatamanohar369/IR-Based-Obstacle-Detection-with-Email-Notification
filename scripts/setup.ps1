# One-time setup for Windows (PowerShell).
# Installs board packages + libraries with arduino-cli and creates secrets.h.
#
# If PowerShell refuses to run it:
#   Set-ExecutionPolicy -Scope Process Bypass
#   .\scripts\setup.ps1

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$espUrl = "https://arduino.esp8266.com/stable/package_esp8266com_index.json"

if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Host "arduino-cli is not installed."
    Write-Host "Install it with:  winget install ArduinoSA.CLI"
    Write-Host "or download from https://arduino.github.io/arduino-cli/latest/installation/"
    Write-Host "Then open a new PowerShell window and run this script again."
    exit 1
}

Write-Host "==> Updating board index"
try { arduino-cli config init --overwrite | Out-Null } catch {}
try { arduino-cli config add board_manager.additional_urls $espUrl | Out-Null } catch {}
arduino-cli core update-index

Write-Host "==> Installing Arduino AVR core (Uno)"
arduino-cli core install arduino:avr

Write-Host "==> Installing ESP8266 core (NodeMCU)"
arduino-cli core install esp8266:esp8266

Write-Host "==> Installing libraries (LiquidCrystal for the Uno, EMailSender for the NodeMCU)"
arduino-cli lib install "LiquidCrystal"
arduino-cli lib install "EMailSender"

$secrets = Join-Path $root "src\nodemcu_esp8266\secrets.h"
$example = Join-Path $root "src\nodemcu_esp8266\secrets.example.h"
if (Test-Path $secrets) {
    Write-Host "==> secrets.h already exists, leaving it alone"
} else {
    Copy-Item $example $secrets
    Write-Host "==> Created $secrets"
}

Write-Host ""
Write-Host "Done. Next:"
Write-Host "  1. Open src\nodemcu_esp8266\secrets.h and fill in Wi-Fi + Gmail details"
Write-Host "  2. .\scripts\flash.ps1 uno COM3        (unplug the wire from Uno TX first)"
Write-Host "  3. .\scripts\flash.ps1 nodemcu COM5    (unplug the wire from NodeMCU RX first)"
Write-Host "Find your COM ports with:  arduino-cli board list"
