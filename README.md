# Aquarium Controller

An ESP8266 aquarium controller that runs a daily sunrise-to-moonlight cycle on a NeoPixel strip, measures water temperature with a DS18B20 probe, and shows the time, temperature, and lighting state on an OLED.

The build mounts the lighting strip on a 1×2 wooden board above the aquarium. The strip is folded into several runs and held against the board with cling wrap. A breadboard carries the Wemos controller and display.

![Illuminated LED strip arranged along a wooden board and held with cling wrap above the aquarium](docs/images/lights-on-board.webp)

## What it does

- Drives 180 WS2812 LEDs using FastLED, with GRB color order.
- Uses Wi-Fi and NTP to set the local clock. The default timezone is US Eastern, including daylight saving time.
- Runs scheduled sunrise, daylight, sunset, moonlight, moonset, and night-dim effects.
- Sends black to the strip at startup and keeps it off until a valid time selects a lighting state. There is no startup color flash.
- Measures water temperature approximately every two seconds without waiting for the conversion in the main loop.
- Shows local time, water temperature in °F, and the lighting state on a 128×64 SSD1306 OLED at I²C address `0x3C`.
- Continues controlling the lights if the temperature probe or display is missing.

NTP supplies the clock; sunrise and sunset are **fixed programmed times**, not calculated solar events. Temperature is informational: this project does not control a heater or change lighting based on temperature.

## Hardware

| Component | Current configuration |
|---|---|
| Microcontroller | Wemos/LOLIN D1 mini-compatible ESP8266 |
| Lights | 180 WS2812/NeoPixel RGB LEDs, GRB order |
| Temperature | One DS18B20, three-wire externally powered connection |
| Display | SSD1306, 128×64, I²C, address `0x3C` |
| Sensor pull-up | 4.7 kΩ between DS18B20 data and 3.3V |
| Mounting | 1×2 wooden board, cling wrap, breadboard and cable tie |
| Power | USB power for controller; appropriately rated regulated 5V power for the strip |

<img src="docs/images/controller-on-board.webp" alt="Wemos controller and OLED on a breadboard secured atop the aquarium light board; the display shows time, temperature and Daylight" width="900">

*The controller assembly and three-line display in the supplied build photo. The wiring diagram below describes the configured connections; individual jumper connections and power-supply ratings cannot be established from the photo alone.*

## Wiring

Pin settings are in `AquariumHardware.h`. **Board labels and GPIO numbers are different:** D4 is GPIO2; D5 is GPIO14.

| Signal | Wemos board pin | GPIO | Connects to |
|---|---|---|---|
| LED data | D4 | 2 | Strip **DIN**, at its input end |
| Temperature data | D5 | 14 | DS18B20 DQ |
| OLED data | D2 | 4 | OLED SDA |
| OLED clock | D1 | 5 | OLED SCL |
| 3.3V | 3V3 | — | OLED VCC, sensor VDD, sensor pull-up |
| Ground | GND | — | OLED GND, sensor GND, strip GND and LED-supply negative |

### Connection diagram

This is a logical connection diagram, not a breadboard placement diagram. `+` marks an electrical junction. The default arrangement powers the sensor from 3.3V.

```text
WEMOS D1 MINI                         PERIPHERALS

3V3 --------+----------------------- OLED VCC (3.3V-compatible module)
            |
            +----------------------- DS18B20 VDD
            |
            +---[ 4.7 kΩ ]---+
                             |
D5 / GPIO14 -----------------+------ DS18B20 DQ

D2 / GPIO4 ------------------------- OLED SDA
D1 / GPIO5 ------------------------- OLED SCL

D4 / GPIO2 ------------------------- WS2812 strip DIN (*)

GND --------+----------------------- OLED GND
            +----------------------- DS18B20 GND
            +----------------------- WS2812 strip GND
            +----------------------- LED 5V supply negative

LED 5V supply positive -------------- WS2812 strip +5V

USB power -------------------------- Wemos USB connector
```

`(*)` The diagram shows the data connection used by the firmware. For a robust 5V NeoPixel installation, use a suitable 3.3V-to-5V data buffer and a 300–500 Ω series resistor near the strip input, following the [Adafruit NeoPixel wiring recommendations](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices). These are recommended additions, not components verified in the photos.

### Power and installation details

- **All grounds must be connected together.** Connect data to the strip's input, not its output; follow its direction arrows.
- Power the LEDs through wiring and a regulated supply sized for the strip's load. Do not route the full strip current through a GPIO or the Wemos 3.3V regulator. Software brightness is not a hardware current limit. The photographed power supply's capacity has not been verified.
- The [Wemos I/O pins operate at 3.3V](https://www.wemos.cc/en/latest/d1/d1_mini.html). Keep OLED I²C pull-ups and the DS18B20 data pull-up at 3.3V.
- **Optional 5V sensor supply:** connect DS18B20 VDD to 5V instead of 3.3V, while keeping DQ connected to D5 and its 4.7 kΩ resistor connected to **3.3V**. Grounds remain shared. Do not use a module that pulls DQ up to 5V without changing that pull-up arrangement. The [DS18B20 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS18B20.pdf) supports external power from 3.0–5.5V and a 3.3V data pull-up with a 5V supply.
- Use the probe manufacturer's pinout rather than assuming wire colors. Two-wire parasite-power mode is not supported by this firmware.
- D5 is used for the sensor instead of D3/GPIO0, which also selects the ESP8266 flashing mode during reset. The existing LED connection remains on D4.
- Cling wrap is the mounting method shown here, not a certified waterproof enclosure. Keep exposed electronics and connections dry and above the water; only an immersion-rated probe should enter the tank.

## Daily lighting schedule

Times use the controller's local clock. Brightness values are FastLED's 0–255 scale.

| Local time | State | Appearance | Brightness |
|---|---|---|---|
| 07:15–08:00 | Sunrise | Warm red → orange → gold → blue | 5 → 140 |
| 08:00–21:00 | Daylight | Blue-leaning `RGB(60,110,200)` | 140 |
| 21:00–21:45 | Sunset | Reverse of the sunrise gradient | 140 → 50 |
| 21:45–22:45 | Moonlight | `RGB(0,0,60)` across the strip | 50 |
| 22:45–23:30 | Moonset | Same blue, gradually dimming | 50 → 20 |
| 23:30–07:15 | Night dim | Three blue patches; remaining LEDs black | 20 |

Night-dim patches use zero-based LED indices **0–9, 78–98, and 170–179**. They are clipped safely for shorter strips, but their positions are not automatically rescaled.

Transitions use smoothstep easing and elapsed clock time. Starting the controller partway through a transition selects the corresponding point in the fade. The last scheduled state wraps across midnight. Invalid time keeps the lights black.

## Software structure

The sketch composes small classes, following the component-oriented approach of the garden-monitor project.

| File / class | Responsibility |
|---|---|
| `AquariumController.ino` | Initialize hardware and coordinate periodic updates |
| `AquariumHardware.h` | GPIO assignments, LED count, OLED address and temperature units |
| `AquariumTimeManager` | Wi-Fi, NTP and local time; implements `TimeManager` |
| `AquariumLightController` | Own the daily lighting configuration and publish the current state |
| `TransitionController` | Select an effect and compute its elapsed time and duration |
| `LightEffects` | `Effect` interface plus solid-color, gradient, fade and night-dim implementations |
| `WaterTemperatureSensor` | Own OneWire/DallasTemperature, cache readings and recover from failures |
| `ThingSpeakReporter` | Upload temperature and lighting phase over HTTPS with independent cadence/retries |
| `AquariumDisplay` | Render an `AquariumStatus` snapshot independently of hardware-reading logic |
| `TestTimeManager`, `LightTestHelpers.h` | Simulated time and manual effect previews |

Effects fill the LED buffer and set brightness; the light controller calls `FastLED.show()` once per frame. The schedule and effect objects do not require dynamic allocation.

The temperature sensor requests a 12-bit conversion and starts checking for completion after 750 ms. The last valid temperature stays visible during normal conversions. Before the first reading, or when a conversion takes more than five seconds, the display shows `Measuring...` until a result arrives. Failed or invalid readings clear the cached value and trigger rediscovery after five seconds. Exactly 85°C is treated as a suspect power-on value for this aquarium application rather than displayed as a confirmed reading.

The OLED refreshes at most twice per second. Time, temperature and normal lighting-state names use enlarged text, without a separate temperature label. Longer diagnostic messages use smaller text to fit. A missing display is retried every five seconds without stopping lighting or sensing.

## Setup and upload

1. Open `AquariumController.ino` in Arduino IDE.
2. Install the **ESP8266** board package. If necessary, add this Boards Manager URL:
   ```text
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. Select the board profile matching your ESP8266 board. This project has been built with **LOLIN(WEMOS) D1 mini (clone)** using ESP8266 core **3.1.2**. The D1 R2 & mini profile was also checked during the lighting refactor.
4. Install **FastLED**, **OneWire**, **DallasTemperature**, **Adafruit SSD1306**, **Adafruit GFX Library**, **Adafruit BusIO**, and **ThingSpeak** (tested with 2.1.1). Wire and ESP8266WiFi come with the board package. The installed FastLED version used during development is **3.10.10**.
5. Copy `credentials.h.example` to a local `credentials.h` alongside the sketch and set your Wi-Fi credentials. Existing Wi-Fi-only credentials files also work:
   ```cpp
   #ifndef AQUARIUM_CREDENTIALS_H
   #define AQUARIUM_CREDENTIALS_H
   const char* WIFI_SSID = "YOUR_WIFI_NAME";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   #endif
   ```
   Keep real credentials out of commits. Check that `credentials.h` is excluded before using `git add .`; this README contains only placeholders.
6. Review `AquariumHardware.h` against your wiring. Set `TEMPERATURE_FAHRENHEIT` to `false` for °C. Change the minute constants in `AquariumLightController.h` to adjust the schedule; gradients and effect instances are in its `.cpp` file.
7. The sketch uses `pool.ntp.org`, `time.nist.gov`, and timezone `EST5EDT,M3.2.0/2,M11.1.0/2`. Adjust these in the sketch if needed.
8. Compile and upload to the selected port. Open Serial Monitor at **115200 baud**. The lights remain off until the clock becomes available.

With Arduino CLI and the dependencies installed, run from the sketch directory:

```sh
arduino-cli compile --fqbn esp8266:esp8266:d1_mini_clone .
```

## ThingSpeak reporting

`ThingSpeakReporter` sends a single HTTPS update containing both fields every five minutes, like garden-monitor. Field 1 is water temperature in **°F**, independent of the OLED unit setting. Field 2 represents the current scheduled phase, not measured LED intensity or a gradual fade:

| Lighting phase | Field 2 |
| --- | ---: |
| Night dim | 0 |
| Sunrise | 4 |
| Daylight | 5 |
| Sunset | 4 |
| Moonlight | 3 |
| Moonset | 2 |

Enable Fields 1 and 2 on your aquarium ThingSpeak channel. Copy these settings from `credentials.h.example` into your private `credentials.h`, then enter the channel ID and **Write API Key** from that channel:

```cpp
#define AQUARIUM_THINGSPEAK_CHANNEL_ID 0UL
#define AQUARIUM_THINGSPEAK_WRITE_API_KEY ""
```

Zero or an empty key disables reporting; existing Wi-Fi credentials are preserved. Use a separate aquarium channel from garden-monitor. `credentials.h` is ignored by Git; never put the real key in the example file.

The first update waits for Wi-Fi, valid time and a valid temperature reading. Missing sensors and unknown/manual lighting states skip uploads rather than inventing values. Successful updates repeat after five minutes; failed requests retry after one minute. Serial Monitor prints the result code (`200` means success), never the key. No samples are buffered during outages.

The connection uses `setInsecure()` to accept any server certificate. HTTPS still encrypts traffic, but does not authenticate the server; an impersonating server could receive the write API key and readings. Valid time is still required to select the lighting phase before reporting. The ThingSpeak library performs synchronous network requests, so an upload can briefly pause lighting/display updates, especially on a slow or failing connection. Temperature conversions and normal reporting intervals do not use blocking delays.

See the official [write API](https://www.mathworks.com/help/thingspeak/writedata.html) and [channel update limits](https://www.mathworks.com/help/thingspeak/channel-control.html). Install the ThingSpeak library even when reporting is disabled.

## Display and troubleshooting

A normal screen shows three rows, for example:

```text
13:50:11
76.6 F
Daylight
```

| Symptom / message | Meaning or check |
|---|---|
| `--:--:--` / `Waiting for time` | Clock unavailable; verify Wi-Fi credentials and NTP connectivity. Lights remain off. |
| `Measuring...` | Waiting for the first temperature conversion. |
| `No sensor` | Check probe power, common ground, D5 wiring and the 4.7 kΩ pull-up. |
| `Check probe` | A request or reading failed, or a suspect value was rejected. The controller retries. |
| `Use 3-wire power` | The sensor was detected in unsupported parasite-power mode. |
| `OLED: not detected` in Serial Monitor | Check SDA D2, SCL D1, power and address `0x3C`; an SH1106 needs a different driver. |
| Serial reports `Daylight`, but the strip is dark | The software selected a state; this does not prove a signal reached the LEDs. Check D4/GPIO2, strip DIN, LED power and common ground. |
| Temperature missing but lights work | Sensor failures do not stop scheduled lighting. |

## Tests and verification

From the sketch directory:

```sh
bash tests/run.sh
```

Host tests compile the actual effect, schedule, sensor and display code with small hardware-library substitutes, using AddressSanitizer and UndefinedBehaviorSanitizer. Coverage includes lighting boundaries, midnight, startup black, fades, short-strip bounds, test-clock behavior, conversion timing, invalid readings, reconnection, timer rollover and OLED text bounds. ThingSpeak reporting is not covered by the host tests; verify uploads on the device after configuring the channel.

If running under a debugger/sandbox that cannot support LeakSanitizer:

```sh
ASAN_OPTIONS=detect_leaks=0 bash tests/run.sh
```

That disables leak detection only. Tests and firmware compilation do not establish electrical reliability or calibration. The supplied photos show the assembled lights and OLED operating; they do not establish behavior across every scheduled transition or power condition.

`README.txt` is retained as historical project notes. This README describes the current implementation.
