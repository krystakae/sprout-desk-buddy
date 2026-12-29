# Builds Sprout ESP32 firmware (OTA + merged 0x0 USB image) and standalone Windows Sprout.exe.
# Pass -Install to install Sprout.exe to %LOCALAPPDATA%\Programs\SproutDeskBuddy\ with Start Menu, Desktop & Windows Startup shortcuts!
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

# 2. Build Standalone Windowless Windows Sprout.exe via PyInstaller
Write-Output "=== Building Standalone Windows Sprout.exe ==="
$workDir = Join-Path $env:TEMP "SproutPyInstallerBuild"
Remove-Item -Recurse -Force $workDir -ErrorAction SilentlyContinue
& $pyi --noconfirm --clean --onefile --windowed `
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

Write-Output "Built release artifacts in ${distDir}:"
Get-ChildItem $distDir -File | Select-Object Name, @{N='SizeMB';E={[math]::Round($_.Length/1MB,2)}} | Format-Table -AutoSize

# 3. Optionally Install Sprout.exe cleanly on Windows
if ($Install) {
    Write-Output "=== Installing Sprout.exe to LocalAppData ==="
    # Close any running Sprout.exe first
    Get-Process Sprout -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 500

    $installDir = Join-Path $env:LOCALAPPDATA "Programs\SproutDeskBuddy"
    New-Item -ItemType Directory -Force -Path $installDir | Out-Null
    $installedExe = Join-Path $installDir "Sprout.exe"
    Copy-Item (Join-Path $distDir "Sprout.exe") $installedExe -Force
    Copy-Item (Join-Path $distDir "sprout-firmware.bin") (Join-Path $installDir "sprout-firmware.bin") -Force
    Copy-Item (Join-Path $distDir "sprout-firmware-merged.bin") (Join-Path $installDir "sprout-firmware-merged.bin") -Force
    Copy-Item (Join-Path $projDir "app\sprout.ico") (Join-Path $installDir "sprout.ico") -Force

    $wsh = New-Object -ComObject WScript.Shell
    # Desktop shortcut
    $deskLnk = Join-Path ([Environment]::GetFolderPath("Desktop")) "Sprout Desk Buddy.lnk"
    $sc1 = $wsh.CreateShortcut($deskLnk)
    $sc1.TargetPath = $installedExe
    $sc1.WorkingDirectory = $installDir
    $sc1.IconLocation = "$installedExe,0"
    $sc1.Description = "Sprout: Cozy Cottagecore Desk Buddy"
    $sc1.Save()

    # Start Menu shortcut
    $startDir = Join-Path ([Environment]::GetFolderPath("Programs")) "Sprout Desk Buddy"
    New-Item -ItemType Directory -Force -Path $startDir | Out-Null
    $startLnk = Join-Path $startDir "Sprout Desk Buddy.lnk"
    $sc2 = $wsh.CreateShortcut($startLnk)
    $sc2.TargetPath = $installedExe
    $sc2.WorkingDirectory = $installDir
    $sc2.IconLocation = "$installedExe,0"
    $sc2.Description = "Sprout: Cozy Cottagecore Desk Buddy"
    $sc2.Save()

    # Enable Start with Windows pointing cleanly to installed Sprout.exe --minimized
    Set-ItemProperty -Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run" -Name "SproutDeskBuddy" -Value "`"$installedExe`" --minimized"
    Write-Output "Installed cleanly to: $installedExe"
    Write-Output "Start Menu & Desktop shortcuts updated + Start-with-Windows enabled!"
}
