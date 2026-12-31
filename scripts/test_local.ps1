# One-click local dev tester for Sprout Desk Buddy (never touches GitHub or overwrites your installed app!)
param(
    [switch]$FlashCube,
    [ValidateSet("", "standard", "sensors")]
    [string]$Variant = "",
    [switch]$Sensors,
    [switch]$SkipRelaunch
)
$ErrorActionPreference = "Stop"

$projDir = Split-Path -Parent $PSScriptRoot
$vpy = Join-Path $projDir ".venv\Scripts\python.exe"
$globalPio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\pio.exe"
$pio = if (Test-Path $globalPio) { $globalPio } else { Join-Path $projDir ".venv\Scripts\pio.exe" }
$appMain = Join-Path $projDir "app\main.py"
$fwDir = Join-Path $projDir "firmware"
$installedExe = Join-Path $env:LOCALAPPDATA "Programs\SproutDeskBuddy\Sprout.exe"

if (-not (Test-Path $vpy)) {
    throw "Python venv not found at $vpy. Run setup first."
}

# Step A: Stop installed Sprout.exe and any previous dev app so the single-instance lock is free
Write-Host ""
Write-Host "=== Step 1: Stopping any running Sprout instance ===" -ForegroundColor Cyan
Get-Process -Name "Sprout" -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Host "Stopping installed Sprout.exe (PID $($_.Id))..."
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
}
Get-CimInstance Win32_Process -Filter "Name='python.exe' OR Name='pythonw.exe'" -ErrorAction SilentlyContinue |
    Where-Object { $_.CommandLine -and $_.CommandLine -match 'app[\\/]+main\.py' } |
    ForEach-Object {
        Write-Host "Stopping previous dev Sprout app (PID $($_.ProcessId))..."
        Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
    }
Start-Sleep -Milliseconds 700

# Step B: Optionally compile firmware and wirelessly OTA-flash the paired cube
if ($FlashCube) {
    $chosenVar = $Variant.Trim().ToLower()
    if ($Sensors) { $chosenVar = "sensors" }
    if (-not $chosenVar) {
        if ([Environment]::UserInteractive -and -not [Console]::IsInputRedirected) {
            Write-Host ""
            Write-Host "Which hardware firmware version do you want to flash?" -ForegroundColor Cyan
            Write-Host "  [1] Standard (Stock Cube - no beeper / no accelerometer)"
            Write-Host "  [2] Modded   (With Beeper + MPU-6050 Accelerometer)"
            $ans = Read-Host "Pick 1 or 2 [default 1]"
            $chosenVar = if ($ans.Trim() -eq "2") { "sensors" } else { "standard" }
        } else {
            $chosenVar = "standard"
        }
    }
    $pioEnv = if ($chosenVar -eq "sensors") { "nmtv154_sensors" } else { "nmtv154" }
    $varLabel = if ($chosenVar -eq "sensors") { "Modded (Beeper + MPU-6050)" } else { "Standard (Stock Cube)" }
    $fwBin = Join-Path $projDir "firmware\.pio\build\$pioEnv\firmware.bin"

    Write-Host ""
    Write-Host "=== Step 2: Building ESP32 firmware: $varLabel [$pioEnv] ===" -ForegroundColor Cyan
    if (-not (Test-Path $pio)) {
        throw "PlatformIO not found at $pio."
    }
    & $pio run -d $fwDir -e $pioEnv
    if ($LASTEXITCODE -ne 0) {
        throw "Firmware build failed."
    }
    if (-not (Test-Path $fwBin)) {
        throw "Built firmware not found at $fwBin."
    }

    Write-Host ""
    Write-Host "=== Step 3: Uploading $varLabel firmware wirelessly to your cube ===" -ForegroundColor Cyan
    $env:SPROUT_FW_BIN = $fwBin
    $env:SPROUT_FW_VARIANT = $chosenVar
    @'
import json
import os
import pathlib
import sys
import time
import requests

fw_bin = pathlib.Path(os.environ["SPROUT_FW_BIN"])
chosen_variant = os.environ.get("SPROUT_FW_VARIANT", "standard").strip().lower()
settings_path = pathlib.Path(os.environ.get("APPDATA") or str(pathlib.Path.home())) / "SproutDeskBuddy" / "user_settings.json"
settings = {}
if settings_path.is_file():
    try:
        settings = json.loads(settings_path.read_text(encoding="utf-8"))
    except Exception:
        settings = {}

if settings.get("firmware_variant") != chosen_variant:
    settings["firmware_variant"] = chosen_variant
    try:
        settings_path.parent.mkdir(parents=True, exist_ok=True)
        settings_path.write_text(json.dumps(settings, indent=2), encoding="utf-8")
    except Exception:
        pass

paired_id = str(settings.get("paired_device_id") or "").strip().lower()
pair_token = str(settings.get("pair_token") or "").strip()

candidates = []
for raw in (
    settings.get("manual_ip"),
    settings.get("last_wifi_ip"),
    settings.get("paired_hostname"),
    f"sprout-{paired_id}.local" if paired_id else "",
    "sprout.local",
):
    host = str(raw or "").strip().removeprefix("http://").removeprefix("https://").rstrip("/")
    if host and host not in candidates:
        candidates.append(host)

target = ""
for host in candidates:
    try:
        r = requests.get(f"http://{host}/api/info", headers={"Connection": "close"}, timeout=(1.5, 2.5))
        if r.status_code == 200:
            info = r.json()
            did = str(info.get("device_id") or "").lower()
            if paired_id and did and did != paired_id:
                continue
            target = host
            print(f"Found cube at {host} (fw={info.get('fw', '?')}, name={info.get('name', 'Sprout')})")
            break
    except Exception:
        pass

if not target:
    print(f"ERROR: Could not reach your cube on Wi-Fi. Tried: {', '.join(candidates)}")
    sys.exit(1)

headers = {"Connection": "close"}
if pair_token:
    headers["X-Sprout-Token"] = pair_token

print(f"Uploading {fw_bin.name} ({fw_bin.stat().st_size} bytes) to http://{target}/api/ota ...")
target_ver = ""
cfg_path = fw_bin.parents[3] / "src" / "config.h"
if cfg_path.is_file():
    import re
    m = re.search(r'#define\s+FW_VERSION\s+"([^"]+)"', cfg_path.read_text(encoding="utf-8", errors="replace"))
    if m:
        target_ver = m.group(1)

def wait_for_cube_fw(expect_ver: str = "", expect_var: str = "", max_wait: float = 20.0) -> tuple[bool, str]:
    dl = time.time() + max_wait
    last_fw = ""
    while time.time() < dl:
        try:
            sr = requests.get(f"http://{target}/api/info", headers={"Connection": "close"}, timeout=(1.5, 2.5))
            if sr.status_code == 200:
                info = sr.json()
                last_fw = str(info.get("fw") or "")
                cur_var = "sensors" if info.get("sensors_build") else str(info.get("fw_variant") or "standard")
                ver_ok = (not expect_ver) or (last_fw == expect_ver)
                var_ok = (not expect_var) or (cur_var == expect_var)
                if ver_ok and var_ok:
                    return True, f"{last_fw or '?'} [{cur_var}] ({info.get('name', 'Sprout')})"
        except Exception:
            pass
        time.sleep(1.5)
    return False, last_fw

upload_ok = False
for attempt in range(1, 3):
    try:
        with fw_bin.open("rb") as f:
            r = requests.post(
                f"http://{target}/api/ota",
                files={"firmware": ("firmware.bin", f, "application/octet-stream")},
                headers=headers,
                timeout=(5, 60),
            )
        if r.status_code == 401:
            print("ERROR: Cube rejected OTA upload (401 Unauthorized). Check pairing in Sprout app.")
            sys.exit(1)
        if r.status_code != 200:
            print(f"ERROR: OTA upload failed with HTTP {r.status_code}: {r.text[:200]}")
            sys.exit(1)
        upload_ok = True
        break
    except (requests.exceptions.ConnectionError, requests.exceptions.Timeout) as exc:
        print(f"Upload attempt {attempt}/2 interrupted: {type(exc).__name__}. Checking if cube already flashed...")
        time.sleep(3.0)
        if target_ver:
            ok_fw, desc = wait_for_cube_fw(target_ver, chosen_variant, max_wait=12.0)
            if ok_fw:
                print(f"Cube is back online on target fw={desc}!")
                sys.exit(0)
        if attempt == 2:
            print(f"ERROR: OTA upload failed after 2 attempts: {exc}")
            sys.exit(1)
        print("Retrying wireless OTA upload...")
        time.sleep(1.0)

if upload_ok:
    print("Upload accepted! Waiting for cube to reboot...")
    time.sleep(3.0)
    ok_fw, desc = wait_for_cube_fw("", chosen_variant, max_wait=32.0)
    if ok_fw:
        print(f"Cube is back online! (fw={desc})")
        sys.exit(0)

print("Cube did not respond in time after reboot, launching dev app anyway.")
sys.exit(0)
'@ | & $vpy -
    $otaExit = $LASTEXITCODE
    Remove-Item Env:SPROUT_FW_BIN -ErrorAction SilentlyContinue
    Remove-Item Env:SPROUT_FW_VARIANT -ErrorAction SilentlyContinue
    if ($otaExit -ne 0) {
        throw "Wireless cube flash failed."
    }
}

# Step C: Launch dev app from source, handle Ctrl+C / Q cleanly, then restore installed app on exit
Write-Host ""
Write-Host "=== Launching local dev Sprout app ===" -ForegroundColor Green
Write-Host "Close the Sprout window, right-click tray -> Quit Sprout, or press Ctrl+C / Q here to stop testing."

function Stop-DevSproutProcesses {
    Get-CimInstance Win32_Process -Filter "Name='python.exe' OR Name='pythonw.exe'" -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -and $_.CommandLine -match 'app[\\/]+main\.py' } |
        ForEach-Object {
            Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
        }
}

$prevTreatCtrlC = $false
$canReadKeys = $false
try {
    $canReadKeys = [Environment]::UserInteractive -and -not [Console]::IsInputRedirected
    if ($canReadKeys) {
        $prevTreatCtrlC = [Console]::TreatControlCAsInput
        [Console]::TreatControlCAsInput = $true
    }
} catch {
    $canReadKeys = $false
}

$devProc = $null
try {
    $devProc = Start-Process -FilePath $vpy -ArgumentList @("`"$appMain`"", "--exit-on-close") -PassThru -NoNewWindow
    while (-not $devProc.HasExited) {
        if ($canReadKeys) {
            try {
                while ([Console]::KeyAvailable) {
                    $k = [Console]::ReadKey($true)
                    if (($k.KeyChar -eq [char]3) -or ($k.Key -eq [ConsoleKey]::C -and ($k.Modifiers -band [ConsoleModifiers]::Control)) -or ($k.Key -eq [ConsoleKey]::Q)) {
                        Write-Host ""
                        Write-Host "Stopping local dev Sprout app..." -ForegroundColor Yellow
                        Stop-DevSproutProcesses
                        try { $devProc.WaitForExit(3000) | Out-Null } catch {}
                        break
                    }
                }
            } catch {
                $canReadKeys = $false
            }
        }
        Start-Sleep -Milliseconds 150
    }
} finally {
    if ($canReadKeys) {
        try { [Console]::TreatControlCAsInput = $prevTreatCtrlC } catch {}
    }
    if ($devProc -and -not $devProc.HasExited) {
        Stop-DevSproutProcesses
    }
    if (-not $SkipRelaunch -and (Test-Path $installedExe)) {
        Write-Host ""
        Write-Host "=== Relaunching your installed Sprout app ===" -ForegroundColor Cyan
        Start-Process explorer.exe -ArgumentList "`"$installedExe`"" | Out-Null
    }
}
