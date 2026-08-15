# CYD WiFi NTP Clock — Project Brief

## Current Status (as of 2026-08-15)
**COMPLETE and working on hardware.** Boots to a live clock in ~2 s.
- Two clock modes, cycle by **tapping the touchscreen**:
  - **Digital:** `HH:MM:SS` (green, Font 7) + date line (cyan, Font 4)
  - **Analog:** circle face with white hour hand (5px), cyan minute hand (3px), red second hand (1px); efficient erase/redraw — no full screen clear per tick
- WiFi credentials live in `src/secrets.h` (gitignored — copy `src/secrets.example.h`)
- NTP synced to `pool.ntp.org`, timezone ICT-7 (Ho Chi Minh City, UTC+7, no DST)
- Color config confirmed working: `ILI9341_2_DRIVER` + `TFT_INVERSION_ON` + `TFT_BGR`
- Rotation: `setRotation(1)` (landscape, correct orientation)

---

## Hardware
- **Board:** ESP32-2432S028 ("Cheap Yellow Display" / CYD), **TWO-USB variant** (USB-C + micro-USB)
- **MCU:** ESP32-WROOM-32, board id `esp32dev`, 4MB flash
- **Display:** 2.8" 240×320 TFT (`TPM408-2.8`), driver `ILI9341_2_DRIVER`
- **Flash port:** micro-USB (CH340 chip). USB-C does NOT route through CH340 — use micro-USB for flashing.
- **Touch:** XPT2046 on its own HSPI bus (CLK 25, MISO 39, MOSI 32, CS 33, IRQ 36). The TFT runs on VSPI routed to pins 12/13/14/15, so the two do not contend.

---

## Toolchain
- VS Code + PlatformIO extension
- **Never edit** `TFT_eSPI/User_Setup.h` — all config is via `platformio.ini` build flags.
- On `pipo-PC2` PlatformIO lives in a venv, not on PATH: `/home/pipo/.platformio-venv/bin/pio`.
- The user must be in the `dialout` group to reach `/dev/ttyUSB0` (done, but only takes effect after a logout/login; `sudo chmod 666 /dev/ttyUSB0` is the stopgap after each replug).

---

## Quick commands
```bash
PIO=/home/pipo/.platformio-venv/bin/pio
$PIO run                          # compile only
$PIO run -t upload                # flash
$PIO device monitor               # serial @ 115200
$PIO run -t upload -t monitor     # flash + monitor in one go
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
- `setup()` — init TFT → init touch → connect WiFi → `startNTP()` (non-blocking) → straight into `loop()`
- `loop()` — polls touch (`tft.getTouch`) on rising edge → calls `switchMode()` → calls `drawDigital()` or `drawAnalog()`, 250ms refresh
- `drawAnalog()` — erase/redraw hands only (not full screen); `firstDraw` flag skips erase on first frame; `drawHourMarkers()` repairs face after erase
- `calcHand()` — polar→cartesian from clock center; `drawThickLine()` — N parallel lines perpendicular to the hand direction

---

## Key gotchas for this specific board
- **2-USB CYD always needs:** `ILI9341_2_DRIVER` + `TFT_INVERSION_ON` + `TFT_BGR` — most online examples omit these and show wrong/negative colors.
- **2.4 GHz WiFi only** — ESP32 cannot connect to 5 GHz. The house router is dual-band: the PC may sit on its 5 GHz radio while the board associates with the 2.4 GHz one. Same SSID and password either way, so a PC that is online is not proof the board can connect.
- **Never use `ts.touched()` on this panel.** Pressure is `z = Z1 + 4095 - Z2`; this panel idles at **z ≈ 590**, which is already above the XPT2046 library's internal `Z_THRESHOLD` of 300, so `touched()` is stuck `true` forever. A real press reads **z ≈ 2600**. Compare `getPoint().z` against `TOUCH_Z_MIN` (1500) in `config.h` instead.
- Construct `XPT2046_Touchscreen` **without** the IRQ pin. With a tirq pin the library gates `update()` on `isrWake` and only re-arms on a PENIRQ falling edge; PENIRQ idles asserted here, so polling is the dependable path.
- Poll touch far faster than the redraw rate — at a 250 ms cadence a quick tap lands between samples and is lost. `loop()` polls at 20 ms and redraws every 250 ms.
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
Check SSID/password in `src/secrets.h`, confirm the board is seeing a 2.4 GHz radio.

### E. Time stuck at 1970
NTP blocked — servers are set in `config.h` (`NTP_SERVER`/`2`/`3`). WiFi must be connected first.

### E2. Slow startup — **never block on `getLocalTime()`**
`getLocalTime(info)` defaults to a **5000 ms** timeout (`Arduino.h:222`). The original
`syncNTP()` looped on it with an extra `delay(500)`, costing 5.5 s per failed attempt
for up to 20 attempts — measured **~62 s** of dead "Syncing time..." screen at boot.
Fixed by starting SNTP without waiting and polling with `getLocalTime(&t, 0)` in
`loop()`, which returns immediately. Boot is now **~2.0 s**:
`WiFi 0.9 s → setup() done 1.27 s → first valid time 2.02 s`.

### F. Upload fails
Use micro-USB (not USB-C). Install CH340 driver if no COM port appears.

---

## Potential future upgrades
- Add a second NTP server fallback (`configTzTime` supports multiple servers)
- Display WiFi signal strength or IP address on screen
- Add touch to cycle display modes (clock / weather / stopwatch)
- OTA update support via `ArduinoOTA`
- Store WiFi credentials in NVS/Preferences instead of hardcoded
