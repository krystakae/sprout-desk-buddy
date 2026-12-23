# NM-TV-1.54 (`TV-MINER v1.0`) Hardware & Hacking Guide

Want to turn one of those cute $15 **NM-TV-1.54** mini desktop bitcoin lottery miners into your own custom ESP32 desk pet, clock, or IoT display? Everything we reverse-engineered and verified on real hardware is documented right here so you don't hit the same gotchas we did!

---

## Hardware Summary

| Component | Verified Details |
| :--- | :--- |
| **PCB Silkscreen** | `TV-MINER v1.0` (NMMiner / NM-TV-1.54 mini cube) |
| **MCU Module** | **SparkleIOT XH-32S** (`ESP32-D0WD-V3`, dual-core 240 MHz, 4 MB Flash, 520 KB SRAM, **no PSRAM**, standard ESP-WROOM-32 pinout) |
| **USB-to-Serial** | **CH340C** over rear USB-C (needs Windows CH340 driver + a **data-capable** USB-C cable) |
| **Display** | 1.54" **240x240** IPS LCD (`ST7789` over SPI, **not** a touchscreen) |
| **Top Input** | Single capacitive copper foil pad inside top lid wired to pad **`TC`** -> `R12` -> **`GPIO 32` (`Touch T9`)** |
| **Not Included** | No speaker/buzzer, no microphone, no accelerometer/IMU, no battery, no SD slot |

---

## Annotated PCB Reference

### Back of PCB: Boot Pads, Reset Button, CH340C & LCD FPC
![Back of TV-MINER v1.0 PCB showing BOOT pads, RST button, CH340C, and LCD FPC](images/pcb-back-boot-pads.jpg)

### Front of PCB: ESP32 `XH-32S` & Top Capacitive Touch Trace (`TC` -> `R12` -> `GPIO 32`)
![Front of TV-MINER v1.0 PCB showing TC pad traced through R12 to GPIO 32](images/pcb-front-tc-trace.jpg)

---

## Verified Display & Pinout (`TFT_eSPI` + PlatformIO)

Use these exact `build_flags` in `platformio.ini`:

```ini
-D USER_SETUP_LOADED=1
-D ST7789_DRIVER=1
-D TFT_WIDTH=240
-D TFT_HEIGHT=240
-D TFT_RGB_ORDER=TFT_BGR     ; <-- CRITICAL! TFT_RGB swaps red and blue on this panel!
-D TFT_INVERSION_ON=1
-D TFT_MISO=-1
-D TFT_MOSI=13
-D TFT_SCLK=14
-D TFT_CS=15
-D TFT_DC=2
-D TFT_RST=-1
-D TFT_BL=19
-D TFT_BACKLIGHT_ON=LOW      ; Active LOW PWM dimming (duty 0 = full bright, 255 = off)
-D SPI_FREQUENCY=40000000
-D SPI_READ_FREQUENCY=20000000
-D TFT_PWER_PIN=21           ; Must be driven LOW before tft.init() to power the LCD!
-D TOUCH_PIN=32              ; Capacitive Touch Channel 9 (T9)
```

Before calling `tft.init()`, enable the LCD power rail:

```cpp
pinMode(TFT_PWER_PIN, OUTPUT);
digitalWrite(TFT_PWER_PIN, LOW); // Active LOW turns on the display rail
delay(40);
```

> [!NOTE]
> **Sub-revision fallback:** A few NM-TV-1.54 batches route standard VSPI pins instead (`MOSI=23`, `SCLK=18`, `CS=5`, `DC=16`, `RST=17`). We include a ready-to-use `[env:nmtv154_vspi]` environment in `firmware/platformio.ini` if your screen stays dark with the primary pinout.

---

## Hard-Won Gotchas & Fixes

### 1. First-Time Flashing: Bridging the Unpopulated `BOOT` Pads (`--before no-reset`)
On `TV-MINER v1.0`, the `CH340C` auto-reset circuit reliably pulses **`EN` (RST)** via RTS, but **does NOT pull `GPIO 0` LOW**, so standard `esptool` / PlatformIO uploads fail with:

```text
Failed to connect to ESP32: Wrong boot mode detected (0x13)!
```

And because the **`BOOT`** button footprint on the back of the PCB is **unpopulated** (two bare silver solder pads right below the `RST` tactile switch, highlighted in red above), you enter download mode manually **once**:

1. Gently slide open the yellow cube shell to expose the back of the PCB.
2. **Unplug** the USB-C cable.
3. Use tweezers (or a small piece of wire/paperclip) to **bridge the two `BOOT` solder pads** next to the circle below `RST`.
4. While holding the bridge, **plug the USB-C cable firmly in** (~1 second), then **release the bridge** (do *not* leave it shorted, or USB may fail to enumerate!).
5. The screen will stay dark, which means your ESP32 is now sitting in ROM download mode!
6. Flash using **`--before no-reset`** (so `esptool` does **not** toggle RTS and reset the chip back out of download mode!):
   * **Easiest way:** Open the **Sprout Companion App** > **Wi-Fi & Weather** tab > click **🔌 First-Time USB Flash** (it handles `--before no-reset` automatically!).
   * **CLI way:** Run `.\scripts\flash_cube.ps1 -NoReset -Port COM4`.

**Good news:** Once Sprout is flashed this **one time** and connected to your 2.4 GHz Wi-Fi, **all future updates happen wirelessly over Wi-Fi OTA** (`⚡ Update Cube` in the app or `http://sprout.local/ota`). **You never have to open the cube again!**

### 2. Red & Blue Swapped (`TFT_RGB_ORDER=TFT_BGR`)
This 1.54" ST7789 panel uses **BGR** sub-pixel order. If red mushrooms look blue and brown log cabins look cyan, make sure `-D TFT_RGB_ORDER=TFT_BGR` is set!

### 3. `arduino-esp32 4.0.0` (`espressif32@9.0.0`) Touch Sensor Bug (`touchRead(32)` returns `0`)
The top touch sticker connects via a single black wire to pad **`TC`**, through series resistor **`R12`**, directly to **`GPIO 32` (`T9`)**. There is **no** external touch IC (the two 3-pin SOT-23 parts on the back are the LCD power and backlight switches).

In `arduino-esp32` **4.0.0** (ESP-IDF 5.5/6.0), an upstream core bug omits `SOC_TOUCH_SENSOR_NUM` in `esp32-hal-gpio.c`, causing `digitalPinToTouchChannel(32)` to return `-1` and `touchRead(32)` to **always return `0`**.

**Our fix** (see [`firmware/src/touch.h`](../firmware/src/touch.h)):
* Bypass `touchRead()` and initialize ESP-IDF's native **`driver/touch_sens.h`** directly on **Channel 9 (`GPIO 32`)**.
* Read **`TOUCH_CHAN_DATA_TYPE_RAW`** directly (baseline ~1700 untouched; drops sharply when tapped through the plastic shell) so rapid **double-taps** separate cleanly without hardware smooth-filter lag!

### 4. `TFT_eSPI` on `espressif32@9.0.0` (`VSPI_HOST` undeclared)
ESP-IDF 5.5+ removed the deprecated `VSPI_HOST` / `HSPI_HOST` aliases. Adding `-D VSPI_HOST=SPI3_HOST` and `-D HSPI_HOST=SPI2_HOST` in `platformio.ini` lets `TFT_eSPI@2.5.43` compile cleanly with zero library patches.

### 5. No PSRAM: Flicker-Free Rendering in 23 KB RAM
The ESP32-D0WD-V3 has **no PSRAM** (520 KB SRAM total). A full 240x240 16-bit sprite eats 115 KB, which is too tight alongside Wi-Fi + HTTP + OTA. Instead, Sprout uses a **banded strip `TFT_eSprite` of `240x48` pixels** (only **22.5 KB**!), rendering 5 horizontal bands per frame for buttery-smooth, 100% flicker-free animations while keeping **~184 KB of free heap**!
