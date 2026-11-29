/**
Here’s a WS2811 sunrise/sunset aquarium light program for Arduino or ESP32 using FastLED, with a spectrum tuned to look good and stay gentle for neon tetras and serpae tetras.
This profile aims for:
soft blue-leaning daylight to flatter neon tetras
enough warm/red content so serpae tetras still look natural
slow transitions to avoid startle responses
dim moonlight that is low enough not to keep the fish “awake”
Fish-friendly lighting profile
These fish generally do well with:
gradual sunrise and sunset
moderate brightness, not harsh white
daylight in the roughly cool-white range, but not icy blue
moonlight for 30–60 minutes after sunset, then complete darkness
A good target daytime mix on RGB LEDs is approximately:
  R 90
  G 140
  B 180
That gives a soft, slightly cool daylight that makes neon tetras shimmer without washing out serpaes.
Why this profile works for neon and serpae tetras
Neon tetras
  They tend to look best under:
    slightly cool light
    moderate blue
    not too much harsh white
Serpae tetras
  They show better under:
    some warm/red balance
    not pure blue-heavy light
So this blend:
  R 90, G 140, B 180
lands in a nice middle ground:
  neon stripe pops
  red/orange body tones still look healthy
  overall light remains calm and natural

NOTE: Feeding mode will work independent of time sync state.




Possible states:
  Feeding mode interrupt
    Set flags and variables
  Feeding mode
    Do feeding lights
  Need to set time
    connect wifi
    sync time
    disconnect wifi
    If failed
      change lights to problem mode
      set delay to WIFI_SYNC_FAIL_DELAY_MS
      exit gracefully
  Normal light progression
    Sunrise
    Daylight
    Sunset
    Moonlight
    Night


How it works:

Step 1: NTP time sync
We can't set the lights until we know what time it is.
* Turn pixel zero to green to indicate we're ready.
* Turn pixel one to yellow to indicate we're waiting for time sync.
* Attempt to sync with NTP server.
* If NTP sync fails, turn pixel one to red and retry every 10 seconds.
* Turn pixel one to blue to indicate we have the correct time.
* store the date as lastSyncDate

Step 2: Put an interrupt on the feed button
* If the feed button is pressed, trigger feeding mode.

Step 2: Start a minute loop timer to set lights
* Sync the time if needed
* If we are feeding mode, do that and exit
  turn off feeding mode when done.
* Set the lights
    determine our current time-based state
      sunrise, daylight, sunset, moonlight, night
    and run the helper method to set the lights for that state
    darkness(), sunrise(), day(), sunset(), moonlight(), night()





*/
Implemented effects refactor (2026-11-29)
=======================================
The text above is the original project idea, including features not implemented
(such as the feed button). The current firmware is described here.

LightEffects.h/.cpp defines Effect::apply(context), SolidColorEffect,
TransitionEffect, GradientTransitionEffect, and NightDimEffect. Effects fill the
LED buffer and set brightness; AquariumLightController calls FastLED.show()
once per frame. TransitionEffect uses clamped, second-based smoothstep progress
for color and brightness. GradientTransitionEffect uses that progress through
an array of color stops. No effects or schedule entries are allocated with new.

TransitionController.h/.cpp selects effects from an ascending ScheduledEffect
array. Each effect lasts until the following entry, with the last entry wrapping
across midnight. It computes progress from the current clock, so booting midway
through a fade or an NTP clock correction immediately selects the right frame.
Invalid time or an invalid schedule keeps the strip black while waiting for a valid state.

AquariumLightController.cpp holds the effect instances and the schedule table.
To change the daily routine, edit the minute constants in the header and the
schedule table. Times are local wall-clock times, not astronomical sunrise:
  07:15 Sunrise: warm red/orange/gold/blue, brightness 5 -> 140
  08:00 Daylight: RGB(60,110,200), brightness 140
  21:00 Sunset: reverse gradient, brightness 140 -> 50
  21:45 Moonlight: RGB(0,0,60), brightness 50
  22:45 Moonset: same moon color, brightness 50 -> 20
  23:30 Night dim, continuing until 07:15: brightness 20, moon color at
        indices 0-9, 78-98, and 170-179, all other pixels black.
The original color/pattern changes at the moonlight/night-dim boundaries remain.
Night patches are clipped safely when using a shorter strip.

The main sketch uses 180 WS2812 LEDs, GRB order, GPIO 2, and the existing
credentials.h. Wi-Fi/time initialization is enabled. Wi-Fi retries are spaced
10 seconds apart. credentials.h must define WIFI_SSID and WIFI_PASSWORD;
do not publish that file. The build does not determine which physical board is
connected and does not upload firmware.

TestTimeManager getters do not advance time. Call update() to advance by the
configured increment. LightTestHelpers.h does this explicitly for sunrise and
sunset previews. For a manual preview, call testSunrise(getTestTimeManager(), lightController)
or testSunset(getTestTimeManager(), lightController) from a temporary test loop.

Validation:
  bash tests/run.sh
Host tests compile the actual effect/controller sources with small Arduino and
FastLED substitutes, using AddressSanitizer and UndefinedBehaviorSanitizer.
They cover schedule boundaries, midnight, invalid time, fade endpoints and
brightness direction, short-strip bounds, and test-clock/preview behavior.
In a debugger/ptrace sandbox that cannot run LeakSanitizer, use:
  ASAN_OPTIONS=detect_leaks=0 bash tests/run.sh
This disables only leak detection, leaving address/undefined checks enabled.

Arduino build with installed ESP8266 core and FastLED:
  arduino-cli compile --fqbn esp8266:esp8266:d1_mini_clone .
The D1 R2 & mini profile is esp8266:esp8266:d1_mini.
Host tests do not verify electrical output, Wi-Fi/NTP operation, or appearance
on the physical aquarium. Check those after uploading with the correct board.


Water temperature and OLED (2026-11-29)
======================================
Hardware settings are centralized in AquariumHardware.h. These GPIO numbers
are for the existing ESP8266 D1 mini / D1 R2 setup:

  Device/signal             Board label      GPIO
  Existing LED data         D4               2 (unchanged)
  DS18B20 data (DQ)          D5               14
  SSD1306 OLED SDA           D2               4
  SSD1306 OLED SCL           D1               5

Use a three-wire, externally powered DS18B20: VDD to 3.3V, GND to common GND,
and DQ to D5. Add a 4.7k ohm resistor from DQ to 3.3V (unless the sensor module
already has the pull-up). Do not infer probe wire functions from their colors;
check its pinout. Two-wire parasite power is not supported by this module.
For the confirmed 128x64 SSD1306 I2C OLED, use address 0x3C and a 3.3V-compatible
module connected to 3.3V/GND, SDA D2, SCL D1. All devices share ground; keep I2C
and OneWire pull-ups at 3.3V for the ESP8266. The existing LED power wiring stays
as it was. An SH1106 screen requires a different driver.

DS18B20 reference (power, conversion timing and pull-up):
https://www.analog.com/media/en/technical-documentation/data-sheets/DS18B20.pdf

WaterTemperatureSensor owns OneWire and DallasTemperature. begin() discovers
one DS18B20; update() requests a 12-bit conversion every two seconds and reads
it after 750 ms without waiting in delay(). A failed request, disconnected/CRC
failure sentinel, incomplete conversion, non-finite value, out-of-range value,
or the suspect 85 C power-on value invalidates the displayed reading. Discovery
retries after five seconds. The last valid reading remains visible during the
next normal conversion, at most about two seconds old. This aquarium-specific
policy deliberately does not report exactly 85 C as a confirmed measurement.

AquariumDisplay owns Adafruit_SSD1306. It consumes an AquariumStatus snapshot
rather than talking directly to the sensor or lighting controller. It renders
local HH:MM:SS, water temperature to one decimal place in F, and the current
lighting state. Missing time is --:--:--; missing/unreadable temperature is
shown as Measuring..., No sensor, Check probe, or Use 3-wire power. The display
refreshes at most twice per second; a missing screen or allocation failure
never stops lighting/sensing, and initialization is retried every five seconds.
TEMPERATURE_FAHRENHEIT in AquariumHardware.h selects F or C.

Startup now registers the LED strip and sends black immediately, before network
or peripheral initialization. There is no yellow/orange test pixel. The strip
stays black until a valid time selects a lighting state, and goes black again
if time becomes unavailable. This controls firmware-driven colors; it cannot
prevent electrical glitches before the processor starts running the sketch.

The sketch only coordinates the modules. Sensor polling runs between the 500 ms
lighting/time/display updates. NTP availability checks return immediately and
Wi-Fi connection messages are logged only when the connection changes to up.
Serial status includes time, lighting state, water temperature/status, and OLED
availability. Sensors/display are informational; no heater or temperature-driven
lighting control is implemented.

Dependencies (already installed locally): FastLED, OneWire, DallasTemperature,
Adafruit SSD1306, Adafruit GFX, Adafruit BusIO, and ESP8266 core/Wire/WiFi.
The host tests additionally exercise temperature conversion timing, failed
readings, sensor recovery, timer wraparound, OLED text/128x64 bounds, missing
screens, display initialization failure/recovery, and the black startup state.
These use test doubles for hardware libraries. Compile checks use the actual
installed libraries; physical sensing, display pixels and electrical startup
behavior must be checked on the assembled hardware after upload.
