# CEDD Air Mouse

Arduino project for an ESP32 and MPU6050 Bluetooth air mouse.

## Status

`CEDD/CEDD.ino` contains the Circuit Forge Version 2.0 air-mouse firmware
with a selectable Wokwi simulation mode. Hardware Bluetooth mode is the default.
Wokwi compilation, initialization, buttons, and movement directions were tested.
Hardware compilation and physical testing are pending.

## Physical hardware test

1. Open `CEDD/CEDD.ino` in Arduino IDE. Keep `CEDD_SIMULATION` set to `0`.
2. For the original ESP-WROOM-32 development board, select ESP32 Dev Module.
   Use Espressif ESP32 core 2.0.17 as the compatibility starting point for the
   original T-vK ESP32 BLE Mouse library. Newer cores may require library changes.
3. Install T-vK ESP32 BLE Mouse from its GitHub release ZIP using Arduino IDE's
   Add .ZIP Library menu. Install Adafruit MPU6050, Adafruit Unified Sensor,
   and Adafruit BusIO through Library Manager.
4. Connect MPU6050 VCC to 3V3, GND to GND, SDA to GPIO 21, and SCL to GPIO 22.
   Connect each button between its GPIO and GND, using separate contact groups.
   Left click uses 18, right click 19, scroll up 14, and scroll down 27.
5. Select the board's COM port, verify, and upload using a USB data cable.
6. Open Serial Monitor at 115200 baud and confirm setup completes. If it reports
   MPU6050 not found, inspect sensor power and I2C wiring before continuing.
7. Pair `ESP32 BLE Mouse` in the computer's Bluetooth settings.
8. Hold the sensor still to check drift, then rotate gently in both directions
   on each axis. Test clicks, click-and-drag, scrolling, and reconnection after restart.

Start with `baseSensitivity = 10.0`. Reduce it if movement is too fast.
Increase `threshold` gradually if small gyro readings cause unwanted movement.
The sketch has no gyro-bias calibration, so stationary drift may need further work.
Disconnect power to stop the device during testing. Fast rotations are clamped
to the BLE mouse report range to prevent movement values from wrapping.

## Wokwi simulation

1. Create an ESP32 project at https://wokwi.com/.
2. Copy `CEDD/CEDD.ino` into Wokwi's `sketch.ino`.
3. Replace Wokwi's `diagram.json` with `CEDD/diagram.json`.
4. Add `libraries.txt` using the contents of `CEDD/libraries.txt`.
5. Change `CEDD_SIMULATION` to `1` and start the simulation.
6. Open Serial Monitor at 115200 baud. Confirm the `SIMULATION ready` message.
7. Click the MPU6050 and adjust rotation Z for horizontal movement and
   rotation Y for vertical movement. Nonzero movement prints `MOVE x=... y=...`.
8. Press the labeled buttons or keyboard keys L/R/U/D with the diagram focused.
   Confirm left/right press and release messages and scroll direction messages.

With rotation Y/Z at zero, no movement messages should appear. Test both
positive and negative rotation values. Movement reports are limited to ten
per second for readability. The diagram disables simulated contact bounce.
This checks input processing through serial output. Bluetooth pairing and
actual cursor movement require physical hardware.

For hardware, change `CEDD_SIMULATION` to `0` and install the T-vK ESP32 BLE
Mouse library in addition to the Adafruit dependencies. Simulation mode excludes
Bluetooth headers and initialization from the Wokwi build.

## Project layout

```text
CEDD/
  CEDD.ino       ESP32 BLE air-mouse sketch
.gitignore      Generated files and local configuration exclusions
.gitattributes  Consistent text line endings
AGENTS.md       Contributor/agent workflow
README.md       Project setup and status
```

## Open the project

1. Clone this repository and select the development branch:

   ```sh
   git clone --branch dev https://github.com/jdnglsn/cedd-final-project.git
   cd cedd-final-project
   ```

2. In Arduino IDE, open `CEDD/CEDD.ino` inside this repository.
3. Keep the sketch inside the `CEDD` folder so Arduino's sketch naming
   requirement remains satisfied.

Install ESP32 board support and the ESP32 BLE Mouse (T-vK), Adafruit MPU6050,
Adafruit Unified Sensor, and Adafruit BusIO libraries before compiling.
The upstream sketch uses GPIO 21/22 for SDA/SCL and buttons connected to GND
on GPIO 18 (left), 19 (right), 14 (scroll up), and 27 (scroll down).
Pair with `ESP32 BLE Mouse` after uploading. Bluetooth functionality requires
physical hardware because Wokwi does not simulate ESP32 Bluetooth.

## Planned hardware

- ESP32 development board based on ESP-WROOM-32
- MPU6050 motion sensor breakout
- Four momentary buttons for left click, right click, and scrolling
- Bluetooth-capable computer, USB data cable, and prototype wiring

## Development workflow

All changes must be committed to `dev` first. Do not commit directly to `main`.
Use small, coherent commits with Conventional Commit messages:

```sh
git switch dev
git pull --ff-only origin dev
# Make and review a coherent change.
git add <changed-files>
git commit -m "docs: update project setup"
git push origin dev
```

Open a pull request from `dev` to integrate changes into `main`.

Do not commit generated binaries, build directories, credentials, or local
machine configuration. Keep example configuration free of secrets.

### Conventional Commits

Use `type(scope): description`. The scope is optional, as in
`docs: update the wiring guide`. Start the description with a verb and
describe one coherent change.

| Type | When to use it | Example |
| --- | --- | --- |
| `feat` | Add functionality | `feat(ble): add scroll controls` |
| `fix` | Correct a bug | `fix(input): debounce the click buttons` |
| `docs` | Update documentation | `docs: document the MPU6050 wiring` |
| `refactor` | Restructure code without changing behavior | `refactor(sensor): simplify gyro initialization` |
| `perf` | Improve performance | `perf(ble): reduce redundant mouse reports` |
| `test` | Add or update tests | `test(input): cover button release timing` |
| `build` | Change build tooling or dependencies | `build(arduino): pin the ESP32 core version` |
| `ci` | Change continuous integration | `ci: add an Arduino compile check` |
| `style` | Change code formatting only | `style: format the Arduino sketch` |
| `chore` | Maintain repository files or settings | `chore: update the pull request template` |

For a breaking change, add `!` before the colon, such as
`feat(input)!: change the default button pins`. Explain what users need to
change in a `BREAKING CHANGE:` footer.

## Reference

The planned design is informed by
[Circuit Forge's Air Mouse project](https://github.com/udit1567/Circuit_forge/tree/main/Air%20Mouse),
The sketch is adapted from its Version 2.0 ESP32 BLE `main.ino`
(upstream Git blob `4a6c2e55077c87842c9c85b2e18eedafecbd272d`).
