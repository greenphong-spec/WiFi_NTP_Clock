# CYD WiFi NTP Clock — Project Brief

## Current Status (as of 2026-06-09)
**COMPLETE and working on hardware.**
- Two clock modes, cycle by **tapping the touchscreen**:
  - **Digital:** `HH:MM:SS` (green, Font 7) + date line (cyan, Font 4)
  - **Analog:** circle face with white hour hand (5px), cyan minute hand (3px), red second hand (1px); efficient erase/redraw — no full screen clear per tick
- WiFi connects to SSID `Phong Linh` (credentials in `src/main.cpp`)
- NTP synced to `pool.ntp.org`, timezone ICT-7 (Ho Chi Minh City, UTC+7, no DST)
- Color config confirmed working: `ILI9341_2_DRIVER` + `TFT_INVERSION_ON` + `TFT_BGR`
- Rotation: `setRotation(1)` (landscape, correct orientation)

---

## Hardware
- **Board:** ESP32-2432S028 ("Cheap Yellow Display" / CYD), **TWO-USB variant** (USB-C + micro-USB)
- **MCU:** ESP32-WROOM-32, board id `esp32dev`, 4MB flash
- **Display:** 2.8" 240×320 TFT (`TPM408-2.8`), driver `ILI9341_2_DRIVER`
- **Flash port:** micro-USB (CH340 chip). USB-C does NOT route through CH340 — use micro-USB for flashing.
- Touch is wired but NOT used in this project.

---

## Toolchain
- VS Code + PlatformIO extension
- **Never edit** `TFT_eSPI/User_Setup.h` — all config is via `platformio.ini` build flags.

---

## Quick commands
```bash
pio run                          # compile only
pio run -t upload                # flash
pio device monitor               # serial @ 115200
pio run -t upload -t monitor     # flash + monitor in one go
```

---

## Current `platformio.ini`
```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200

lib_deps =
    bodmer/TFT_eSPI@^2.5.43

build_flags =
    -DUSER_SETUP_LOADED=1
    -DILI9341_2_DRIVER=1
    -DTFT_WIDTH=240
    -DTFT_HEIGHT=320
    -DTFT_MISO=12
    -DTFT_MOSI=13
    -DTFT_SCLK=14
    -DTFT_CS=15
    -DTFT_DC=2
    -DTFT_RST=-1
    -DTFT_BL=21
    -DTFT_BACKLIGHT_ON=HIGH
    -DTOUCH_CS=33
    -DSPI_FREQUENCY=55000000
    -DSPI_READ_FREQUENCY=16000000
    -DSPI_TOUCH_FREQUENCY=2500000
    -DLOAD_GLCD=1
    -DLOAD_FONT2=1
    -DLOAD_FONT4=1
    -DLOAD_FONT6=1
    -DLOAD_FONT7=1
    -DLOAD_FONT8=1
    -DTFT_INVERSION_ON=1
    -DTFT_RGB_ORDER=TFT_BGR
```

---

## Current `src/main.cpp` structure
- `WIFI_SSID` / `WIFI_PASS` — hardcoded at top (do not move to header)
- `NTP_SERVER = "pool.ntp.org"`, `TZ_INFO = "ICT-7"`
- `connectWiFi()` — shows "Connecting WiFi..." on screen, 20s timeout
- `setup()` — init TFT → connect WiFi → `configTzTime()` → wait for NTP sync → clear screen
- `loop()` — polls touch (`tft.getTouch`) on rising edge → calls `switchMode()` → calls `drawDigital()` or `drawAnalog()`, 250ms refresh
- `drawAnalog()` — erase/redraw hands only (not full screen); `firstDraw` flag skips erase on first frame; `drawHourMarkers()` repairs face after erase
- `calcHand()` — polar→cartesian from clock center; `drawThickLine()` — N parallel lines perpendicular to the hand direction

---

## Key gotchas for this specific board
- **2-USB CYD always needs:** `ILI9341_2_DRIVER` + `TFT_INVERSION_ON` + `TFT_BGR` — most online examples omit these and show wrong/negative colors.
- **2.4 GHz WiFi only** — ESP32 cannot connect to 5 GHz.
- TFT, touch, and SD share one SPI bus — account for this if adding touch or SD later.

---

## Debug ladder (for future changes)

### A. Screen black / backlight off
GPIO 21 is backlight. If still black after rebuild, try `-DST7789_DRIVER=1` instead of `-DILI9341_2_DRIVER=1`.

### B. Wrong colors
- Photo negative (white background): toggle `-DTFT_INVERSION_ON=1` (add/remove).
- Red/blue swapped: toggle `-DTFT_RGB_ORDER` between `TFT_BGR` and `TFT_RGB`.
- Our confirmed working combo: `TFT_INVERSION_ON` ON + `TFT_BGR`.

### C. Upside down
Change `tft.setRotation(1)` to `3` in `setup()`.

### D. WiFi fails
Check SSID/password, confirm 2.4 GHz band. SSID is `Phong Linh`.

### E. Time stuck at 1970
NTP blocked — try `"vn.pool.ntp.org"` or `"time.google.com"`. WiFi must be connected first.

### F. Upload fails
Use micro-USB (not USB-C). Install CH340 driver if no COM port appears.

---

## Potential future upgrades
- Add a second NTP server fallback (`configTzTime` supports multiple servers)
- Display WiFi signal strength or IP address on screen
- Add touch to cycle display modes (clock / weather / stopwatch)
- OTA update support via `ArduinoOTA`
- Store WiFi credentials in NVS/Preferences instead of hardcoded
