# Builds Sprout ESP32 firmware (OTA + merged 0x0 USB image), PyInstaller --onedir bundle, and NSIS SproutSetup.exe installer.
# Pass -Install to silently install SproutSetup.exe to %LOCALAPPDATA%\Programs\SproutDeskBuddy\
param(
    [switch]$Install,
    [switch]$SkipFirmware
)
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
$vpy = Join-Path $projDir ".venv\Scripts\python.exe"
$pio = Join-Path $projDir ".venv\Scripts\pio.exe"
$pyi = Join-Path $projDir ".venv\Scripts\pyinstaller.exe"
$distDir = Join-Path $projDir "dist"
New-Item -ItemType Directory -Force -Path $distDir | Out-Null

# Read APP_VERSION from app/updater.py
$updaterTxt = Get-Content (Join-Path $projDir "app\updater.py") -Raw
if ($updaterTxt -match 'APP_VERSION\s*=\s*"([^"]+)"') {
    $appVersion = $Matches[1]
} else {
    throw "Could not parse APP_VERSION from app/updater.py"
}
Write-Output "=== Sprout Desk Buddy Release Build v$appVersion ==="

# 1. Build ESP32 Firmware + Merged First-Time Flash Image
if (-not $SkipFirmware) {
    Write-Output "=== Building Sprout ESP32 Firmware ==="
    & $pio run -d (Join-Path $projDir "firmware") -e nmtv154
    if ($LASTEXITCODE -ne 0) { throw "PlatformIO build failed" }
}

$buildDir = Join-Path $projDir "firmware\.pio\build\nmtv154"
$fwBin = Join-Path $buildDir "firmware.bin"
$bootApp0 = Get-ChildItem (Join-Path $env:USERPROFILE ".platformio\packages") -Directory -Filter "framework-arduinoespressif32*" -ErrorAction SilentlyContinue |
    ForEach-Object { Join-Path $_.FullName "tools\partitions\boot_app0.bin" } |
    Where-Object { Test-Path $_ } |
    Select-Object -First 1
if (-not $bootApp0) {
    $bootApp0 = Join-Path $env:USERPROFILE ".platformio\packages\framework-arduinoespressif32\tools\partitions\boot_app0.bin"
}

$esptoolCandidates = @(
    (Join-Path $env:USERPROFILE ".platformio\packages\tool-esptool\esptool.exe"),
    (Join-Path $projDir ".venv\Scripts\esptool.exe")
)
$esptoolExe = $esptoolCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1

Copy-Item $fwBin (Join-Path $distDir "sprout-firmware.bin") -Force
Write-Output "=== Creating Single-File Merged ESP32 Image (0x0) ==="
$mergeArgs = @(
    "--chip", "esp32", "merge-bin", "-o", (Join-Path $distDir "sprout-firmware-merged.bin"),
    "--flash-mode", "dio", "--flash-freq", "40m", "--flash-size", "4MB",
    "0x1000", (Join-Path $buildDir "bootloader.bin"),
    "0x8000", (Join-Path $buildDir "partitions.bin"),
    "0xe000", $bootApp0,
    "0x10000", $fwBin
)
if ($esptoolExe) {
    & $esptoolExe @mergeArgs
} else {
    & $vpy -m esptool @mergeArgs
}
if ($LASTEXITCODE -ne 0) { throw "esptool merge-bin failed" }

# 2. Build PyInstaller --onedir Windows App Bundle
Write-Output "=== Building Windows App Bundle (PyInstaller --onedir) ==="
$workDir = Join-Path $env:TEMP "SproutPyInstallerBuild"
Remove-Item -Recurse -Force $workDir -ErrorAction SilentlyContinue
$bundleDir = Join-Path $distDir "Sprout"
Remove-Item -Recurse -Force $bundleDir -ErrorAction SilentlyContinue
# Remove legacy standalone single-file exe if present
$legacyExe = Join-Path $distDir "Sprout.exe"
if (Test-Path $legacyExe) {
    Remove-Item -Force $legacyExe -ErrorAction SilentlyContinue
}

& $pyi --noconfirm --clean --onedir --windowed `
    --name "Sprout" `
    --icon (Join-Path $projDir "app\sprout.ico") `
    --distpath $distDir `
    --workpath $workDir `
    --specpath $workDir `
    --paths (Join-Path $projDir "app") `
    --add-data "$(Join-Path $projDir 'app\ui');ui" `
    --add-data "$(Join-Path $projDir 'app\sprout.ico');." `
    --add-data "$(Join-Path $distDir 'sprout-firmware.bin');." `
    --add-data "$(Join-Path $distDir 'sprout-firmware-merged.bin');." `
    --hidden-import "winrt.windows.media.control" `
    --hidden-import "winrt.windows.foundation" `
    --hidden-import "pystray._win32" `
    --hidden-import "esptool" `
    --collect-all "esptool" `
    --collect-submodules "zeroconf" `
    (Join-Path $projDir "app\main.py")
if ($LASTEXITCODE -ne 0) { throw "PyInstaller build failed" }

# Also place firmware images & icon directly next to Sprout.exe inside dist\Sprout\
Copy-Item (Join-Path $distDir "sprout-firmware.bin") (Join-Path $bundleDir "sprout-firmware.bin") -Force
Copy-Item (Join-Path $distDir "sprout-firmware-merged.bin") (Join-Path $bundleDir "sprout-firmware-merged.bin") -Force
Copy-Item (Join-Path $projDir "app\sprout.ico") (Join-Path $bundleDir "sprout.ico") -Force

# 3. Compile NSIS Installer (dist\SproutSetup.exe)
Write-Output "=== Building NSIS Installer (SproutSetup.exe) ==="
$nsisCmd = Get-Command makensis -ErrorAction SilentlyContinue
$nsisCandidates = @(
    $(if ($nsisCmd) { $nsisCmd.Source }),
    "C:\Program Files (x86)\NSIS\makensis.exe",
    "C:\Program Files\NSIS\makensis.exe"
) | Where-Object { $_ -and (Test-Path $_) }
$makensis = $nsisCandidates | Select-Object -First 1
if (-not $makensis) {
    throw "NSIS makensis.exe not found. Install NSIS v3.x (e.g. winget install NSIS.NSIS)."
}

$setupExe = Join-Path $distDir "SproutSetup.exe"
$nsiScript = Join-Path $PSScriptRoot "installer.nsi"
$iconFile = Join-Path $projDir "app\sprout.ico"
& $makensis `
    "/DAPP_VERSION=$appVersion" `
    "/DSOURCE_DIR=$bundleDir" `
    "/DICON_FILE=$iconFile" `
    "/DOUT_FILE=$setupExe" `
    $nsiScript
if ($LASTEXITCODE -ne 0) { throw "NSIS installer build failed" }

Write-Output "Built release artifacts in ${distDir}:"
Get-ChildItem $distDir -File | Select-Object Name, @{N='SizeMB';E={[math]::Round($_.Length/1MB,2)}} | Format-Table -AutoSize

# 4. Optionally Install via SproutSetup.exe /S
if ($Install) {
    Write-Output "=== Installing Sprout Desk Buddy silently via SproutSetup.exe ==="
    Get-Process Sprout -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 500
    $proc = Start-Process -FilePath $setupExe -ArgumentList "/S" -Wait -PassThru
    if ($proc.ExitCode -ne 0) { throw "SproutSetup.exe exited with code $($proc.ExitCode)" }
    Write-Output "Installed cleanly to: $(Join-Path $env:LOCALAPPDATA 'Programs\SproutDeskBuddy\Sprout.exe')"
}
