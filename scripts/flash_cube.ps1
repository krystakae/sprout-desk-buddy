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
    $esptoolCandidates = @(
        (Join-Path $env:USERPROFILE ".platformio\packages\tool-esptool\esptool.exe"),
        (Join-Path $projDir ".venv\Scripts\esptool.exe")
    )
    $esptoolExe = $esptoolCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    $bin = Join-Path $projDir "firmware\.pio\build\$Env\firmware.bin"
    $flashArgs = @(
        "--chip", "esp32", "--port", $Port, "--baud", "460800",
        "--before", "no-reset", "--after", "hard-reset",
        "write-flash", "-z", "--flash-mode", "dio", "--flash-freq", "40m", "--flash-size", "4MB",
        "0x10000", $bin
    )
    if ($esptoolExe) {
        & $esptoolExe @flashArgs
    } else {
        $vpy = Join-Path $projDir ".venv\Scripts\python.exe"
        & $vpy -m esptool @flashArgs
    }
} else {
    & $pio run -d (Join-Path $projDir "firmware") -e $Env -t upload --upload-port $Port
}
