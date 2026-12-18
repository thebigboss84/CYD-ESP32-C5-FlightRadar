# CYD ESP32-C5 FlightRadar & Aerospace Dashboard

An advanced, real-time aerospace radar and multi-instrument avionics dashboard built specifically for the **RockBase NM-CYD-C5** (ESP32-C5 dual-band Wi-Fi 6, 16MB Flash, 8MB PSRAM, 320x240 ST7789 display, XPT2046 touch, onboard WS2812 RGB LED on GPIO 27, and GY-GPS6MV2 GPS module).

Inspired by [Flight-CYD-ESP32-Radar](https://github.com/Coreymillia/Flight-CYD-ESP32-Radar) and [AirESP32ace](https://github.com/vmalis/AirESP32ace), this project brings tactical airspace visualization, live aircraft tracking, satellite telemetry, and space mission monitoring together into an interactive, standalone desktop instrument.

---

## v1.1.0 mobile preview

For Launcher on a 16 MB CYD-C5, load the single application file `.pio/build/nm-cyd-c5/firmware.bin` after building. This preview keeps the GPS UART and display pins from [v1.0.0-US](https://github.com/H3llawts/CYD-ESP32-C5-FlightRadar/tree/v1.0.0-US).

* **Tap a radar blip** to inspect the nearest visible target within 12 pixels. Tap the content area again to close. Selections follow the ICAO address when results change order.
* **Aircraft details** include squawk, coordinates, the OpenSky aircraft category when available, and an operator hint for common callsign prefixes. A category such as Heavy does not identify the model. Codeshares and reused callsigns can make the operator hint inaccurate.
* **Dotted trails** link up to four reported positions per airborne aircraft. The first segment appears after a second distinct report, normally about 90 seconds later. Gaps over 210 seconds reset a trail. A line between reports is approximate.
* **Tap NORTH UP** in the lower right for GPS course-up. The compass, aircraft, trails and quake markers rotate together. The screen updates after a 5-degree course change. Below about 2.3 mph or after five seconds without fresh course data, `N / WAIT` means north is up until valid motion resumes. Tap again to lock north up. GPS course represents travel direction and cannot sense which way a stationary device points.
* **CITY** shows speed, altitude, course, satellite count and HDOP. Select **GPS Live Fix** to center the feed on your location. Orientation and centering are independent.
* **Night brightness** drops to about 35% PWM duty after civil twilight. The estimate uses synchronized UTC and GPS coordinates, falling back to the selected location. The backlight stays bright before time sync.
* **Sweep** uses about 135 KiB of display buffer when PSRAM is available, keeping labels and trails visible. Without the buffer a moving dot follows the rim.

The dashboard displays delayed public feeds. Do not rely on it for navigation or collision avoidance.

## U.S. units

The display, setup portal and serial readings use statute miles, mph, feet, ft/min and °F. Radar presets are rounded to the nearest mile. Existing saved ranges, map geometry and alert boundaries retain their original precision.

## Features

### 1. Tactical Flight Radar
* **Live ADS-B tracking** uses OpenSky positions up to 90 seconds old. Choose a scan radius of approximately 31, 62, 93 (default) or 155 miles during setup.
* **CLOSEST** shows the nearest aircraft matching the current zoom and traffic filter. The feed timer tracks time since the last successful update. A failed request shows `FEED UNAVAILABLE`.
* **Tap RANGE** to cycle through 16, 31, 62, 93 and 155 miles up to your configured scan radius. The inner ring marks half the displayed range.
* **Tactical Traffic Filters**: Tap the **`FILTER`** card to toggle traffic filters:
  * **ALL**: Complete commercial and civil airspace
  * **MILITARY**: Heavy transports (C-17, C-130, KC-135, KC-46), fighters, and USAF/USN/DoD callsigns
  * **POLICE / HELO**: Local law enforcement (LAPD, LASD, CHP), medical helicopters, CalFire, and rotorcraft
* **Aviation Emergency "Squawk 7700" Interceptor**:
  * Automatically detects emergency transponder squawk codes:
    * `7700`: General In-Flight Emergency / Mayday
    * `7600`: Lost Radio Communications
    * `7500`: Unlawful Interference / Hijacking
  * Renders a high-priority red alert banner and reticle targeting the distressed aircraft.
  * Triggers an intense 10 Hz red emergency strobe on the onboard WS2812 LED beacon.
* **Modern Avionics Scope**: Pitch-black tactical scope, circular bezel with 45-degree radial ticks, luminous cardinal headings (`N` in cyan, `S`/`E`/`W` in teal), and home GPS bullseye.
* **Aircraft Chevrons & True Heading**: Renders aircraft as precision mini-silhouettes with illuminated cores, swept wings, and velocity vectors indicating actual flight track. Helicopters appear with tactical crosshair markers.
* **Altitude Color Coding**:
  * **> 20,000 ft** (High Altitude / Cruise) - Cyan
  * **10,000 - 20,000 ft** (Mid Altitude) - Emerald Green
  * **< 10,000 ft** (Approach / Departure) - Amber Yellow
  * **Ground** (Taxi / Parked) - Slate Gray
* **Smart De-Cluttered Callouts**: Limits callout tags to the **top 3 closest airborne aircraft** using anti-glare badges connected by leader lines.

### 2. WS2812 RGB LED Aerospace Beacon (GPIO 27)
Multi-state priority-driven hardware indicator using the onboard WS2812 RGB LED:
* **Priority 1 (Emergency Red Strobe @ 10 Hz)**: Active in-flight emergency squawk (`7700`, `7600`, `7500`).
* **Priority 2 (Pulsing Warning Red @ 2 Hz)**: Active Seismic Earthquake Alert ($M \ge 4.0$ within about 124 mi of current GPS/city coordinates, < 90 min).
* **Priority 3 (Rapid Amber Strobe @ 4 Hz)**: Active SpaceX liftoff visible in sky (T-0 to T+10m).
* **Priority 4 (Pulsing Amber Breath)**: SpaceX launch countdown (T-15m to T-0).
* **Priority 5 (Interstellar Purple Breath)**: ISS visible overhead pass (< 497 mi in daylight).
* **Priority 6 (Double White Wingtip Strobe)**: Aircraft passing directly overhead (< 3.7 mi, 2.2s period).
* **Standby**: Ambient dim tactical breathing glow.

### 3. Flight Directory & Route Inspector
* **Scrollable Flight Roster**: View all aircraft in range sorted by proximity, displaying Callsign, ICAO hex, Altitude, Ground Speed, Distance, Bearing, and transponder squawk.
* **Position Freshness**: The flight list shows each aircraft position age and omits unverified origin/destination routes, because a callsign alone is not a unique flight identifier.
* **Interactive Touch Selection**: Tap any flight in the list to reveal position age, heading and vertical speed in ft/min when available.

### 4. Live Local Weather & 4-Day Forecast
* Powered by Open-Meteo (100% free, no API key required).
* Current temperature, "feels like" temperature, relative humidity, wind speed, and direction compass.
* 4-day extended outlook with high/low forecast cards and weather condition glyphs.

### 5. ISS Orbit Tracker & "Look Up Now!" Guide
* Real-time orbital coordinates updated via `wheretheiss.at`.
* Displays latitude, longitude, altitude (~261 mi), velocity (~17,150 mph), and distance.
* **Live Horizon Elevation & Sightline**: Calculates real-time elevation angle above the horizon. Displays a prominent **"LOOK UP! ISS VISIBLE AT XXX deg (Elev +XX deg)"** banner whenever the station is above the horizon in sunlight.
* **Earth View**: A globe view shows the active GPS fix or selected city and the ISS ground position using its live latitude and longitude.

### 6. SpaceX Launch Telemetry & Sky Sightlines
* Live countdown timer and mission telemetry for upcoming SpaceX launches (Falcon 9, Falcon Heavy, Starship) via Launch Library 2.
* **Visible Sky Tracker**: Computes distance, compass bearing, and line-of-sight from user coordinates to Vandenberg SFB (SLC-4E) and Cape Canaveral.
* Prominently flags **"LOOK OUTSIDE! 175mi WNW - VISIBLE IN SKY!"** when a launch occurs within visual range.

### 7. Hardware GPS Module Integration
* Connect an external **GY-GPS6MV2 (u-blox NEO-6M)** to the NM-CYD-C5 LP-UART header:
  * **GPS TX -> ESP32-C5 GPIO 4 (RX)**
  * **GPS RX -> ESP32-C5 GPIO 5 (TX)**
  * **GPS VCC -> 3.3V / 5V**
  * **GPS GND -> GND**
* Seamlessly detects 3D satellite locks and automatically synchronizes radar and weather coordinates dynamically as you move.

### 8. On-Device Captive AP Configuration Portal
* **Zero Hardcoded Secrets**: At initial boot (or by tapping `[SET]` in the header bar), the device broadcasts an access point named `CYD-AirRadar-Setup`.
* Connect via phone or PC to configure Wi-Fi credentials, custom city name, coordinates, and default radar range. Saved permanently to ESP32 NVS flash.

---

## Hardware: RockBase NM-CYD-C5 firmware pin assignments

| Function | Pin | Notes |
| :--- | :--- | :--- |
| **TFT CS** | `GPIO 23` | Display SPI Chip Select |
| **TFT DC / RS** | `GPIO 24` | Display Data/Command (TFT) |
| **TFT RST** | Board reset | `TFT_RST = -1` |
| **TFT Backlight** | `GPIO 25` | Active HIGH (PWM capable) |
| **SPI MOSI** | `GPIO 7` | Shared between Display & Touch |
| **SPI SCK** | `GPIO 6` | Shared between Display & Touch |
| **SPI MISO** | `GPIO 2` | Shared with Touch |
| **Touch CS** | `GPIO 1` | XPT2046 Chip Select |
| **GPS UART RX** | `GPIO 4` | P5 Header Pin 1 |
| **GPS UART TX** | `GPIO 5` | P5 Header Pin 2 |
| **RGB WS2812** | `GPIO 27` | Built-in RGB status beacon |
| **Boot Button** | `GPIO 28` | ESP32-C5 Strapping / Boot pin |

---


### 9. Interactive City & GPS Airspace Selector
* **Dedicated `CITY` View**: Tap the **`CITY`** tab in the bottom footer navigation to enter the interactive airspace selector.
* **Live GPS Diagnostics**: Displays real-time satellite telemetry from the connected GY-GPS6MV2 module (3D Fix state, active satellite count, HDOP precision, and live latitude/longitude).
* **Instant Airspace Switching (10 Touch Cards)**:
  * **`[GPS] Live Fix`**: Dynamically locks to your live GPS coordinates as you move.
  * **`[HOME] Rancho Cucamonga`**: Restores your configured custom home coordinates from NVS storage.
  * **Major Global & Aerospace Hubs**:
    * **Los Angeles, CA** (34.05°N, 118.24°W)
    * **San Francisco, CA** (37.77°N, 122.42°W)
    * **Cape Canaveral, FL** (28.39°N, 80.61°W - SpaceX / NASA)
    * **New York, NY** (40.71°N, 74.01°W - JFK / LGA)
    * **London, UK** (51.51°N, 0.13°W - Heathrow)
    * **Paris, France** (48.86°N, 2.35°E - CDG)
    * **Tokyo, Japan** (35.68°N, 139.65°E - Haneda)
    * **Dubai, UAE** (25.20°N, 55.27°E - Emirates)
* **Active Indicator & Live Refresh**: Highlights the currently active airspace with a cyan glow and `[ACTIVE]` tag. Tapping any card immediately switches location, adjusts the local timezone, and re-queries live OpenSky flights, Open-Meteo weather, ISS pass elevation, and SpaceX line-of-sight!

### 10. 3D Printable Tactical Desktop Enclosure
* **Turnkey 3D Printing Files in [`/enclosure`](enclosure/)**:
  * **Style A (Flat bottom)**:
    * **`AeroRadar_Front_Bezel.stl`**: Standard front faceplate (3.70 × 2.68 in) with recessed LCD window, 45° touch-swipe chamfer, WS2812 LED indicator aperture, and M3 counterbored screw recesses.
    * **`AeroRadar_Rear_Enclosure.stl`**: Flat-bottom shell (3.70 × 2.68 × 0.98 in) with PCB standoffs and space below the board for the GPS receiver and patch antenna.
  * **Style B (Tactical Cockpit Top Radome)**:
    * **`AeroRadar_Front_Bezel_TopPod.stl`**: Expanded front faceplate (3.70 × 3.66 in) with an integrated cockpit sun-visor brow.
    * **`AeroRadar_Rear_Enclosure_TopPod.stl`**: Monolithic chassis featuring an apex skyward antenna radome and vertical receiver board bay.
  * **Universal Stand & CAD**:
    * **`AeroRadar_Desk_Stand_25deg.stl`**: Universal 25° viewing angle desk cradle with rear USB-C cable management tunnel and backpack clearance recess.
    * **`AeroRadar_CYD_C5.scad`**: Parametric OpenSCAD CAD source file for customized tolerances.
    * **`generate_stl.py`**: Standalone Python script to regenerate all binary STL models.
* See the comprehensive [**3D Printing & Assembly Guide**](enclosure/3D_PRINTING_GUIDE.md) for recommended slicer settings, orientation, hardware BOM, and step-by-step wiring instructions.

### 11. USGS Real-Time Seismic Observatory & Earthquake Warning System
* **Live USGS FDSNWS GeoJSON Feeds**: Queries the United States Geological Survey real-time earthquake database within **about 124 miles** of your active GPS location or selected city.
* **Recent earthquake alert**: Flags an active emergency alert if a tremor meets:
  * **Magnitude $M \ge 4.0$**.
  * **Proximity within about 124 miles** from current GPS/city coordinates.
  * **Elapsed Time $\le 90\text{ minutes}$** since origin time.
* **Visual & Hardware Alarm**:
  * **WS2812 LED Beacon (GPIO 27)**: Pulses high-intensity **Warning Red @ 2 Hz** (650 ms period) at 100% duty brightness.
  * **Radar Scope Alert Banner**: Renders `! M{mag} {place} {dist}mi {age}min [TAP]` directly atop the radar view.
  * **Shockwave Ripple Rings**: Renders expanding epicenter concentric wave rings on the flight radar screen if within current scope radius.
  * **Flashing Footer Tab**: The bottom navigation tab **`QUAKE`** flashes vibrant red while an alert is active.

### 12. Speaker Alerts
* Connect a passive piezo speaker or buzzer signal lead to **GPIO 26** (change `SPEAKER_PIN` in `include/AppConfig.h` if yours is wired differently), with its ground connected to GND.
* A new nearby M4.0+ quake plays one urgent three-pair tone pattern once per USGS event.
* The next SpaceX launch plays a brief notice when it enters the final 15 minutes, plus a distinct liftoff fanfare at T-0. Alerts run without pausing radar updates.
* At T-15 minutes, a full launch notice screen shows the live countdown, mission, vehicle, and launch site. Tap **CLOSE** to dismiss it, or it closes automatically at liftoff.
* **Dedicated Seismology View (`QUAKE` tab)**:
  * **Richter Magnitude Badge**: Dynamic severity color coding (Green for $M < 2.5$, Amber for $2.5 \le M < 4.0$, Red for $M \ge 4.0$).
  * **Epicenter Telemetry**: Precise geographic place name, distance in miles, compass bearing, focal depth, elapsed age in minutes, and typical P-wave and S-wave speeds in miles per second.
  * **Simulated Seismogram Z-Trace**: Live mathematical waveform visualizer simulating primary P-wave arrival, secondary S-wave packet, and surface coda oscillations scaled proportionally to the tremor magnitude.
  * **Regional Tremor Roster**: Scrollable index of the top 5 most recent regional events. Tapping anywhere forces an instant USGS refresh.

---

## Installation & Build

### Prerequisites
* [PlatformIO IDE](https://platformio.org/) (VS Code extension or CLI)
* ESP-IDF / Arduino-ESP32 with ESP32-C5 support

### Build & Flash via PlatformIO

```bash
# Clone the repository
git clone https://github.com/H3llawts/CYD-ESP32-C5-FlightRadar.git
cd CYD-ESP32-C5-FlightRadar

# Build firmware
pio run

# Upload over USB
pio run -t upload
```

When several devices are connected, specify the port with `pio run -t upload --upload-port COM6`, replacing `COM6` with your board’s port. Use `pio device monitor` for the 115200 baud serial output.

To check the conversions on a computer with a C++ compiler, run the following from the project root.

```bash
c++ -std=c++11 -Iinclude tests/units.cpp -o /tmp/units && /tmp/units
c++ -std=c++11 -Iinclude tests/mobile.cpp -o /tmp/mobile && /tmp/mobile
```

> **ESP32-C5 Secondary Bootloader Offset**:
> Note that the ESP32-C5 ROM bootloader expects the secondary bootloader at offset **`0x2000`** (unlike legacy ESP32 at `0x1000`).

---

## Free APIs Used

1. **[OpenSky Network](https://opensky-network.org/)**: Live ADS-B state vectors and squawk codes.
2. **[Open-Meteo](https://open-meteo.com/)**: Global weather forecasts and meteorological observations.
3. **[WhereTheISS.at](https://wheretheiss.at/)**: Real-time ISS orbital coordinates.
4. **[The Space Devs / Launch Library 2](https://thespacedevs.com/llapi)**: Upcoming rocket launches and orbital schedules.
5. **[USGS Earthquake Hazards Program](https://earthquake.usgs.gov/)**: Real-time FDSNWS seismic event telemetry and magnitudes.

---

## License & Credits

Distributed under the MIT License.

Special thanks to:
* [Coreymillia/Flight-CYD-ESP32-Radar](https://github.com/Coreymillia/Flight-CYD-ESP32-Radar)
* [vmalis/AirESP32ace](https://github.com/vmalis/AirESP32ace)
