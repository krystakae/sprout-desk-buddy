# Creates a polished "Sprout Desk Buddy" Desktop shortcut with a custom mushroom .ico icon
$ErrorActionPreference = "Stop"
$projDir = Split-Path -Parent $PSScriptRoot
$vpy = Join-Path $projDir ".venv\Scripts\python.exe"
$iconPath = Join-Path $projDir "app\sprout.ico"

# Generate crisp multi-size sprout.ico using Pillow if missing
if (-not (Test-Path $iconPath)) {
@'
from PIL import Image, ImageDraw
import sys
out = sys.argv[1]
img = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.ellipse((8, 8, 248, 248), fill=(32, 44, 36, 255), outline=(126, 172, 108, 255), width=10)
d.rounded_rectangle((78, 126, 178, 214), radius=34, fill=(252, 241, 220, 255))
d.ellipse((38, 46, 218, 158), fill=(224, 92, 86, 255))
d.ellipse((70, 78, 104, 106), fill=(252, 243, 224, 255))
d.ellipse((146, 72, 184, 102), fill=(252, 243, 224, 255))
d.ellipse((114, 54, 140, 76), fill=(252, 243, 224, 255))
d.ellipse((94, 158, 112, 176), fill=(46, 34, 32, 255))
d.ellipse((144, 158, 162, 176), fill=(46, 34, 32, 255))
d.ellipse((98, 162, 104, 168), fill=(255, 255, 255, 255))
d.ellipse((148, 162, 154, 168), fill=(255, 255, 255, 255))
d.ellipse((76, 178, 98, 190), fill=(245, 146, 152, 255))
d.ellipse((158, 178, 180, 190), fill=(245, 146, 152, 255))
img.save(out, format="ICO", sizes=[(256,256),(128,128),(64,64),(48,48),(32,32),(16,16)])
print("Saved icon:", out)
'@ | & $vpy - $iconPath
}

$desktop = [Environment]::GetFolderPath("Desktop")
$lnkPath = Join-Path $desktop "Sprout Desk Buddy.lnk"
$wsh = New-Object -ComObject WScript.Shell
$sc = $wsh.CreateShortcut($lnkPath)
$sc.TargetPath = "wscript.exe"
$sc.Arguments = "`"$(Join-Path $projDir 'Launch Sprout.vbs')`""
$sc.WorkingDirectory = $projDir
$sc.IconLocation = "$iconPath,0"
$sc.Description = "Sprout: Cozy Cottagecore Desk Buddy"
$sc.Save()
Write-Output "Created Desktop shortcut: $lnkPath"
