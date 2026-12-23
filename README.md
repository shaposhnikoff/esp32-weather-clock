<h1 align="center">ESP32-S3 Weather Clock</h1>

<p align="center"><b>A large digital clock with date, weather and Wi-Fi signal for a Waveshare ESP32-S3 board with a 1024 x 600 RGB display.</b></p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-E7352C?logo=espressif&logoColor=white" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.0-E7352C?logo=espressif&logoColor=white" alt="ESP-IDF 5.5.0">
  <img src="https://img.shields.io/badge/PlatformIO-6.1.18-F5822A?logo=platformio&logoColor=white" alt="PlatformIO 6.1.18">
  <img src="https://img.shields.io/badge/LVGL-8.3.11-343839" alt="LVGL 8.3.11">
  <img src="https://img.shields.io/badge/Python-3.12-3776AB?logo=python&logoColor=white" alt="Python 3.12">
</p>

<p align="center">
  <b>EN</b> | <a href="README.ru.md">RU</a> | <a href="README.ua.md">UA</a>
  &nbsp;·&nbsp; <a href="#hardware">Hardware</a>
  &nbsp;·&nbsp; <a href="#quick-start">Quick start</a>
  &nbsp;·&nbsp; <a href="#configuration">Configuration</a>
  &nbsp;·&nbsp; <a href="#testing">Testing</a>
  &nbsp;·&nbsp; <a href="docs/board-reference.md">Board notes</a>
</p>

![Clock face rendered by the native LVGL preview](docs/screenshots/clock-digital.png)

<p align="center"><sub>Capture of the real LVGL UI from the native renderer, not a photo of the board. Fixture: Friday, 20 November 2026, 20:11:13, 4° overcast.</sub></p>

## Why this clock

- **One config file, no runtime settings.** Wi-Fi, time, display and weather parameters live in one TOML file. It is validated before every build and compiled into immutable C constants. There is no settings menu, NVS override, serial command or remote configuration.
- **Secret-safe tooling.** Validation errors do not echo your password, and the private TOML, generated headers and firmware images are ignored by git.
- **The UI never waits on the network.** Wi-Fi, NTP and HTTPS weather run in their own FreeRTOS tasks. After the first NTP sync the clock keeps running through Wi-Fi outages.
- **Host-side preview and tests.** The same LVGL UI code renders on your computer, and pixel checks cover the seconds scale, minute reset, midnight and both time formats.
- **Pinned toolchain.** Python, PlatformIO, the espressif32 platform, ESP-IDF and LVGL versions are fixed, and `uv.lock` / `dependencies.lock` are committed.

## Features

- Large HH:MM digits (Barlow Condensed Light, 448 px) with a fixed orange colon.
- Optional analog face (`face = "analog"`): a rectangular dial across the whole screen below the top row, with hour, minute and orange second hands in the same palette. The bottom seconds scale and counter are not shown.
- Three text faces: `calendar` (a tear-off calendar page with sunrise, sunset and day length computed from the configured coordinates, plus the time in figures and in colloquial words), `poster` (the time spelled out in large capitals, seconds included) and `terminal` (a shell session with `date`, a large `watch` clock and the weather). Words follow `locale`: Russian, Ukrainian or English.
- 60-mark seconds scale: at second N exactly N marks are orange, and the scale clears at :00. A separate seconds counter sits on the right.
- Localized weekday and date: Russian, Ukrainian or English.
- Current temperature and weather description from [Open-Meteo](https://open-meteo.com/) (descriptions are in English).
- Wi-Fi signal bars from the actual RSSI.
- 350 ms flip animation for changed hour digits; minute digits switch immediately.
- 24-hour or 12-hour format (12-hour mode shows 01..12).
- Brightness 0..100. Values between 0 and 100 use about 100 Hz software PWM on the backlight switch.
- Dashes on screen until NTP time arrives, and dashes in place of weather that is missing or too old.

<table>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-waiting.png" alt="Waiting for NTP" width="400"><br><sub>Waiting for NTP</sub></td>
    <td align="center"><img src="docs/screenshots/clock-midnight.png" alt="Local midnight, Ukrainian locale" width="400"><br><sub>Local midnight, Ukrainian locale</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/flip-upper.png" alt="Hour flip, upper phase" width="400"><br><sub>Hour flip, upper phase</sub></td>
    <td align="center"><img src="docs/screenshots/flip-lower.png" alt="Hour flip, lower phase" width="400"><br><sub>Hour flip, lower phase</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-analog.png" alt="Analog face" width="400"><br><sub><code>face = "analog"</code></sub></td>
    <td align="center"><img src="docs/screenshots/clock-calendar.png" alt="Calendar face" width="400"><br><sub><code>face = "calendar"</code></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-poster.png" alt="Poster face" width="400"><br><sub><code>face = "poster"</code></sub></td>
    <td align="center"><img src="docs/screenshots/clock-terminal.png" alt="Terminal face" width="400"><br><sub><code>face = "terminal"</code></sub></td>
  </tr>
</table>

## Hardware

- Waveshare ESP32-S3-Touch-LCD-5 family board with a **1024 x 600** RGB panel. The tested board is marked ESP32-S3-Touch-LCD-5, but its panel needs the 1024 x 600 mode; the 800 x 480 mode showed vertical stripes.
- Use the `waveshare-esp32-s3-touch-lcd-5b` board profile (the default in `platformio.ini` and the example config). It names the panel mode, not a separately verified PCB revision.
- 16 MB flash and octal PSRAM, as set in `platformio.ini` and `sdkconfig.defaults`.
- The CH422G I/O expander (I2C on SDA 8 / SCL 9) drives LCD reset and the backlight.
- Touch and the RTC are not used. Every boot waits for NTP.

Panel timing, pinout sources and cache settings are in [docs/board-reference.md](docs/board-reference.md).

## Quick start

Requirements: [uv](https://docs.astral.sh/uv/) and a C compiler (for the native tests). uv installs Python 3.12, PlatformIO Core 6.1.18 and the other tools from `uv.lock`. The first build downloads espressif32 6.12.0, ESP-IDF 5.5.0 and LVGL 8.3.11. Generated fonts are bundled, so npm is only needed to regenerate them.

```sh
uv sync --frozen
cp clock.config.example.toml clock.config.toml
chmod 600 clock.config.toml
# Edit clock.config.toml with your Wi-Fi credentials.
make validate
make build
```

Flash and watch the log:

```sh
make ports
make deploy PORT=/dev/cu.usbmodem21211201
make monitor PORT=/dev/cu.usbmodem21211201
```

Replace the sample port with your device. `deploy` validates, builds and uploads; `build` alone does not write to the board, and `deploy` needs an explicit port. The log shows Wi-Fi, NTP and weather updates separately. The first valid time and every minute change appear immediately; later hour-digit changes animate.

Run `make help` for the full list of targets. `CONFIG=path/to/file.toml` selects a different config file.

> [!WARNING]
> Build outputs contain your Wi-Fi credentials. Never publish your private TOML, generated headers, firmware images or flash dumps.

## Flash from the browser

Open [https://shaposhnikoff.github.io/esp32-weather-clock/](https://shaposhnikoff.github.io/esp32-weather-clock/) in Chrome or Edge on a computer, connect the board over USB, enter the Wi-Fi and clock settings and press the button. Nothing needs to be installed.

The settings go from the page straight to the board, into a separate `config` partition. They are not sent anywhere, and the published firmware contains no passwords. Anyone with physical access to the board can read them from its flash.

The page configures Wi-Fi, the 12/24-hour format, language, clock face, brightness and the weather coordinates. NTP servers, sync interval, timezone and the weather polling policy stay compiled in from `clock.config.example.toml`.

The page is built by GitHub Actions on every push to `main`. It is published only after Pages is turned on once: **Settings → Pages → Source: GitHub Actions**. Every build also has a `web-flasher` artifact with the same page. To run it locally, unpack it and serve the folder on `localhost`; browsers do not allow USB access from a file.

To build the page yourself, run `make web` and `make web-serve` (needs Node.js 22).

## Configuration

All application parameters live in `clock.config.toml` (start from [clock.config.example.toml](clock.config.example.toml)). Validation runs before build and upload. Any change needs a rebuild and upload.

| Section | Parameters |
| --- | --- |
| root | `board`: the verified 5B software profile |
| `wifi` | `ssid`, `password`; an empty password means an open network |
| `time` | `ntp_servers`: 1..3 hosts; `sync_interval_seconds`: 60..86400 |
| `time` | `timezone`: `Europe/Kyiv`, `Etc/UTC` or `UTC`; `format`: `24h` or `12h` |
| `time` | `locale`: `ru_RU`, `uk_UA` or `en_US`; controls weekday and month text |
| `display` | `brightness`: integer 0..100; no automatic screen timeout. `face`: `digital` (default), `analog`, `calendar`, `poster` or `terminal` |
| `weather` | `latitude`: -90..90; `longitude`: -180..180 |
| `weather` | `update_seconds`: 60..86400; `request_timeout_ms`: 1000..60000 |
| `weather` | `stale_after_seconds`: 60..604800 |

Notes:

- Weather defaults to Kyiv, 50.45 / 30.523. Requests start only after Wi-Fi and NTP are ready.
- If a request fails, the previous reading stays on screen until it is older than `stale_after_seconds`, then the weather shows dashes.
- Brightness 0 is off and 100 is always on. Intermediate values use software PWM over the CH422G switch; real flicker and duty cycle have not been measured on hardware.

## How it works

```text
clock.config.toml -> validate -> private C header -> PlatformIO build -> explicit deploy
                                                                            |
boot -> panel + backlight -> dashes on screen
     -> Wi-Fi/NTP worker -> UTC valid -> local time -> UI updates (flip, seconds scale)
                         -> weather task (HTTPS, Open-Meteo) -> snapshot -> UI
```

- **Time.** A dedicated worker handles Wi-Fi reconnects (backoff 1, 2, 4 ... 60 s, reset after getting an IP) and restarts SNTP. Time becomes valid only after a real SNTP sync callback; the UI then converts UTC with the configured POSIX timezone.
- **Weather.** A separate task waits for Wi-Fi and NTP, then calls Open-Meteo over HTTPS and checks the server with the ESP certificate bundle. Responses are limited to 4095 bytes and validated: temperature, integer WMO code, integer UTC timestamp. Weather is not stored in NVS.
- **UI.** LVGL redraws only fields that changed. Cached RGB565 glyphs use one canvas per digit; the hour flip folds the old upper half for 175 ms and unfolds the new lower half for 175 ms.

More detail: [startup and background tasks](docs/diagrams/clock-flow.md), [digital face transitions](docs/diagrams/digital-face-flow.md), [time service](docs/time-service.md), [UI geometry and fonts](docs/ui-design.md).

## Project layout

```text
src/
  main.c                 startup and LVGL loop
  board.c                panel, I2C/CH422G reset and backlight
  network_time.c         background Wi-Fi reconnect and NTP
  clock_ui.c, flip_digit.c   face selection, digital and analog faces, hour flip
  clock_faces.c          calendar, poster and terminal faces
  clock_words.c, clock_sun.c number words and phrases; sunrise and sunset
  clock_weather*.c       HTTPS weather worker and bounded JSON parsing
  fonts/                 generated LVGL fonts and their OFL licenses
tools/
  clockctl.py, config.py validated config, private header, build and deploy
  verify_build.py        clean source-copy build check
  device_check.py        boot check over USB serial: NTP + weather
  preview/               native rendering of the same UI code
  generate_fonts.sh      font regeneration (lv_font_conv)
tests/                   config, timezone, native network and weather tests
boards/                  PlatformIO board definitions
docs/                    board notes, design, verification, diagrams, screenshots
```

## Testing

```sh
make test          # pytest + native Wi-Fi/NTP and weather parser tests
make lint          # ruff
make preview       # native LVGL render with pixel checks
make verify-build  # clean firmware build; checks a TOML change rebuilds the image
```

Build the firmware once first so the pinned SDK and LVGL are installed. If PlatformIO packages are in a custom location, set `CJSON_DIR` to its `framework-espidf/components/json/cJSON` directory for the native weather test.

Coverage:

- Strict configuration and secret-safe errors, timezone rules.
- Network recovery against a fake FreeRTOS/ESP-IDF layer: no valid time from Wi-Fi alone, reconnect backoff, SNTP restart.
- Invalid weather responses, parsed by the production cJSON parser.
- Rendered pixels: growing seconds, minute reset, constant colon, midnight, both time formats, no redraw for identical clock values.

With a board connected, `uv run python -m tools.device_check <port>` resets it and waits for both NTP sync and a weather update in the serial log. It does not flash. The full record of what was checked on host and hardware is in [docs/verification.md](docs/verification.md).

## Credits and license

- Weather data: [Open-Meteo](https://open-meteo.com/) ([API docs](https://open-meteo.com/en/docs)), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The temperature is rounded model data, not a local sensor reading.
- Fonts: Barlow Condensed Light and Roboto Condensed, under the SIL Open Font License. License texts are in [src/fonts/](src/fonts/).
- Board pinout and panel timing follow Waveshare's official ESP32-S3-Touch-LCD-5 examples; see [docs/board-reference.md](docs/board-reference.md).

The repository does not include a license file for the project's own source code yet.
