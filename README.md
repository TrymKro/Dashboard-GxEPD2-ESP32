# E-Paper Weather Dashboard (ESP32 + GxEPD2)

Displays clock, current weather, and a 4-column forecast on an 800×480 e-paper display using MET Norway APIs.

## Hardware

- **Display:** GxEPD2_750_GDEY075T7 (800×480, UC8179/GD7965)
- **Pins:** CS=27, DC=14, RST=12, BUSY=13
- **Board:** ESP32

## Features

- 64‑pt clock + 24‑pt date (top‑left)
- Current weather with Yr outline icons (top‑right):
  - Icon + temperature + city name (1 row)
  - Wind arrow + speed
  - Humidity
  - Rain (hidden when ≤ 0.01 mm)
- 4‑column forecast at 06:00 / 12:00 / 16:00 / 20:00 local (bottom)
- Yr outline weather symbols — 83 icons, 64×64, 1‑bit Floyd‑Steinberg dithered
- Partial‑update clock every minute
- Full‑screen refresh at HH:[00,15,30,45] (weather) and midnight (ghosting clearance)

## Getting Started

1. Create `secrets.h` in the project folder:
   ```cpp
   #define ssid     "your_wifi_ssid"
   #define password "your_wifi_password"
   ```
2. Edit `src/config/config.h` and `src/config/config.cpp` to set `CITY_NAME`, `LAT`, `LON`, `gmtOffset_sec`, `daylightOffset_sec`.
3. Upload to your ESP32 from Arduino IDE.

## File Layout

| File / folder | Purpose |
|---|---|
| `Dashboard.ino` | Entry point — `setup()` + `loop()` only |
| `secrets.h` | WiFi credentials — **do not commit** |
| `src/config/config.h` / `.cpp` | User settings, data structs, shared constants |
| `src/display/display.h` / `.cpp` | Drawing functions (clock, date, weather, forecast, icons) |
| `src/display/Serif24pt.h` | Custom 24‑pt serif font (full character set) |
| `src/display/Serif64pt.h` | Custom 64‑pt serif font (digits + colon) |
| `src/display/weathericons.h` | 83 generated 1‑bit icon bitmaps + lookup index |
| `src/display/GxEPD2_display_selection.h` | Display initialisation with pinout |
| `src/network/network.h` / `.cpp` | HTTP + JSON parsing for MET Norway APIs |

## APIs Used

- **Nowcast/2.0** — current weather
- **Locationforecast/2.0/compact** — forecast (all entries, ~37 KB)

Both from [MET Norway](https://developer.yr.no). A valid `User-Agent` is required by their terms.

### Icon Conversion

Yr outline weather symbols are downloaded from [nrkno/yr-weather-symbols](https://github.com/nrkno/yr-weather-symbols) and converted to 1‑bit dithered C arrays by `convert_icons.py`:

```
Image converter/convert_icons.py
```

Uses **Floyd‑Steinberg dithering** with contrast stretch to render yellow (sun) and blue (rain) tones as solid 1‑bit while preserving cloud grays.

## Architecture Notes

- **ArduinoJson filter** — forecast parsing uses `createNestedArray()`/`createNestedObject()` to apply the filter to all `timeseries` entries (the `[0]` wildcard only matches the first entry).
- **DST detection** — `configTime(gmtOffset_sec, daylightOffset_sec, ntpServer)` with `tm_isdst`.
- **Ghosting** — mitigated by a `fillScreen(WHITE)` before each partial update plus a mandatory full‑screen refresh at midnight.
- **Scheduling** — clock‑aligned boundaries; `loop()` polls every 200 ms and checks real‑time clock values.
