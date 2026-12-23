# Wireless OTA Firmware Update for Sprout (no cables or opening the cube!)
param(
    [string]$HostName = "sprout.local",
    [switch]$BuildFirst
)
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
if ($BuildFirst) {
    $pio = Join-Path $projDir ".venv\Scripts\pio.exe"
    & $pio run -d (Join-Path $projDir "firmware") -e nmtv154
}
$bin = Join-Path $projDir "firmware\.pio\build\nmtv154\firmware.bin"
if (-not (Test-Path $bin)) { throw "firmware.bin not found at $bin" }

Write-Output "Uploading $bin wirelessly to http://$HostName/api/ota ..."
$vpy = Join-Path $projDir ".venv\Scripts\python.exe"
& $vpy -c "import requests, sys; r = requests.post(f'http://{sys.argv[1]}/api/ota', files={'firmware': ('firmware.bin', open(sys.argv[2], 'rb'), 'application/octet-stream')}, headers={'Connection': 'close'}, timeout=(5, 60)); print(r.status_code, r.text)" $HostName $bin
