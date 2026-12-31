# Flash Sprout firmware to NM-TV-1.54 over USB (pass -Sensors for Beeper + MPU-6050 Mod build)
param(
    [string]$Port = "COM4",
    [ValidateSet("nmtv154", "nmtv154_sensors", "nmtv154_vspi", "nmtv154_vspi_sensors")]
    [string]$Env = "nmtv154",
    [switch]$Sensors,
    [switch]$NoReset
)
if ($Sensors -and $Env -eq "nmtv154") {
    $Env = "nmtv154_sensors"
} elseif ($Sensors -and $Env -eq "nmtv154_vspi") {
    $Env = "nmtv154_vspi_sensors"
}
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
$globalPio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\pio.exe"
$pio = if (Test-Path $globalPio) { $globalPio } else { Join-Path $projDir ".venv\Scripts\pio.exe" }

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
