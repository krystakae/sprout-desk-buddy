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
| 🍵 **Idle Life & Woodland Visitors** | When calm and awake, Sprout occasionally sips a steaming mug of tea, reads a tiny storybook, or waters wildflowers. Keep an eye out for a fluttering butterfly, doorstep snail, rooftop robin, or shooting star! |
| 🎄 **Holiday & Birthday Magic** | Twinkling fairy lights across the log home in December, spring sakura petals (Mar-Apr), drifting autumn leaves (Oct), New Year's fireworks, and a party hat + birthday cake slice with a flickering candle on your birthday! |
| 🎨 **5 Themes, Hats & Saved Outfits** | **Classic Red**, **Sakura Pink**, **Sage Moss**, **Autumn Amber**, and **Lavender Mist**, plus **Auto-Seasonal** / **Daily Surprise** / manual hats, **Custom Pet Name**, and 1-click **Saved Outfit** presets. |
| 🍓 **Give Treat Easter Eggs** | Feed Sprout a wild forest strawberry from the app or tray menu for **4 rotating surprises**: **Berry Glow** (sparkle ring), **Mini Baby Sprout** friend, **Rainbow & Butterflies**, and **Sugar Zoomies**! |
| 💖 **Friendship Levels & Unlockables** | Level up with every head pat (`Lv.1` to `Lv.5`), unlocking the **Golden Crown** hat at 100 pats and **Rainbow Sparkle Hearts** at 500 pats! |
| 🌦 **Live Local Weather & Severe Alerts** | Powered by free **Open-Meteo** + official **US National Weather Service (`api.weather.gov`)** with zero API keys! Sunglasses in warm sun, leaf umbrella in rain, knit scarf when chilly, **lightning bolts** during storms, a **swirling tornado funnel** during tornado warnings, and a **silly fly-away & waddle-back** skit on windy days! |
| 🎙 **"On Air" / Discord & Call Mode** | Automatically detects active Windows mic or webcam usage (**Discord**, **Zoom**, **Teams**, **Slack**, **Webex**, **OBS**) and puts a cozy **headset & boom mic** on Sprout with a pulsing `ON AIR` pill on Clock view (keeping Pet view's corner clear for weather alerts). |
| 🧪 **PC Potions View & Game Auto-Quiet** | Optional 3rd screen mode showing live Windows **CPU**, **RAM**, and **GPU** stats as bubbling apothecary potion bottles on a wooden shelf. Fullscreen games automatically pause nudges & non-urgent tray alerts (urgent NWS weather alerts still come through!) and show `Playing <Game>` on Clock view. |
| 🎵 **Windows "Now Playing" & Dance Mode** | Shows a scrolling `♪ Song - Artist` pill on **Cozy Clock** whenever Spotify, YouTube, or Apple Music is playing, and Sprout happily **dances with floating music notes** (even while wearing the headset in a Discord call!). |
| 👆 **Customizable Touch Gestures & Tray** | Single tap to pet Sprout, and customize **Double-Tap** & **Long-Press** actions (cycle **Pet / Clock / Potions**, toggle Clock, start/stop **25m Focus**, or Tuck In / Wake Up), plus quick actions right in the Windows system tray menu! |
| ⏱ **Focus Buddy, Countdowns & Reminders** | Wire-rimmed reading glasses + top countdown bar with confetti at `0:00`, **Event Countdown** pills on Clock view, speech-bubble notes, repeating daily reminders, and gentle hydration & stretch nudges. |
| ⚡ **Update Drawer, Bundled Firmware & USB Flasher** | Prominent top-bar **Update** button, live **Cube firmware version pill**, `sprout-firmware.bin` bundled inside **`Sprout.exe`** for reliable one-click **wireless Wi-Fi OTA**, automatic **GitHub Releases** updates, and a built-in first-time USB flasher! |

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
