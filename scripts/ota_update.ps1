# Wireless OTA Firmware Update for Sprout (pass -Sensors for Beeper + MPU-6050 Mod build)
param(
    [string]$HostName = "sprout.local",
    [string]$Token = "",
    [switch]$Sensors,
    [switch]$BuildFirst
)
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
$targetEnv = if ($Sensors) { "nmtv154_sensors" } else { "nmtv154" }
if ($BuildFirst) {
    $globalPio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\pio.exe"
    $pio = if (Test-Path $globalPio) { $globalPio } else { Join-Path $projDir ".venv\Scripts\pio.exe" }
    & $pio run -d (Join-Path $projDir "firmware") -e $targetEnv
}
$bin = Join-Path $projDir "firmware\.pio\build\$targetEnv\firmware.bin"
if (-not (Test-Path $bin)) { throw "firmware.bin not found at $bin" }

Write-Output "Uploading $bin wirelessly to http://$HostName/api/ota ..."
$vpy = Join-Path $projDir ".venv\Scripts\python.exe"
& $vpy -c "import requests, sys; h={'Connection':'close'}; sys.argv[3] and h.update({'X-Sprout-Token': sys.argv[3]}); r = requests.post(f'http://{sys.argv[1]}/api/ota', files={'firmware': ('firmware.bin', open(sys.argv[2], 'rb'), 'application/octet-stream')}, headers=h, timeout=(5, 60)); print(r.status_code, r.text)" $HostName $bin $Token
