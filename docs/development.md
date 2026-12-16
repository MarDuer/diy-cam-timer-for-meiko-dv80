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

The ESP32 firmware is built with [PlatformIO](https://platformio.org/). PlatformIO
is a Python tool, so it runs from the same `.venv` as everything else
(`uv run pio …`).

| File | Content |
|---|---|
| `platformio.ini` | Board, framework and serial settings (one environment: `esp32dev`) |
| `src/main.cpp` | Firmware: Wi-Fi setup, OTA, start input, LED, status |
| `src/cycle.*` | Channel outputs and the 85.5 s cycle (pure logic) |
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

### Wi-Fi setup and status page

The firmware uses the [WiFiManager](https://github.com/tzapu/WiFiManager)
library (`lib_deps` in `platformio.ini`, version pinned).

**First start (no Wi-Fi stored):** the board opens the access point
`CamTimer-Setup`, WPA2 password `password` (`kSetupApPassword` in
`src/main.cpp`). Connect a phone or computer to it, open
`http://192.168.4.1`, choose the home Wi-Fi and enter its password. The
credentials are stored on the board, and the board restarts into the
connected mode.

**Normal operation:** the board connects to the stored network. The status
page is at `http://cam-timer.local` (mDNS) or at the IP address shown in the
serial output (`mise run fw:monitor`). It shows the Wi-Fi name, the IP
address and the uptime.

**Erasing the Wi-Fi:** either hold the BOOT button (GPIO 0) for 3 seconds, or
press "Forget Wi-Fi and restart setup" on the status page. The board restarts
into setup mode.

The board's own setup page is only reachable while the setup access point is
up. Once connected, the Wi-Fi settings are not shown again.

### Configuration web page

The page `data/index.html` is stored on the board in LittleFS. It is served at
`http://cam-timer.local` after login (user `admin`, password `password`).

| Endpoint | Method | Purpose |
|---|---|---|
| `/` | GET | Configuration page |
| `/api/config` | GET | Channel configuration |
| `/api/config` | POST | Validate and store the configuration (enabled, start, end) |
| `/api/status` | GET | Running state, elapsed time, outputs |
| `/api/start` | POST | Start the 85.5 s cycle (until the start input is wired) |
| `/api/stop` | POST | Stop the cycle |

Times are in seconds with one decimal, 0.0 to 85.5. Eight channels are
prepared; not all have to be used. Saved channel times and enabled flags are
stored in the board's flash and survive a restart. The permanent flag is not
stored: all outputs are off after power-up.

The cycle runs 85.5 s and then stops. The start input is GPIO 27 (active
LOW, pull-up, not wired yet).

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
