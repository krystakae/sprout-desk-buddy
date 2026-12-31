# One-command release publisher: bumps version, builds SproutSetup.exe + firmware images, pushes Git + publishes GitHub Release!
param(
    [Parameter(Mandatory=$true)]
    [string]$Version,
    [string]$Notes = "Cozy updates and improvements for Sprout Desk Buddy!",
    [switch]$InstallLocally
)
$ErrorActionPreference = "Stop"
$cleanVer = $Version.TrimStart("vV")
$tag = "v$cleanVer"
$projDir = Split-Path -Parent $PSScriptRoot

$env:PATH = "C:\Program Files\Git\cmd;$env:PATH"
$ghCandidates = @(
    "C:\Program Files\GitHub CLI\gh.exe",
    (Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages" -Recurse -Filter "gh.exe" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName)
) | Where-Object { $_ -and (Test-Path $_) }
$gh = $ghCandidates | Select-Object -First 1
if (-not $gh) { $gh = (Get-Command gh -ErrorAction Stop).Source }

# Update APP_VERSION in app/updater.py & FW_VERSION in firmware/src/config.h
$updaterPath = Join-Path $projDir "app\updater.py"
$uTxt = Get-Content $updaterPath -Raw
$uTxt = $uTxt -replace 'APP_VERSION = "[^"]+"', "APP_VERSION = `"$cleanVer`""
Set-Content $updaterPath $uTxt -NoNewline

$cfgPath = Join-Path $projDir "firmware\src\config.h"
$cTxt = Get-Content $cfgPath -Raw
$cTxt = $cTxt -replace '#define FW_VERSION "[^"]+"', "#define FW_VERSION `"$cleanVer`""
Set-Content $cfgPath $cTxt -NoNewline

$htmlPath = Join-Path $projDir "app\ui\index.html"
$hTxt = Get-Content $htmlPath -Raw
$hTxt = $hTxt -replace 'id="appVersionPill" class="pill-stat">v[^<]+<', "id=`"appVersionPill`" class=`"pill-stat`">v$cleanVer<"
$hTxt = $hTxt -replace 'id="updateBannerText">App v[^ ]+ ', "id=`"updateBannerText`">App v$cleanVer "
Set-Content $htmlPath $hTxt -NoNewline

$jsPath = Join-Path $projDir "app\ui\app.js"
$jTxt = Get-Content $jsPath -Raw
$jTxt = $jTxt -replace 'app_version: "[^"]+"', "app_version: `"$cleanVer`""
$jTxt = $jTxt -replace 'target_fw_version: "[^"]+"', "target_fw_version: `"$cleanVer`""
$jTxt = $jTxt -replace 'current_version: "[^"]+", latest_version: "[^"]+"', "current_version: `"$cleanVer`", latest_version: `"$cleanVer`""
$jTxt = $jTxt -replace 'state\.app_version \|\| "[^"]+"', "state.app_version || `"$cleanVer`""
Set-Content $jsPath $jTxt -NoNewline

# Build release artifacts (and install locally if requested)
& (Join-Path $PSScriptRoot "build_release.ps1") -Install:$InstallLocally

# Commit, tag, push & create GitHub Release
Set-Location $projDir
git add -u
git diff --cached --quiet; if ($LASTEXITCODE -ne 0) {
    git commit -m "Release $tag"
}
git tag -f $tag
git push origin main
git push origin $tag --force

$distDir = Join-Path $projDir "dist"
$notesFile = Join-Path $env:TEMP "sprout_release_notes_$cleanVer.md"
Set-Content -Path $notesFile -Value $Notes -Encoding UTF8
try {
    & $gh release create $tag `
        (Join-Path $distDir "SproutSetup.exe") `
        (Join-Path $distDir "sprout-firmware.bin") `
        (Join-Path $distDir "sprout-firmware-merged.bin") `
        (Join-Path $distDir "sprout-firmware-sensors.bin") `
        (Join-Path $distDir "sprout-firmware-sensors-merged.bin") `
        --title "Sprout $tag" `
        --notes-file $notesFile `
        --latest
    if ($LASTEXITCODE -ne 0) { throw "gh release create failed" }
} finally {
    Remove-Item -Force $notesFile -ErrorAction SilentlyContinue
}
Write-Output "Published GitHub Release $tag! Installed Sprout apps will automatically detect this update."
