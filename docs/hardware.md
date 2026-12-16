# Hardware

[← Back to overview](index.md)

Which boards the firmware runs on, which GPIO pins are used and how the
channel outputs are driven. Pins marked "planned" are not wired yet.

## Boards

| Board | Status | PlatformIO board | Notes |
|---|---|---|---|
| ESP32 DevKit (ESP-WROOM-32, CP2104 USB bridge) | Current, for development | `esp32dev` | Outputs go to LEDs on a breadboard |
| Waveshare Industrial 8-Channel ESP32-S3 WiFi Relay Module | Later, for the timer | not yet defined | Relays are probably controlled via an I2C expander; to verify for the exact module |

## Pins of the ESP32 DevKit

| Function | GPIO | Direction | Status | Notes |
|---|---|---|---|---|
| Channel 1 output | 16 | output | planned | LED on the breadboard |
| Channel 2 output | 17 | output | planned | LED on the breadboard |
| Channel 3 output | 18 | output | planned | LED on the breadboard |
| Channel 4 output | 19 | output | planned | LED on the breadboard |
| Channel 5 output | 21 | output | planned | LED on the breadboard |
| Channel 6 output | 22 | output | planned | LED on the breadboard |
| Channel 7 output | 23 | output | planned | LED on the breadboard |
| Channel 8 output | 25 | output | planned | LED on the breadboard |
| Start input (DI1) | 27 | input, pull-up | reserved | Active LOW: a button to GND starts the cycle |
| Wi-Fi reset | 0 | input, pull-up | in use | BOOT button, hold 3 s to erase the Wi-Fi settings |
| Status LED | 2 | output | in use | On-board LED, blinks once per second |

The timer uses three of the eight channels: cleaning agent, wash cycle and
rinse aid (see [MEIKO DV 80](meiko-dv80.md)). The other five channels are
prepared but disabled. The eight pins in the table are the breadboard test
and the prepared configuration; the pins are a proposal and change in one
place when the wiring is decided.

**Pins deliberately not used for outputs:**

| GPIO | Reason |
|---|---|
| 6 to 11 | Connected to the flash chip; using them crashes the board |
| 12, 15 | Strapping pins: their level at boot selects the boot mode |
| 14 | Strapping pin, kept free for later use |
| 34 to 39 | Input only, cannot drive an output |

## Output design

The cycle logic computes the state of each channel (on or off) and passes it
to an output module. The firmware never accesses pins directly from the cycle
logic. This keeps the board-specific part small:

- **Interface** (planned, `src/outputs.h`): `outputsBegin()` and
  `outputsSet(states[8])`.
- **Backend per board** (planned): direct GPIO for the DevKit, I2C expander
  for the Waveshare module. Each PlatformIO environment compiles only its own
  backend.
- **Safety rule:** `outputsBegin()` is the first call in `setup()` and
  switches all outputs off before Wi-Fi starts. After power-up every output is
  off, for every board.

## Wiring test on the breadboard (planned)

- One LED per channel output, each with a series resistor, to GND.
- One push button between the start input (GPIO 27) and GND. The input uses
  the internal pull-up, so the button only needs to connect the pin to GND.

![Breadboard wiring schematic: eight channel LEDs with 330 Ω resistors and the start button with pull-up](images/wiring-breadboard.svg)

![Breadboard wiring schematic: eight channel LEDs with 330 Ω resistors and the start button with pull-up](images/wiring-breadboard.svg)

The schematic shows the logic of the connections, not the physical position
of the pins on the board. Check the pin positions against the DevKit's pinout
before wiring.

Each channel output drives one LED through a 330 Ω series resistor. The value
is a common choice for a red or yellow LED at 3.3 V; any value between 220 Ω
and 470 Ω is suitable.

## Related pages

- [Development](development.md) — firmware build and upload
- [Project](project.md) — status and open items
