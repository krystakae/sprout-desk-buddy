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
| **Stock Omissions** | No factory speaker/buzzer, microphone, accelerometer/IMU, battery, or SD slot (see **Optional Maker Mods** below to add a Buzzer & `MPU-6050` IMU!) |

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


---

## Verified `SparkleIOT XH-32S` (`FCC ID: 2BCLR-XH32S`) 38-Pin Map & Datasheet Errata

If you go looking up the **`SparkleIOT MODEL: XH-32S (WIFI+BT N4RX)`** module online or in its FCC filing (**`FCC ID: 2BCLR-XH32S`**), watch out for two confusing vendor document bugs we uncovered while reverse-engineering this board:

> [!WARNING]
> **Vendor Datasheet Errata (`2BCLR-XH32S`):**
> 1. **FCC User Manual (`User-manual-8107497.pdf`):** SparkleIOT's 18-page FCC manual is a mishmash copy-pasted from three completely different chips! Pages 1-5 claim a single-core ESP8266 (`Tensilica L106`), Pages 6-13 paste a **41-pin `ESP32-S3-WROOM-1`** pin table (`IO35..IO48`), and Pages 14-15 reference `XH-C2F`. **Do not use that 41-pin table!**
> 2. **SparkleIOT Schematic (`XH-32S_V1.0.pdf`):** Correctly shows the **38-pin (`JP1..JP38`) `ESP32-D0WD-V3`** internal circuit, except `JP38` (top-right corner pad) has a net-label typo saying `GPIO2`; on the real module and PCB, **Pin 38 is `GND`**.

As confirmed by the FCC attestation letter (`XH-32S` = `ESP-32E` / `ESP-32UE` / `ESP-32S`), `esptool flash_id` (`ESP32-D0WD-V3`, 4 MB Flash, 40 MHz crystal), and physical trace inspection on `TV-MINER v1.0`, the **`XH-32S` uses the standard 38-pin `ESP32-WROOM-32E` footprint** (`1.27 mm` pad pitch: **14 left**, **10 bottom**, **14 right**):

### Left Edge (Top-Left `Pin 1` -> Bottom-Left `Pin 14`)

| Pad # | Position | ESP32 Signal | `TV-MINER v1.0` Status / Notes |
| :---: | :--- | :--- | :--- |
| **1** | 1st from Top-Left | **`GND`** | Ground plane |
| **2** | 2nd from Top-Left | **`3V3`** | 3.3V main rail (decoupling cap right beside Pin 2) |
| **3** | 3rd from Top-Left | **`EN`** | Chip Enable / Reset (`RST` tactile button + `CH340C` auto-reset) |
| **4** | 4th from Top-Left | `SENSOR_VP` (`GPIO 36`) | Unused (input-only, ADC1_CH0) |
| **5** | 5th from Top-Left | `SENSOR_VN` (`GPIO 39`) | Unused (input-only, ADC1_CH3) |
| **6** | 6th from Top-Left | `GPIO 34` | Unused (input-only, ADC1_CH6) |
| **7** | 7th from Top-Left | `GPIO 35` | Unused (input-only, ADC1_CH7) |
| **8** | 8th from Top-Left | **`GPIO 32`** | **USED:** Top Touch Pad (`TC` -> `R12` -> `GPIO 32` / `Touch T9`) |
| **9** | 6th from Bot-Left | `GPIO 33` | Free full GPIO (leave open as buffer pad next to `GPIO 32` touch) |
| **10** | **5th from Bot-Left** | **`GPIO 25`** | **FREE (Mod: Buzzer `+`)** - Full GPIO + DAC1 + PWM, no boot glitch |
| **11** | 4th from Bot-Left | `GPIO 26` | Free full GPIO + DAC2 (left open as spacing gap between `25` & `27`) |
| **12** | **3rd from Bot-Left** | **`GPIO 27`** | **FREE (Mod: `MPU-6050 SDA`)** - Full GPIO + I2C, no boot glitch |
| **13** | 2nd from Bot-Left | **`GPIO 14`** | **USED:** `TFT_SCLK` (ST7789 SPI Clock) |
| **14** | 1st from Bot-Left | `GPIO 12` (`MTDI`) | Unused - **Avoid!** Strapping pin (`VDD_SDIO` flash voltage; must stay LOW at boot) |

### Bottom Edge (Left `Pin 15` -> Right `Pin 24`)

| Pad # | ESP32 Signal | `TV-MINER v1.0` Status / Notes |
| :---: | :--- | :--- |
| **15** | **`GND`** | Ground |
| **16** | **`GPIO 13`** | **USED:** `TFT_MOSI` (ST7789 SPI Data) |
| **17-22** | `GPIO 9, 10, 11, 6, 7, 8` | **DO NOT USE:** Occupied internally by 4 MB SPI Flash |
| **23** | **`GPIO 15`** (`MTDO`) | **USED:** `TFT_CS` (ST7789 Chip Select + boot strapping) |
| **24** | **`GPIO 2`** | **USED:** `TFT_DC` (ST7789 Data/Command + boot strapping) |

### Right Edge (Top-Right `Pin 38` by U.FL -> Bottom-Right `Pin 25`)

| Pad # | Position | ESP32 Signal | `TV-MINER v1.0` Status / Notes |
| :---: | :--- | :--- | :--- |
| **38** | 1st from Top-Right | **`GND`** | Ground plane (right beside U.FL antenna notch) |
| **37** | 2nd from Top-Right | `GPIO 23` | Free on `TV-MINER v1.0` (used only on `nmtv154_vspi` sub-revision) |
| **36** | **3rd from Top-Right** | **`GPIO 22`** | **FREE (Mod: `MPU-6050 SCL`)** - Default ESP32 I2C `SCL`, no boot glitch |
| **35** | 4th from Top-Right | **`TXD0` (`GPIO 1`)** | **USED:** UART0 TX -> `R1` -> `CH340C` USB-Serial |
| **34** | 5th from Top-Right | **`RXD0` (`GPIO 3`)** | **USED:** UART0 RX -> `R3` -> `CH340C` USB-Serial |
| **33** | 6th from Top-Right | **`GPIO 21`** | **USED:** `TFT_PWER_PIN` (held `LOW` to power LCD - **cannot** be used for I2C!) |
| **32** | 7th from Top-Right | `NC` | Internally unconnected |
| **31** | 8th from Top-Right | **`GPIO 19`** | **USED:** `TFT_BL` (active-LOW backlight PWM) |
| **30** | 6th from Bot-Right | `GPIO 18` | Free on `TV-MINER v1.0` (used only on `nmtv154_vspi` sub-revision) |
| **29** | 5th from Bot-Right | `GPIO 5` | Free on `TV-MINER v1.0` (strapping pin) |
| **28** | 4th from Bot-Right | `GPIO 17` | Free full GPIO |
| **27** | 3rd from Bot-Right | `GPIO 16` | Free full GPIO |
| **26** | 2nd from Bot-Right | `GPIO 4` | Free full GPIO |
| **25** | 1st from Bot-Right | **`GPIO 0`** | **USED:** `BOOT` pads on back of PCB (pull LOW at power-on for ROM flash mode) |

---

## Optional Maker Mods: Adding a Buzzer (`YMD-12095`) & `MPU-6050` Accelerometer (`GY-521`)

Sprout ships **2 separate firmware options** (v1.4.0+) so unmodified stock cubes and hardware-modded cubes each get a clean, tailored build:

1. **Option 1 - Standard Firmware (`nmtv154` / `sprout-firmware.bin`):** Default for unmodified **NM-TV-1.54** cubes. Beeper and `MPU-6050` drivers are compiled out completely (`SPROUT_ENABLE_SENSORS=0`), so `GPIO 25`, `GPIO 27`, and `GPIO 22` are never touched.
2. **Option 2 - Beeper + `MPU-6050` Mod Firmware (`nmtv154_sensors` / `sprout-firmware-sensors.bin`):** Select **Beeper + MPU-6050 Mod** in **⚙ Settings -> Wi-Fi & Weather** (for either **First-Time USB Flash** or **Wireless Wi-Fi OTA**, or pass `-Sensors` to `flash_cube.ps1` / `ota_update.ps1`). Once flashed, quiet auto-updates automatically keep your cube on the Mod firmware!
   * **Mini Piezo / Electronic Buzzer (`GPIO 25`):** Drives `YMD-12095` 12x9.5mm and 3.3V piezo buzzers using a warm **Kawaii Glide Synth** (`220-880 Hz` smooth pitch glides + **Whisper / Cozy / Bright** PWM softness levels!) for species-specific cute voices (Dog, Kitty, Bunny, Raccoon, Sprout), Sing/Birthday songs, soundboard chirps, focus victories, and top-of-hour pips, with **1-click Silence** in the top bar & tray menu!
   * **`MPU-6050` 6-Axis Accelerometer + Gyroscope (`GY-521`, `SDA=27`, `SCL=22`):** Adds a simple **guided 3-step animated Accelerometer Calibration wizard** (Flat -> Tilt Left -> Tilt Forward + live 3D mirror test), live tilt/lean parallax & sloshing PC Potion jars, a **Rolling Meadow Toy** (berry, carrot, cookie, tennis ball, or yarn ball that rolls when tilted past ~22 deg for your buddy to chase & catch!), playful **steep-tilt balance & roly-poly tumbles**, **snowglobe / sparkle shake swirls** with dizzy stars, **desk knock / side-tap curious `"?"` peeks**, optional flip-face-down to nap, and optional auto-rotation (`0 / 90 / 180 / 270 deg`)!

### Annotated Soldering Diagrams

#### Front (ESP32 Side): Signal Pads (`GPIO 25`, `GPIO 27`, `GPIO 22`), `GND` & Foam-Tape Zone
![Annotated front of TV-MINER v1.0 PCB showing exact solder pads for Buzzer GPIO 25, MPU-6050 SDA GPIO 27, SCL GPIO 22, GND, and mounting zone](images/pcb-mod-front-wiring.jpg)

#### Back (CH340C / Regulator Side): Easiest Large `3.3V` & `GND` Pads
![Annotated back of TV-MINER v1.0 PCB showing large AMS1117-3.3 regulator tab for 3.3V MPU-6050 VCC and bottom leg for GND](images/pcb-mod-back-power.jpg)

#### Completed Mod Example: Mounted `MPU-6050` (`GY-521`) & Buzzer Leads Soldered
![Completed front-side wiring on TV-MINER v1.0 PCB with GY-521 MPU-6050 mounted on the XH-32S shield and wired to 3.3V, GND, GPIO 22 SCL, GPIO 27 SDA, plus red and black buzzer leads on GPIO 25 and GND](images/pcb-mod-completed-wiring.jpg)

*Real-hardware reference build using front-side `3.3V` (`Pin 2`, purple wire), upper USB-C shield `GND` (black wire), `GPIO 22` (`SCL`, gray wire), `GPIO 27` (`SDA`, white wire), and buzzer leads on `GPIO 25` (`+`, red wire) and lower USB-C shield `GND` (`-`, black wire).*

### Exact Wire-by-Wire Solder Map (Only 6 Thin Wires Total!)

We deliberately picked ESP32 pads counted **3 or 5 pads from a corner** with **an empty buffer pad on both sides** of every left-edge joint, so no two soldered ESP32 pads ever sit next to each other:

| Part & Pin | Wire To | Exact Physical Pad Location on `TV-MINER v1.0` |
| :--- | :--- | :--- |
| **Buzzer `Red (+)`** | **`GPIO 25`** | `XH-32S` **Left edge, 5th pad up from Bottom-Left** (`Pin 10`) |
| **Buzzer `Black (-)`** | **`GND`** | Large silver oval **USB-C shield `GND` pad** on Front right (or `AMS1117` bottom leg on Back) |
| **`MPU-6050 VCC`** | **`3.3V`** | **Easiest:** Huge **Left Tab** of the `AMS1117-3.3` regulator on **Back** *(or `Pin 2`: 2nd from Top-Left on Front)* |
| **`MPU-6050 GND`** | **`GND`** | Large silver oval **USB-C shield `GND` pad** on Front right (can share with Buzzer `Black -`) |
| **`MPU-6050 SCL`** | **`GPIO 22`** | `XH-32S` **Right edge, 3rd pad down from Top-Right** (`Pin 36`, just below the round U.FL jack) |
| **`MPU-6050 SDA`** | **`GPIO 27`** | `XH-32S` **Left edge, 3rd pad up from Bottom-Left** (`Pin 12`, 1 empty pad below `GPIO 25`) |
| `MPU-6050 XDA, XCL, AD0, INT` | *Leave open* | Not needed! Onboard pull-down sets I2C address `0x68` automatically (`0x69` also supported) |

### Practical Soldering, Volume & Fit Tips Inside the Cube Shell

1. **Skip bulky 2.54mm header pins:** Do not solder the black plastic right-angle pin header onto the `GY-521` board; solder thin **28-30 AWG silicone or enameled magnet wire** directly into the `VCC`, `GND`, `SCL`, and `SDA` plated holes so everything tucks easily inside the `45 x 35 x 40 mm` yellow shell.
2. **Pre-tin & keep iron touches short (~1-2 sec):** Put a tiny dab of flux on `Pin 10`, `Pin 12`, and `Pin 36`, pre-tin your stripped 1 mm wire tip, and tack it lightly onto the castellated pad without bridging to the metal RF shield.
3. **Rigidly mount & insulate the `MPU-6050`:** Put a layer of **Kapton tape** (or electrical tape) under the `GY-521` so none of its bottom vias/pins can touch metal, then stick it **flat onto the silver `XH-32S` metal shield** using **double-sided foam tape** inside the blue rectangle shown above.
   * **Keep the black PCB antenna strip at the very top completely clear** of wires, boards, and buzzer magnets/metal so your 2.4 GHz Wi-Fi stays strong!
   * Don't stress about exact mounting alignment or which way the `GY-521` board faces inside the shell: once the cube is closed, click **Calibrate Accelerometer** in **⚙ Settings -> Beeper & Motion**! A simple animated 3-step guide (`1. Flat` -> `2. Tilt Left` -> `3. Tilt Forward`, followed by a live 3D tilt test) automatically maps your exact 3D Up / Left / Forward axes and saves them to flash!
4. **Taming buzzer loudness:**
   * Sprout drives `GPIO 25` with a warm 10-bit PWM glide synth and lets you choose **Whisper**, **Cozy**, or **Bright** softness directly in **⚙ Settings -> Beeper & Motion** (plus 1-click Silence in the top bar & tray).
   * **Cozy desk pro-tip:** If your `YMD-12095` is still louder than you like inside the shell, put a small square of **Kapton or masking tape over the pinhole** on the face of the buzzer (or wire an optional **`100-220 ohm` resistor** inline with the Red `+` wire) to warm up the tone even further!
   * **Never** wire an active buzzer's Red (`+`) wire directly to `5V` and Black (`-`) to an ESP32 GPIO without an NPN transistor (`5V - 3.3V = 1.7V` will back-feed the GPIO protection diode). Wiring **Red (`+`) -> `GPIO 25`** and **Black (`-`) -> `GND`** is 100% 3.3V-safe with zero standby current.
