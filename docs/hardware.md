# Hardware

[← Back to overview](index.md)

Which boards the firmware runs on, which GPIO pins are used and how the
channel outputs are driven. Pins marked "planned" are not wired yet.

## Boards

| Board | Status | PlatformIO board | Notes |
|---|---|---|---|
| ESP32 38-pin DevKit, generic (ESP-WROOM-32, CP2104 USB bridge) | Current, for development | `esp32dev` | Outputs go to LEDs on a breadboard. Pinout source: [ESPboards, 38-pin DevKit](https://www.espboards.dev/esp32/esp32-38pin-devkit-generic/) |
| Waveshare Industrial 8-Channel ESP32-S3 WiFi Relay Module | Later, for the timer | not yet defined | Relays are probably controlled via an I2C expander; to verify for the exact module |

## Pins of the ESP32 DevKit

| Function | GPIO | Direction | Status | Notes |
|---|---|---|---|---|
| Channel 1 output | 16 | output | implemented | LED on the breadboard |
| Channel 2 output | 17 | output | implemented | LED on the breadboard |
| Channel 3 output | 18 | output | implemented | LED on the breadboard |
| Channel 4 output | 19 | output | implemented | LED on the breadboard |
| Channel 5 output | 23 | output | implemented | LED on the breadboard |
| Channel 6 output | 25 | output | implemented | LED on the breadboard |
| Channel 7 output | 26 | output | implemented | LED on the breadboard |
| Channel 8 output | 32 | output | implemented | LED on the breadboard |
| I2C bus (reserved) | 21, 22 | I2C SDA, SCL | reserved | Not used for outputs: kept for the I2C bus of the later board |
| Start button (DI1) | 27 | input, pull-up | implemented | Active LOW: a button to GND starts a new cycle from zero |
| Pause button | 33 | input, pull-up | implemented | Active LOW: toggles pause and resume |
| Reset button | 4 | input, pull-up | implemented | Active LOW: stops the cycle and sets the time to 0.0 s |
| Wi-Fi reset | 0 | input, pull-up | in use | BOOT button, hold 3 s to erase the Wi-Fi settings |
| Status LED | 2 | output | in use | On-board LED, blinks once per second |

The timer uses three of the eight channels: cleaning agent, wash cycle and
rinse aid (see [MEIKO DV 80](meiko-dv80.md)). The other five channels are
prepared but disabled. The eight pins in the table are the breadboard test
and the prepared configuration; the pins are a proposal and change in one
place when the wiring is decided.

**Check against the board:** the [ESPboards pinout of the 38-pin DevKit](https://www.espboards.dev/esp32/esp32-38pin-devkit-generic/)
lists the status of every pin. The pins in use are:

- **"safe"** on this board: GPIO 18, 19, 23, 25, 26, 27 and 32.
- **UART2 pins** (usable as GPIO if UART2 stays unused): GPIO 16 and 17.
- **Strapping pins** (used with their normal function): GPIO 0 (BOOT button) and
  GPIO 2 (on-board LED). GPIO 0 must be HIGH during boot; the BOOT button only
  pulls it LOW when pressed.

The page does not state the physical side of each pin, so the breadboard
wiring has to be checked against the silkscreen of your board.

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

- **Interface** (implemented, `src/outputs.h`): `outputsBegin()` and
  `outputsSet(states[8])`.
- **Backend per board**: direct GPIO for the DevKit (implemented, `src/outputs.cpp`),
  I2C expander for the Waveshare module (planned). Each PlatformIO environment compiles only its own
  backend.
- **Safety rule:** `outputsBegin()` is the first call in `setup()` and
  switches all outputs off before Wi-Fi starts. After power-up every output is
  off, for every board.

## Wiring test on the breadboard

- One LED per channel output, each with a series resistor, to GND.
- Three push buttons, each between its GPIO pin and GND: start (GPIO 27), pause
  (GPIO 33) and reset (GPIO 4). The inputs use the internal pull-up, so each
  button only needs to connect its pin to GND.

![Breadboard wiring schematic: eight channel LEDs with 330 Ω resistors and the start button with pull-up](images/wiring-breadboard.svg)

The schematic shows the logic of the connections, not the physical position
of the pins on the board. Check the pin positions against the DevKit's pinout
before wiring.

Each channel output drives one LED through a 330 Ω series resistor. The value
is a common choice for a red or yellow LED at 3.3 V; any value between 220 Ω
and 470 Ω is suitable.

## Breadboard test plan

Goal: show the cycle on the board without any relay or machine. Each channel
switches one LED, and the start button starts the cycle. The GPIO output
module is implemented; the test itself has not been run yet.

### Parts

| Part | Quantity | Note |
|---|---|---|
| ESP32 38-pin DevKit (ESP-WROOM-32) | 1 | Powered by USB, no external supply |
| Breadboard | 1 | Half size is enough |
| LED | 8 | Any colour; red or yellow needs the 330 Ω value |
| Resistor | 8 | 330 Ω (any value from 220 Ω to 470 Ω works) |
| Push button | 3 | Normally open: start, pause and reset |
| Jumper wires | about 25 | Male-to-male for the board, male-to-female if needed |

The test can start with three LEDs (channels 1 to 3, the ones the machine
uses). Add the other five later.

### Wiring

Each channel uses the same circuit: GPIO pin, resistor, LED, GND.

| Channel | GPIO pin | Resistor | LED |
|---|---|---|---|
| 1 | 16 | 330 Ω | LED 1, anode toward the resistor |
| 2 | 17 | 330 Ω | LED 2 |
| 3 | 18 | 330 Ω | LED 3 |
| 4 | 19 | 330 Ω | LED 4 |
| 5 | 23 | 330 Ω | LED 5 |
| 6 | 25 | 330 Ω | LED 6 |
| 7 | 26 | 330 Ω | LED 7 |
| 8 | 32 | 330 Ω | LED 8 |

Steps:

1. Place the ESP32 on the breadboard so that its GND pin is on the GND rail
   (the blue or black rail).
2. For each channel, put one resistor from the GPIO pin's row to an empty
   row on the breadboard.
3. Put the LED in the next row. The long leg (anode, +) goes to the resistor,
   the short leg (cathode, −) goes to the GND rail.
4. Start button: one side to GPIO 27, the other side to the GND rail. Pause
   button: one side to GPIO 33, the other side to the GND rail. Reset button:
   one side to GPIO 4, the other side to the GND rail. The firmware enables the
   internal pull-up on all three pins, so no resistors are needed. Pressing a
   button pulls its pin LOW (active LOW). The firmware debounces the buttons,
   so one press counts once.
5. Check the wiring before power-up: no GPIO pin may touch the 3.3 V or the
   5 V rail, and the LEDs must not be connected directly to the board's pins
   without a resistor.

### Test procedure

1. Flash the firmware with the output module built in (`mise run fw:upload`).
2. Open the configuration page through the access point or the home network.
3. Set channel 1 to 0.0 to 10.0 s, channel 2 to 20.0 to 30.0 s and channel 3
   to 40.0 to 50.0 s. Save the configuration.
4. Press the button, or press "Testlauf starten" on the page. Each LED must
   light for its time window and go out afterwards.
5. Press "Pause" during a window: all LEDs must go off, and "Weiter" must
   continue from the same point.
6. Press "Zyklus zurücksetzen": all LEDs go out and the time returns to 0.0 s.
7. Power-cycle the board: all LEDs must stay off until a cycle starts.

**Expected behaviour:** an LED is on only when its channel is enabled and the
cycle is running, not paused, and inside the window. The permanent flag turns
an LED on regardless of the cycle.

### Safety

- The LEDs are low-power: a 330 Ω resistor at 3.3 V gives about 4 mA per LED.
  Do not connect a relay or a motor to these pins without a driver stage.
- The GPIO pins are rated for about 12 mA each. Keep one LED per pin.
- Disconnect the board from USB before changing the wiring.

## Related pages

- [Development](development.md) — firmware build and upload
- [Project](project.md) — status and open items
