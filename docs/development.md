# Development

[← Back to overview](index.md)

How the Python environment is set up, how the ESP32 firmware is built, and
which tools run in it.

## One Python environment

There is **exactly one virtual environment** (`.venv` in the project root) and
**exactly one `uv.lock`**. Everything Python-based in the repository uses them:

| Used for | Package |
|---|---|
| Firmware build, upload, monitor | `platformio` |
| Commit messages | `commitizen` |
| Lint and format of Python scripts | `ruff` |
| Documentation website | `zensical` |

Set up or refresh it:

```bash
uv sync
```

The environment is created by uv. Do not create or edit `.venv` by hand.

## Firmware (PlatformIO)

Environments in `platformio.ini`:

| Environment | Board | Build flag | Tasks |
|---|---|---|---|
| `esp32dev` | ESP32 38-pin DevKit | `BOARD_ESP32_DEVKIT` | `fw:build`, `fw:upload`, `fw:ota` |
| `waveshare-s3` | Waveshare ESP32-S3-ETH-8DI-8RO | `BOARD_WAVESHARE_ESP32S3_8DI8RO` | `fw:build:waveshare`, `fw:upload:waveshare`, `fw:ota:waveshare` |

The board define selects the pin map in `src/board.h` and the output backend in
`src/outputs.cpp`. The rest of the firmware is shared. Pins and board-specific
values are described in [Hardware](hardware.md).

The ESP32 firmware is built with [PlatformIO](https://platformio.org/). PlatformIO
is a Python tool, so it runs from the same `.venv` as everything else
(`uv run pio …`).

| File | Content |
|---|---|
| `platformio.ini` | Board, framework and serial settings (one environment: `esp32dev`) |
| `src/main.cpp` | Firmware: start-up, OTA, buttons, outputs, LED, main loop |
| `src/buttons.*` | Debounced start, pause and reset buttons |
| `src/outputs.*` | GPIO output driver for the channel outputs |
| `src/network.*` | Access point and home Wi-Fi |
| `src/cycle.*` | Channel outputs and the cycle (pure logic, configurable length) |
| `src/settings.*` | Persistent channel configuration (flash) |
| `src/web.*` | Web page and JSON API |
| `data/index.html` | Configuration web page (stored in LittleFS on the board) |
| `tools/simulator/` | Python simulator of the web interface |

| Setting | Value | Why |
|---|---|---|
| `board` | `esp32dev` | Generic ESP32 board, matches the ESP-WROOM-32 DevKit |
| `framework` | `arduino` | Simplest start; can be changed to ESP-IDF later |
| `monitor_speed` | `115200` | Baud rate of the serial output |

| Task | Effect |
|---|---|
| `mise run fw:build` | Compile the firmware |
| `mise run fw:upload` | Compile and flash the connected board over USB |
| `mise run fw:ota` | Compile and flash the board over Wi-Fi (OTA, `cam-timer.local`) |
| `mise run fw:uploadfs` | Upload the web page (`data/`) over USB |
| `mise run fw:uploadfs:ota` | Upload the web page over Wi-Fi |
| `mise run sim:web` | Run the web interface simulator on the PC |
| `mise run fw:monitor` | Show the serial output (Ctrl+C to exit) |
| `mise run fw:clean` | Remove build output in `.pio/` |

The first build downloads the ESP32 toolchain and the Arduino libraries. That
takes several minutes and needs internet access; later builds are fast.

**Flashing:** connect the DevKit with a USB data cable. PlatformIO finds the
serial port automatically. To list the ports it sees, run
`uv run pio device list`. On Linux your user must be in the `dialout` group to
access the port without `sudo`: `sudo usermod -aG dialout "$USER"`, then log in
again.

Build output goes to `.pio/`, which is ignored by Git.

### Updates over Wi-Fi (OTA)

Once the board runs firmware with OTA support, updates no longer need the USB
cable. `mise run fw:ota` builds the environment `esp32dev-ota` in
`platformio.ini` and uploads it to `cam-timer.local` (password `password`, as
`kOtaPassword` in `src/main.cpp`). The board must be on the home network.

The firmware that first contains OTA support must be flashed over USB
(`mise run fw:upload`). If the board is in setup mode, OTA is not available.

### Network: access point and home Wi-Fi

The board always runs its own access point and, when stored, connects to the
home Wi-Fi as a client. Both work at the same time.

| Network | Name | Password | Address |
|---|---|---|---|
| Access point (always on) | `CamTimer` | `password` (`kApPassword` in `src/network.cpp`) | `http://192.168.4.1` |
| Home Wi-Fi (client) | entered on the page | entered on the page | `http://cam-timer.local` or the address in the serial output |

**Access point without a router:** connect a phone or computer to `CamTimer`
and open `http://192.168.4.1`. The configuration page works without the home
network.

**Home Wi-Fi:** on the configuration page, section "WLAN", enter the network
name and password and press "Verbinden". The credentials are stored on the
board and used at every start. "WLAN vergessen" erases them; the access point
stays on.

**Erasing the home Wi-Fi by hardware:** hold the BOOT button (GPIO 0) for
3 seconds.

The access point uses the radio channel of the home router when both are
connected (ESP32 limitation).

### Configuration web page

The page `data/index.html` is stored on the board in LittleFS. It is served at
`http://192.168.4.1` (access point) and at `http://cam-timer.local` (home
network), after login (user `admin`, password `password`).

| Endpoint | Method | Purpose |
|---|---|---|
| `/` | GET | Configuration page |
| `/api/config` | GET | Channel configuration |
| `/api/config` | POST | Validate and store the configuration (enabled, start, end) |
| `/api/status` | GET | Running state, elapsed time, outputs |
| `/api/start` | POST | Start the cycle (also started by the start button on GPIO 27) |
| `/api/stop` | POST | Stop the cycle (not used by the page any more; the API keeps it) |
| `/api/pause` | POST | Pause the cycle: cycle time freezes and all outputs go off |
| `/api/resume` | POST | Continue a paused cycle from the same point |
| `/api/reset` | POST | Stop the cycle and set the cycle time back to 0.0 s |
| `/api/service` | GET | Cycle length, factory default and whether a cycle runs |
| `/api/service` | POST | Set the cycle length (`cycleSec`); only while idle, no channel may end after it |
| `/api/service/reset` | POST | Restore the factory cycle length of 85.5 s |
| `/api/wifi` | GET | Access point and home Wi-Fi status |
| `/api/wifi` | POST | Connect to a home Wi-Fi (`ssid`, `password`), stored on the board |
| `/api/wifi/forget` | POST | Erase the stored home Wi-Fi |

Times are in seconds with one decimal, 0.0 to 85.5. Eight channels are
prepared; not all have to be used. Saved channel times and enabled flags are
stored in the board's flash and survive a restart. The permanent flag is not
stored: all outputs are off after power-up.

The cycle runs for the cycle length (default 85.5 s) and then stops. Pause freezes the cycle time and switches all
outputs off; resume continues from the same point. Paused time is not counted.
Reset stops the cycle and sets the time back to 0.0 s.

**Buttons on the board** (active LOW, internal pull-up, debounced, one press
counts once):

| Button | GPIO | Action |
|---|---|---|
| Start | 27 | starts a new cycle from zero |
| Pause | 33 | toggles pause and resume |
| Reset | 4 | stops the cycle and sets the time back to 0.0 s |

Planned: the machine handle will only pause the cycle, not reset it. Its input
pin is still open.

**Uploading the page:** `mise run fw:uploadfs` over USB, or
`mise run fw:uploadfs:ota` over Wi-Fi. Firmware and page are separate
uploads.

### Simulator (without the board)

`mise run sim:web` starts the same page and API on the PC at
`http://127.0.0.1:8080` (user `admin`, password `password`). The simulator
is implemented in `tools/simulator/server.py`. Its cycle logic and validation
mirror `src/cycle.cpp` and `src/web.cpp`. The simulator keeps the configuration
only in memory; it does not store it.

## Adding a dependency

```bash
uv add --dev <package>      # development tool, in [dependency-groups].dev
uv add <package>            # runtime dependency of a script (rarely needed here)
uv remove --dev <package>   # remove again
```

Each command updates `pyproject.toml`, `uv.lock` and `.venv` in one step.

> **`uv.lock` is versioned.** It pins exact versions including hashes and
> makes the state reproducible — on another machine, in CI and for the agent
> that picks up work a week later.

## Python scripts

Scripts that are more than a few lines of shell belong in Python. They live in
`scripts/` and run through uv, so they see the same environment:

```bash
uv run python scripts/<name>.py
```

Python code is linted and formatted with Ruff (see [Checks](checks.md)).
Tests are not set up yet; they are added with `uv add --dev pytest` when a
script needs them.

## Tools and how to reach them

Everything runs through mise tasks so the command is always the same:

| Tool | Task | What it does |
|---|---|---|
| ruff check | `mise run lint:py` | Style and error checking |
| ruff format | `mise run format:py` | Formatting |
| — | `mise run fix` | Fix and format everything possible |
| — | `mise run check` | Check everything, change nothing (same as CI) |

## Configuration

Python settings live in the root `pyproject.toml`:

| Section | Content |
|---|---|
| `[tool.uv]` | `package = false`: a tool environment, not a distributable package |
| `[dependency-groups].dev` | Development tools |
| `[tool.ruff]` | Line length, target version |
| `[tool.ruff.lint]` | Enabled rule sets |
| `[tool.commitizen]` | Conventional Commits |
