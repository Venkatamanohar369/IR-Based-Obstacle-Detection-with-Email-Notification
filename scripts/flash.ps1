# Build and upload one of the two sketches (Windows).
#
#   .\scripts\flash.ps1 uno COM3
#   .\scripts\flash.ps1 nodemcu COM5
#   .\scripts\flash.ps1 check          # compile only, no board needed
#
# Find your port with:  arduino-cli board list

param(
    [Parameter(Mandatory = $true)][ValidateSet("uno", "nodemcu", "check")][string]$Target,
    [string]$Port = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$unoDir = Join-Path $root "src\arduino_uno"
$nodeDir = Join-Path $root "src\nodemcu_esp8266"
$unoFqbn = "arduino:avr:uno"
$nodeFqbn = "esp8266:esp8266:nodemcuv2"

if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Host "arduino-cli not found. Run .\scripts\setup.ps1 first."
    exit 1
}

function Require-Secrets {
    if (-not (Test-Path (Join-Path $nodeDir "secrets.h"))) {
        Write-Host "src\nodemcu_esp8266\secrets.h is missing."
        Write-Host "Copy secrets.example.h to secrets.h and fill it in (or run .\scripts\setup.ps1)."
        exit 1
    }
}

function Require-Port {
    if ($Port -eq "") {
        Write-Host "Please give the COM port, for example:  .\scripts\flash.ps1 $Target COM3"
        Write-Host "Run  arduino-cli board list  to see what is connected."
        exit 1
    }
}

switch ($Target) {
    "uno" {
        Require-Port
        Write-Host "Reminder: unplug the wire on Uno pin D1 (TX) while uploading."
        arduino-cli compile --fqbn $unoFqbn $unoDir
        arduino-cli upload -p $Port --fqbn $unoFqbn $unoDir
    }
    "nodemcu" {
        Require-Secrets
        Require-Port
        Write-Host "Reminder: unplug the wire on NodeMCU RX while uploading."
        arduino-cli compile --fqbn $nodeFqbn $nodeDir
        arduino-cli upload -p $Port --fqbn $nodeFqbn $nodeDir
    }
    "check" {
        arduino-cli compile --fqbn $unoFqbn $unoDir
        Require-Secrets
        arduino-cli compile --fqbn $nodeFqbn $nodeDir
        Write-Host "Both sketches compile."
    }
}
