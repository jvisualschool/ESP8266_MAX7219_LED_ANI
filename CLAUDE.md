# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Upload (arduino-cli)

```bash
# Compile the main animation sketch
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ESO8266_MAX7219_30ANI

# Upload (adjust port as needed)
arduino-cli upload -p /dev/cu.usbserial-10 --fqbn esp8266:esp8266:nodemcuv2 ESO8266_MAX7219_30ANI

# Monitor serial output
arduino-cli monitor -p /dev/cu.usbserial-10 --config baudrate=115200
```

The same commands work for `HW_Detector/` and `MainApp/` by replacing the sketch directory.

### Required Libraries
- `MD_MAX72XX` v3.5.1+
- `ESP8266 and ESP32 OLED driver for SSD1306 displays` v4.6.2+
- `MD_Parola` (MainApp only)
- `ArduinoJson` (MainApp only)

## Project Structure

| Path | Purpose |
|---|---|
| `ESO8266_MAX7219_30ANI/` | **Active main sketch** — 30 standalone animations |
| `MainApp/` | Wi-Fi weather dashboard using MD_Parola for scrolling text |
| `HW_Detector/` | Diagnostic utility to identify your MAX7219 module type |
| `index.html` | Browser-based simulator to preview animations without hardware |
| `versions/` | Legacy snapshots |

## Architecture

### Main sketch (`ESO8266_MAX7219_30ANI.ino`)

The `loop()` fires every 100 ms and calls the current animation function, then calls `mx.update()` and `updateOLED()`. After `MODE_DURATION` (10 s) the mode index increments cyclically through all 30.

Each animation is a self-contained function (`aniMatrixRain()`, `aniHeartPulse()`, etc.) using `static` local variables to persist frame state between calls. Adding a new animation means writing one such function and adding it to the `switch` in `loop()` plus entries in `modeNames[]` and `modeNamesEng[]`.

### `sPoint()` — Hardware Remapping

The four 8×8 panels are physically wired in order `[3][4][1][2]` rather than `[1][2][3][4]`. The wrapper `sPoint(y, x, state)` compensates by applying `remapX = (x + 16) % 32` before calling `mx.setPoint()`. **All animation code must use `sPoint()` instead of `mx.setPoint()` directly.**

### OLED Display

OLED uses the `SSD1306Wire` library over software I2C (SDA=D5, SCL=D6). Korean font is unsupported, so the sketch maintains two parallel name arrays: `modeNames[]` (Korean, for Serial/internal use) and `modeNamesEng[]` (English, rendered to OLED).

### `HARDWARE_TYPE` Setting

Chinese MAX7219 modules vary by manufacturer. If the display appears mirrored or fully lit, use `HW_Detector/` to auto-cycle through `FC16_HW`, `GENERIC_HW`, `ICSTATION_HW`, and `PAROLA_HW` and find the correct one, then update the `#define HARDWARE_TYPE` in the main sketch. The current active value is `ICSTATION_HW`.

### MainApp vs. Main Sketch

`MainApp/` is a separate, independent sketch (not used in normal operation). It adds Wi-Fi, NTP time sync, and OpenWeatherMap API calls via `MD_Parola` scrolling text. Its credentials live in `MainApp/config.h` — **this file must not be committed with real credentials.**

## Security Warning

`MainApp/config.h` currently contains a hardcoded Wi-Fi password and OpenWeatherMap API key. Add it to `.gitignore` and use a `config.h.example` template instead.
