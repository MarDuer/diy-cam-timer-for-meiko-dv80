# Specification — cam timer

[← Back to overview](index.md)

This document lists every requirement agreed so far for the ESP32 cam timer
that replaces the mechanical timer of a MEIKO DV 80 dishwasher. Each
requirement has an ID, a status and, where needed, a reference to the page
that explains it in more detail.

> **Status of the implementation: untested.** The firmware and the web
> interface are written, but they have not been tested as a whole. Only the
> parts listed under [Verification status](#verification-status) were checked
> on the board. The repository is not usable for the moment.

## Status values

| Status | Meaning |
|---|---|
| Implemented | In the firmware or the web page, not tested as a whole |
| Partly | Implemented, with a part still missing or not tested |
| Planned | Agreed, not yet implemented |
| Open | Not decided yet; the question is listed in [Open decisions](#open-decisions) |

## Machine and scope

| ID | Requirement | Status | Source |
|---|---|---|---|
| SC-1 | The timer replaces the mechanical cam timer of a MEIKO DV 80 | Implemented | [MEIKO DV 80](meiko-dv80.md) |
| SC-2 | The timer controls three relays: cleaning agent, wash cycle and rinse aid | Planned | [MEIKO DV 80](meiko-dv80.md) |
| SC-3 | Heating and filling are not controlled by the timer; they stay manual | Planned | [MEIKO DV 80](meiko-dv80.md) |
| SC-4 | The default cycle is 85.5 s, the length of the current machine. The service section of the web page can change it; it is stored on the board and the default is restored by "Werkseinstellung" | Implemented | [MEIKO DV 80](meiko-dv80.md) |
| SC-5 | Timing of the cleaning agent and rinse aid relays within the cycle | Open | [Open decisions](#open-decisions) |

## Hardware and power

| ID | Requirement | Status | Source |
|---|---|---|---|
| HW-1 | Current development board: ESP32 DevKit with ESP-WROOM-32 (PlatformIO board `esp32dev`) | Implemented | [Hardware](hardware.md) |
| HW-2 | Later target board: Waveshare ESP32-S3-ETH-8DI-8RO; firmware builds, not tested on the board | Partly | [Hardware](hardware.md) |
| HW-14 | The board is selected at build time with one define (`BOARD_ESP32_DEVKIT` or `BOARD_WAVESHARE_ESP32S3_8DI8RO`); the pin map is in `src/board.h` | Implemented | [Hardware](hardware.md) |
| HW-15 | On the Waveshare board the eight channel outputs are the eight relays on the TCA9554 I2C expander | Partly | [Hardware](hardware.md) |
| HW-16 | On the Waveshare board the start, pause and reset buttons are the digital inputs DI1 to DI3 (isolated) | Partly | [Hardware](hardware.md) |
| HW-17 | The status LED on the Waveshare board is the RGB LED on GPIO 38 | Partly | [Hardware](hardware.md) |
| HW-18 | Waveshare values not stated in the documentation (I2C address, relay and input polarity, flash size) are measured on the board before use | Planned | [Hardware](hardware.md) |
| HW-3 | The ESP has its own power supply and stays powered when the machine handle is opened | Planned | [Hardware](hardware.md) |
| HW-4 | The output pins are hidden behind one output module with one backend per board | Partly | [Hardware](hardware.md) |
| HW-5 | Breadboard test: one LED per channel output through a 330 Ω resistor | Partly | [Hardware](hardware.md) |
| HW-6 | Start button on GPIO 27, active LOW, internal pull-up, button to GND | Implemented | [Hardware](hardware.md) |
| HW-12 | Pause button on GPIO 33, active LOW, internal pull-up: toggles pause and resume | Implemented | [Hardware](hardware.md) |
| HW-13 | Reset button on GPIO 4, active LOW, internal pull-up: resets the cycle | Implemented | [Hardware](hardware.md) |
| HW-7 | Channel output pins on GPIO 16, 17, 18, 19, 23, 25, 26 and 32; GPIO 21 and 22 kept free for the I2C bus | Implemented | [Hardware](hardware.md) |
| HW-8 | Status LED on GPIO 2 blinks once per second | Implemented | [Hardware](hardware.md) |
| HW-9 | BOOT button (GPIO 0), held 3 s, erases the stored home Wi-Fi | Implemented | [Development](development.md) |
| HW-10 | Pins deliberately not used: 6 to 11 (flash), 12 and 15 (boot strapping), 14, 34 to 39 (input only) | Implemented | [Hardware](hardware.md) |
| HW-11 | Handle-open input on a free GPIO pin (the pause button is implemented on GPIO 33) | Open | [Open decisions](#open-decisions) |

## Cycle behaviour

| ID | Requirement | Status | Source |
|---|---|---|---|
| CY-1 | The cycle runs for the configured cycle length (default 85.5 s) and then stops by itself | Implemented | [Development](development.md) |
| CY-2 | The cycle is started from the web page (`/api/start`) or by the start button (GPIO 27) | Implemented | [Development](development.md) |
| CY-3 | Closing the machine handle starts a cycle from zero | Planned | [Open decisions](#open-decisions) |
| CY-4 | Opening the machine handle only breaks (pauses) the cycle; it never resets it | Planned | [Open decisions](#open-decisions) |
| CY-5 | Pause freezes the cycle time and switches all outputs off; resume continues from the same point | Implemented | [Development](development.md) |
| CY-6 | Paused time is not counted toward the cycle length | Implemented | [Development](development.md) |
| CY-7 | Reset stops the cycle and sets the cycle time back to 0.0 s | Implemented | [Development](development.md) |
| CY-8 | A separate reset button in the web interface performs the reset (not the handle) | Implemented | [Development](development.md) |
| CY-9 | Starting while paused has no effect; the cycle is continued with resume or reset | Implemented | [Development](development.md) |
| CY-10 | The cycle time is shown in seconds with one decimal, up to the cycle length | Implemented | [Development](development.md) |
| CY-11 | Each channel is on when the cycle is active, the time is inside its start and end, and the channel is enabled | Implemented | [Development](development.md) |
| CY-12 | A permanent-on flag switches a channel on regardless of the cycle | Implemented | [Development](development.md) |
| CY-17 | The pause button (GPIO 33) toggles pause and resume | Implemented | [Development](development.md) |
| CY-18 | The reset button (GPIO 4) stops the cycle and sets the time to 0.0 s | Implemented | [Development](development.md) |
| CY-13 | The cycle length can be changed in the service section of the web page, without a separate password | Implemented | [Development](development.md) |
| CY-14 | The cycle length can only be changed while no cycle is running or paused | Implemented | [Development](development.md) |
| CY-15 | A channel that ends after the new cycle length blocks the change; the message names the channel | Implemented | [Development](development.md) |
| CY-16 | The cycle length has no range restriction beyond a positive value up to 6553.5 s (the storage limit) | Implemented | [Development](development.md) |

## Channels and configuration

| ID | Requirement | Status | Source |
|---|---|---|---|
| CF-1 | Eight channels are prepared; three are used (cleaning agent, wash cycle, rinse aid), five are disabled but available | Implemented | [MEIKO DV 80](meiko-dv80.md) |
| CF-2 | Each channel has enabled, permanent, start and end; start and end are between 0.0 and the cycle length, with 0.1 s resolution | Implemented | [Development](development.md) |
| CF-3 | The configuration is rejected when start is after end or when a value is out of range | Implemented | [Development](development.md) |
| CF-4 | Enabled flags, start and end are stored on the board and survive a restart | Implemented | [Development](development.md) |
| CF-5 | The permanent flag is not stored: all outputs are off after power-up | Implemented | [Development](development.md) |
| CF-6 | Outputs are off immediately at power-up, before any network start | Partly | [Hardware](hardware.md) |
| CF-7 | Default channel assignment (which channel controls which relay) | Open | [Open decisions](#open-decisions) |

## Network and access

| ID | Requirement | Status | Source |
|---|---|---|---|
| NT-1 | The board always runs its own access point `CamTimer` with the password `password` | Implemented | [Development](development.md) |
| NT-2 | The board connects to a home Wi-Fi as a client when credentials are stored | Implemented | [Development](development.md) |
| NT-3 | The home Wi-Fi is entered on the web page and stored on the board | Implemented | [Development](development.md) |
| NT-4 | "WLAN vergessen" erases the stored home Wi-Fi; the access point stays on | Implemented | [Development](development.md) |
| NT-5 | The configuration page works without a router, through the access point at 192.168.4.1 | Implemented | [Development](development.md) |
| NT-6 | With a home Wi-Fi connection the page is reachable at `cam-timer.local` (mDNS) | Implemented | [Development](development.md) |
| NT-7 | Firmware updates over Wi-Fi (OTA) with the password `password` | Implemented | [Development](development.md) |
| NT-8 | The access point uses the router's channel when both networks are connected | Implemented | [Development](development.md) |
| NT-9 | The access point and OTA password are simple (`password`) for now and must be changed before real use | Planned | [Project](project.md) |

## Web interface

| ID | Requirement | Status | Source |
|---|---|---|---|
| WB-1 | The web interface is in German; code, comments and documentation are in English | Implemented | [Conventions](conventions.md) |
| WB-2 | Every request needs the password (HTTP basic auth, user `admin`, password `password`) | Implemented | [Development](development.md) |
| WB-3 | The page offers: live state, eight channel cards, a start button (while idle), one Pause/Weiter toggle button (while running or paused), a reset button, JSON view | Implemented | [Development](development.md) |
| WB-4 | The page has a WLAN section to connect to a home network and to forget it | Implemented | [Development](development.md) |
| WB-5 | The password can be changed through the web interface | Planned | [Project](project.md) |
| WB-6 | The access point can be switched off from the web page | Open | [Open decisions](#open-decisions) |

API endpoints and their purpose are listed in [Development](development.md#configuration-web-page).

## Software and process

| ID | Requirement | Status | Source |
|---|---|---|---|
| SW-1 | Firmware built with PlatformIO, Arduino framework | Implemented | [Development](development.md) |
| SW-2 | Python tools in one virtual environment (`.venv`, `uv.lock`) | Implemented | [Development](development.md) |
| SW-3 | Commands run through mise tasks | Implemented | [Checks](checks.md) |
| SW-4 | A Python simulator serves the same page and API without the board | Implemented | [Development](development.md) |
| SW-5 | Repository checks (lint, formatting, docs, template, commit messages) run locally and in CI on GitHub | Implemented | [Checks](checks.md) |
| SW-6 | The firmware build runs in CI on every push | Planned | [Checks](checks.md) |
| SW-7 | Automated tests for the cycle and channel logic on the PC | Open | [Open decisions](#open-decisions) |
| SW-8 | Hardware tests on the board are documented before they are relied on | Planned | [Project](project.md) |

## Behaviour diagrams

### Cycle state machine

Planned behaviour. Start, pause and reset are implemented, on the web page and
on the board buttons; the handle input is not wired yet.

```mermaid
stateDiagram-v2
  [*] --> Idle
  Idle --> Running: start (web, handle closed)
  Running --> Paused: pause (web, handle opened)
  Paused --> Running: resume (web)
  Running --> Idle: cycle time reaches the cycle length (default 85.5 s)
  Running --> Idle: stop (API only)
  Paused --> Idle: reset (web)
  Running --> Idle: reset (web)
  Idle --> Idle: reset (web)
```

### Boot sequence

Implemented: outputs off first, then the networks, then the cycle.

```mermaid
flowchart TD
  A[Power on] --> B[Outputs off]
  B --> C[Access point CamTimer starts]
  C --> D{Home Wi-Fi stored?}
  D -- yes --> E[Connect, up to 15 s]
  D -- no --> F[Access point only]
  E --> G[mDNS cam-timer.local]
  F --> H[Start OTA and web server]
  G --> H
  H --> I[Load channel configuration from flash]
  I --> J[Permanent flags off, cycle idle]
```

### Network

```mermaid
flowchart LR
  Phone[Phone or PC] -- "CamTimer, password" --> AP[Access point 192.168.4.1]
  Phone -- "home Wi-Fi" --> Router[Home router]
  AP --> Board[ESP32 board]
  Router -- "client, stored credentials" --> Board
  Board -- "cam-timer.local" --> Router
```

### Outputs

Planned for three relays, with eight channels in the configuration.

```mermaid
flowchart LR
  Cycle[Cycle time and state] --> Eval[Channel evaluation]
  Config[Channel configuration] --> Eval
  Eval --> Out[Output module]
  Out --> R1[Relay: cleaning agent]
  Out --> R2[Relay: wash cycle]
  Out --> R3[Relay: rinse aid]
  Out --> Spare[Channels 4 to 8: disabled]
```

### Handle, pause and reset (planned)

```mermaid
sequenceDiagram
  participant H as Machine handle
  participant E as ESP32 timer
  participant W as Web page
  H->>E: handle closed (start input)
  E->>E: cycle starts from 0.0 s
  H->>E: handle opened (pause input)
  E->>E: cycle paused, outputs off
  H->>E: handle closed again
  Note over E: Open: resume or restart from zero (decision pending)
  W->>E: reset
  E->>E: cycle stopped, time 0.0 s
```

## Verification status

What has been checked on the real board, and how:

| Item | Result |
|---|---|
| Access point `CamTimer` shown in the boot log, reachable from a phone | Verified by the project owner |
| Home Wi-Fi connection with stored credentials after a firmware update | Verified |
| Configuration saved on the page, read back from the board | Verified (channel 3 set to 50 to 60 s) |
| Configuration survives a restart | Verified with an earlier configuration |
| Pause freezes the cycle time and switches the outputs off, resume continues | Verified over the API |
| Reset sets the cycle time to 0.0 s | Verified over the API |
| OTA firmware and page upload | Verified |
| Start button on GPIO 27 | Verified by the project owner on the breadboard |
| GPIO outputs: off at power-up, channel 1 on in its window, off on pause and reset | Verified over the API |
| Cycle length: refused while running, refused for a channel that ends too late, factory reset | Verified over the API |

Not verified: the LEDs on the breadboard (the outputs were checked over the API
only), the pause and reset buttons on the board, relay outputs (none connected),
the handle input (not wired), validation of reversed start and end times, the
web page itself in a browser (except the access point from a phone), the
simulator against the board, a complete cycle over the full cycle length, and
the cycle length after a restart.

## Open decisions

| ID | Question | Related |
|---|---|---|
| SC-5 | When do the cleaning agent and rinse aid relays switch within the cycle? | SC-2, CY-1 |
| HW-11 | Which GPIO and which level (active LOW or HIGH) for the handle-open input? | CY-4 |
| CY-3 | After a pause, does closing the handle restart from zero or resume? | CY-3, CY-4 |
| CF-7 | Which channel controls which relay by default? | CF-1, SC-2 |
| WB-6 | Should the access point be switchable from the web page, or always on? | NT-1 |
| SW-7 | Should the cycle and channel logic get automated tests on the PC (PlatformIO `native`)? | SW-8 |

## Related pages

- [Hardware](hardware.md) — boards, pins and the output design
- [MEIKO DV 80](meiko-dv80.md) — the machine, sources and open questions
- [Development](development.md) — build, upload and the web API
- [Project](project.md) — status and open items
