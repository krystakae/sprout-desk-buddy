# Flash Sprout firmware to NM-TV-1.54 over USB
param(
    [string]$Port = "COM4",
    [ValidateSet("nmtv154", "nmtv154_vspi")]
    [string]$Env = "nmtv154",
    [switch]$NoReset
)
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
$pio = Join-Path $projDir ".venv\Scripts\pio.exe"

if ($NoReset) {
    & $pio run -d (Join-Path $projDir "firmware") -e $Env
    $esptool = Join-Path $env:USERPROFILE ".platformio\packages\tool-esptool\esptool.exe"
    $bin = Join-Path $projDir "firmware\.pio\build\$Env\firmware.bin"
    & $esptool --chip esp32 --port $Port --baud 460800 --before no-reset --after hard-reset write-flash -z --flash-mode dio --flash-freq 40m --flash-size 4MB 0x10000 $bin
} else {
    & $pio run -d (Join-Path $projDir "firmware") -e $Env -t upload --upload-port $Port
}
