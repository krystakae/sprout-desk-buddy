<div align="center">

![Sprout: Cozy Cottagecore ESP32 Desk Buddy](docs/images/sprout-banner.png)

# 🍄 Sprout: Cozy Cottagecore Desk Buddy

**Turn a tiny $15 NM-TV-1.54 mini cube into an adorable, interactive mushroom companion!**  
*100% local · Zero cloud servers · Zero API keys · Zero subscriptions · Open Source (GPLv3)*

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-7eb27a?style=for-the-badge)](LICENSE)
[![Hardware: NM-TV-1.54](https://img.shields.io/badge/Hardware-NM--TV--1.54%20ESP32-e06b60?style=for-the-badge)](docs/HARDWARE.md)
[![Platform: Windows](https://img.shields.io/badge/Companion%20App-Windows%2010%2F11-5cb8b2?style=for-the-badge)](https://github.com/krystakae/sprout-desk-buddy/releases/latest)
[![Weather: Open-Meteo + NWS](https://img.shields.io/badge/Weather-Free%20%26%20No%20API%20Key-f2b658?style=for-the-badge)](#what-sprout-can-do)

</div>

---

## ✨ Meet Sprout!

**Sprout** is a low-maintenance, kawaii cottagecore mushroom sprite who lives right in front of a **little mossy log home** on a 1.54" 240x240 IPS cube, paired with a sleek Windows desktop companion app that connects seamlessly over **USB-C** *or* **local home Wi-Fi (`sprout.local`)**!

### 🌿 What Sprout Can Do

| Feature | Cozy Details |
| :--- | :--- |
| 🏡 **Living Mossy Log Home** | Sky shifts gently through morning, afternoon, golden sunset, and starry firefly nights. At bedtime, Sprout tucks into the candlelit log doorway under a leaf blanket with floating `z Z` bubbles and automatic night-dimming! |
| 🎨 **5 Cottagecore Themes** | **Classic Red Toadstool**, **Sakura Pink**, **Sage Moss**, **Autumn Amber**, and **Lavender Mist**, swappable anytime in one click. |
| 🎀 **Seasonal & Daily Hats** | **Auto-Seasonal** (winter beanie in Dec, flower crown in spring, tiny sprout leaf in summer, witch hat in Oct, sweet bow in fall), **Daily Surprise** (fresh hat every morning!), or manual pick. |
| 🌦 **Live Local Weather & Severe Alerts** | Powered by free **Open-Meteo** + official **US National Weather Service (`api.weather.gov`)** with zero API keys! Sprout puts on sunglasses in warm sun, holds a green leaf umbrella in rain, wraps up in a knit scarf when chilly, watches **jagged lightning bolts** during thunderstorms, holds onto its cap next to a **swirling tornado funnel** during tornado warnings, and **gets blown away & frantically waddle-runs back** on windy days! |
| 👆 **Head-Pat Touch Gestures** | **Single tap:** Pet Sprout (happy bounce & floating hearts, or a sleepy blush if tucked in). **Double tap:** Flip between Sprout's Log Home & **Cozy Desk Clock**. **Long press:** Tuck into / wake from the log home. |
| ⏱ **Focus / Pomodoro Buddy** | Sprout puts on **tiny wire-rimmed reading glasses** with a cozy top countdown bar while you focus, then celebrates with **falling confetti & hearts** at `0:00`! |
| 🎵 **Windows "Now Playing" & Dance Mode** | Automatically shows a scrolling `♪ Song - Artist` pill on the **Cozy Clock** screen whenever Spotify, YouTube, or Apple Music is playing on Windows, and Sprout happily **dances with floating music notes**! |
| 💬 **Speech Bubbles, Nudges & Daily Reminders** | Send cute notes straight to Sprout, set repeating daily reminders (e.g., *"Take vitamins at 9:00 AM"*), or turn on gentle hydration & stretch nudges. |
| ⚡ **Built-in USB Flasher & Wireless OTA** | Replace the factory crypto miner firmware right inside **`Sprout.exe`** with zero coding tools, and get automatic **GitHub Releases** updates plus **one-click wireless Wi-Fi firmware updates** afterward! |

---

## 🚀 Super Easy Quick Start (No Coding Required!)

1. **Download `Sprout.exe`** from the [**Latest Release**](https://github.com/krystakae/sprout-desk-buddy/releases/latest) and launch it.
2. **First-Time Flash (Only Once!):**
   * Gently slide open your **NM-TV-1.54** cube shell to reach the back of the PCB (see the annotated photo in [**`docs/HARDWARE.md`**](docs/HARDWARE.md)).
   * Unplug USB-C, bridge the two **`BOOT`** solder pads with tweezers, plug USB-C in for ~1 second, then release the bridge (screen stays dark).
   * In the **Sprout** app, open **☁ Wi-Fi & Weather** > **First-Time USB Cube Flasher**, pick your `COM` port, and click **🔌 Flash Cube via USB**!
3. **Connect Wi-Fi & Set Your City:**
   * Snap the cube shut! Enter your **2.4 GHz Wi-Fi** once while plugged in, then unplug and place Sprout anywhere on a USB charger.
   * Enter your **City or ZIP** for live weather, 3-day forecast, and automatic NWS severe weather alerts.
4. **Enjoy Automatic Updates:**
   * Whenever a new version is released here on GitHub, **Sprout** automatically shows a cozy **Update & Restart** banner and lets you update the cube wirelessly over Wi-Fi with one click!

---

## 🔧 Hardware & Maker Hacking Guide

Building your own custom project on an **NM-TV-1.54 (`TV-MINER v1.0`)** mini bitcoin lottery miner?  
Check out our full reverse-engineered [**Hardware & PCB Guide (`docs/HARDWARE.md`)**](docs/HARDWARE.md), complete with:
* Annotated high-res front & back **PCB photos** showing the `BOOT` pads, `RST` button, `CH340C`, and `TC -> R12 -> GPIO 32 (T9)` capacitive touch trace
* Verified **`TFT_eSPI`** pinout (including the critical `TFT_RGB_ORDER=TFT_BGR` fix and `GPIO 21` active-LOW LCD power rail!)
* Our fix for the upstream `arduino-esp32 4.0.0` `touchRead(32)` bug using native ESP-IDF `driver/touch_sens.h`
* How Sprout achieves **100% flicker-free 240x240 animations in 22.5 KB RAM** (no PSRAM!) with ~184 KB heap to spare

---

## 🛠 Building From Source (Developers)

```powershell
# 1. Clone and create a local Python 3.12 virtual environment
git clone https://github.com/krystakae/sprout-desk-buddy.git
cd sprout-desk-buddy
python -m venv .venv
.\.venv\Scripts\pip install platformio pyinstaller esptool -r app\requirements.txt

# 2. Build firmware + standalone Sprout.exe + install on Windows
.\scripts\build_release.ps1 -Install

# 3. Publish a new GitHub Release (builds everything, tags, pushes & uploads assets)
.\scripts\publish_release.ps1 -Version "1.0.1" -Notes "Cozy improvements!"
```

---

## 📜 License

Copyright © 2026 **krystakae**.  
Licensed under the **GNU General Public License v3.0 (GPLv3)**. See [LICENSE](LICENSE) for full details.  
Feel free to fork, remix, draw your own desk creatures, and share your creations under GPLv3! 🍄✨
