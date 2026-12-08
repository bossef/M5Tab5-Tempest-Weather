# M5Tab5 Tempest Weather Station Dashboard

A full-featured, touch-driven weather station console for the **M5Stack Tab5** (`ESP32-P4`, `1280x720` IPS display) built for the **WeatherFlow Tempest** Smart Weather System.

It combines zero-latency **local UDP broadcasts** (`rapid_wind` every 3 seconds and `obs_st` every 60 seconds on port `50222`) with **Tempest Cloud API** forecasts and 12-month historical extremes, animated **RainViewer** precipitation radar over **OpenStreetMap** tiles, nearby **AviationWeather.gov METAR** airport overlays, official **ECCC (Canada)** and **NWS (USA)** weather alerts with speaker chimes, an offline **Solar & Lunar astronomical ephemeris engine**, and persistent **microSD** data logging.

![Main Weather Dashboard](screenshots/01_main.png)

---

## Key Features

- **Real-Time Local UDP Telemetry (`50222`):** Instant 3-second wind speed/direction updates (`rapid_wind`), 1-minute full sensor observations (`obs_st`), rain-start notifications (`evt_precip`), and lightning strike distance/energy events (`evt_strike`) directly on your LAN—works even if your internet connection drops.
- **24-Hour High-Resolution Charts:** 1,440-sample ring buffers persisted to microSD CSV files (`tempest_history.csv` and `tab5_battery.csv`) with real local clock (`HH:MM`) X-axes, dashed **`00:00` midnight** vertical markers, dynamic Y-axis auto-scaling, and wind-direction vector strips.
- **7-Day & 12-Hour Tempest Forecast:** Fetches localized daily high/low temperatures, precipitation probabilities, weather icons, and a 12-hour hourly strip via a non-blocking FreeRTOS background task.
- **12-Month Weather Records:** Combines historical monthly extremes from the Tempest Cloud `stats/station` API with live local observations and microSD caching (`tempest_monthly.csv`), complete with record KPI cards, monthly table, temperature range bars, and precipitation/gust charts.
- **Animated Radar & METAR Map:** `1024x512` regional-to-street map (`Zoom 6..16`) cached in PSRAM with a 5-frame animated RainViewer weather radar loop, play/pause & layer toggles, and live temperature/wind badges for nearby airport METAR stations.
- **Official Weather Alerts & Speaker Chimes:** Polls **Environment and Climate Change Canada (ECCC)** or **NOAA National Weather Service (NWS)** based on your station's GPS coordinates, paired with Tempest UDP lightning detection and configurable built-in speaker alert chimes.
- **Offline Solar & Lunar Ephemeris:** Computes live sun/moon altitude & azimuth, sunrise/sunset, golden hour, civil/nautical/astronomical twilight, daylight delta, moon illumination disc, lunar age, perigee/apogee status, 24-hour elevation arc charts, and upcoming major moon phases (including traditional full moon names) entirely offline on the ESP32-P4.
- **Anti-Aliased VLW Smooth Fonts (with Automatic Fallback):** Loads 8 pre-built 8-bit anti-aliased **Lato** `.vlw` smooth fonts from `/fonts` on the microSD card into PSRAM at boot. If no microSD card or `/fonts` folder is present, the UI seamlessly falls back to built-in `FreeSans` bitmap fonts with zero configuration changes.
- **Bilingual, Dual-Theme & Night-Friendly:** Instant switching between **English** and **Francais**, **Dark** and **Light** themes, **Metric** (`C`, `km/h`, `hPa`, `mm`) and **Imperial** (`F`, `mph`, `inHg`, `in`) units, plus automatic nighttime backlight dimming (`22:00 - 07:00`).
- **On-Device configuration & 1-Tap Screenshot Exporter:** Full on-screen QWERTY keyboard for Wi-Fi credentials and Tempest Station ID / API Token stored in NVS (`Preferences`), plus a **`SCREENSHOTS -> SD`** button in Settings that exports all 15 app pages as `1280x720` 24-bit `.bmp` files.

---

## Screen Gallery (All 15 Views)

| | |
| :---: | :---: |
| ![01 Main Dashboard](screenshots/01_main.png)<br>**1. Main Dashboard** | ![02 Temperature & Humidity](screenshots/02_temp.png)<br>**2. Temperature & Humidity (24h)** |
| ![03 Wind & Compass](screenshots/03_wind.png)<br>**3. Live Wind Compass & Gusts (24h)** | ![04 Pressure & Solar Radiation](screenshots/04_pressure.png)<br>**4. Sea-Level Pressure & Solar Rad (24h)** |
| ![05 Rainfall Summary](screenshots/05_rain.png)<br>**5. Rainfall Summary & 1-Min Chart (24h)** | ![06 7-Day & 12-Hour Forecast](screenshots/06_forecast.png)<br>**6. 7-Day & 12-Hour Forecast** |
| ![07 Tempest Station Status](screenshots/07_status.png)<br>**7. Outdoor Tempest Status & Battery (24h)** | ![08 Radar & METAR Map](screenshots/08_map.png)<br>**8. Animated Radar & Nearby METAR Map** |
| ![09 Large Clock & Date](screenshots/09_clock.png)<br>**9. Large Full-Screen Clock & Date** | ![10 Tab5 System & Network](screenshots/10_battery.png)<br>**10. Tab5 System, Battery & Network Telemetry** |
| ![11 Official Weather Alerts](screenshots/11_alerts.png)<br>**11. Official Weather Alerts & Lightning** | ![12 Solar Ephemeris](screenshots/12_solar.png)<br>**12. Solar Ephemeris & Twilight Schedule** |
| ![13 Lunar Ephemeris](screenshots/13_lunar.png)<br>**13. Lunar Ephemeris & Upcoming Phases** | ![14 12-Month Weather Records](screenshots/14_records.png)<br>**14. 12-Month Weather Extremes & Charts** |
| ![15 Settings Hub](screenshots/15_settings.png)<br>**15. Settings Hub & Screenshot Exporter** | |

---

## Hardware & Software Requirements

### Hardware
- **M5Stack Tab5** (`ESP32-P4` with `1280x720` touch display and onboard PSRAM)
- **WeatherFlow Tempest** Smart Weather Station on the same local Wi-Fi network
- *(Recommended)* **FAT32 microSD card** for 24-hour CSV history persistence across reboots, smooth `.vlw` fonts, and BMP screenshot exports

### Arduino IDE Setup
1. Install **Arduino IDE 2.x**.
2. Add the official **M5Stack ESP32 Board Manager URL** under **File -> Preferences -> Additional boards manager URLs**:
   ```text
   https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/arduino/package_m5stack_index.json
   ```
3. Open **Tools -> Board -> Boards Manager**, install **M5Stack** (`v3.2.5` or newer), and select **M5Stack Tab5** as your target board (ensure **PSRAM** is enabled in the **Tools** menu).
4. Open **Sketch -> Include Library -> Manage Libraries** and install:
   - **`M5Unified`** (and its dependency **`M5GFX`**)
   - **`ArduinoJson`** (`v7.x`)

---

## Installation & First-Boot Setup

### 1. Optional microSD Card Preparation (Smooth Fonts & 24h Logging)
1. Format a microSD card as **FAT32**.
2. Copy the **`fonts`** folder from `SD_Card_Copy/fonts/` to the root of the microSD card so the files sit at:
   ```text
   /fonts/ui_reg_16.vlw
   /fonts/ui_bold_16.vlw
   /fonts/ui_reg_22.vlw
   /fonts/ui_bold_22.vlw
   /fonts/ui_reg_32.vlw
   /fonts/ui_bold_32.vlw
   /fonts/ui_bold_44.vlw
   /fonts/ui_bold_88.vlw
   ```
3. Insert the microSD card into the M5Tab5 slot before powering on. *(If you skip this step, the dashboard runs identically using built-in `FreeSans` fonts.)*

### 2. Flash the Firmware
1. Clone or download this repository.
2. Open **`M5Tab5_Tempest_Weather/M5Tab5_Tempest_Weather.ino`** in Arduino IDE 2.x (all `.cpp` and `.h` modules in the folder load automatically).
3. Connect the M5Tab5 via USB-C and click **Upload**.

### 3. Configure Wi-Fi & Tempest Cloud Token on Screen
No hardcoded credentials are required before compiling:
1. On first boot, tap **Configure Wi-Fi** (or open the **Settings** gear icon in the top-right corner) and enter your **2.4 GHz Wi-Fi SSID and Password** using the built-in touch keyboard.
2. Generate a free Tempest **Personal Use Token** at [tempestwx.com](https://tempestwx.com) under **Settings -> Data Authorizations -> Create Token**, and note your numeric **Station ID** (visible in your station URL: `https://tempestwx.com/station/<STATION_ID>/`).
3. In **Settings -> Configure Station**, enter your **Station ID** and **API Token**. All settings are stored persistently in NVS flash.

---

## Modular Code Architecture

```text
M5Tab5-Tempest-Weather/
├── M5Tab5_Tempest_Weather/
│   ├── M5Tab5_Tempest_Weather.ino   # Entry point: setup(), PSRAM sprite allocation & loop()
│   ├── app_state.h / .cpp           # Shared structs, ring buffers, theme palette, tr() & math helpers
│   ├── storage.h / .cpp             # NVS preferences, microSD CSV logs, VLW font loader & BMP exporter
│   ├── astro.h / .cpp               # Offline Solar & Lunar astronomical ephemeris engine
│   ├── net_tasks.h / .cpp           # Wi-Fi UI, UDP parser, chime state machine & FreeRTOS API/Map tasks
│   ├── ui_widgets.h / .cpp          # Top bar, vector icons, smooth font switcher, compass & 24h charts
│   ├── ui_pages.h / .cpp            # Main dashboard, Settings, keyboard & all 13 detail/ephemeris views
│   └── touch.h / .cpp               # Touch hit-testing & navigation across all pages
├── SD_Card_Copy/
│   └── fonts/                       # Pre-built anti-aliased Lato .vlw smooth fonts + SIL OFL 1.1 license
└── screenshots/                     # 1280x720 UI screenshots exported directly from the M5Tab5
```

---

## Touch Navigation Quick Reference

| Touch Target | Action |
| :--- | :--- |
| **Top-Bar Location / `MAP` Button** | Open animated RainViewer Radar & nearby METAR Map |
| **Top-Bar `ALERTS` Pill** | Open Official ECCC / NWS Weather Alerts & Tempest Lightning Monitor |
| **Top-Bar Center `HH:MM` Clock Pill** | Open Full-Screen Large Clock & Date |
| **Top-Bar Sun / Moon Icons** | Open Solar Ephemeris or Lunar Ephemeris & Phases |
| **Top-Bar Wi-Fi / Battery Area** | Open Tab5 System, Battery & Network Telemetry |
| **Top-Bar Gear Icon** | Open Settings Hub (Wi-Fi, Station, Brightness, Theme, Units, Language, Alerts, Screenshots) |
| **Dashboard Weather Cards** | Tap Temperature, Wind, Pressure, Rain, 5-Day Forecast, Station Status, or `12M RECORDS >` for full detail views |

---

## Credits & Licensing

- **Firmware Source Code:** Released under the [MIT License](LICENSE).
- **Bundled VLW Fonts (`SD_Card_Copy/fonts/`):** Converted from the **Lato** typeface family by Lukasz Dziedzic under the [SIL Open Font License 1.1](SD_Card_Copy/fonts/OFL.txt).
- **Weather & Map Data Sources:** WeatherFlow Tempest UDP & REST API, OpenStreetMap contributors / Esri, RainViewer Weather Radar API, AviationWeather.gov (NOAA/NWS METAR), Environment and Climate Change Canada (ECCC), and NOAA National Weather Service (NWS).
