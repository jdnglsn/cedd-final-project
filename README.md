# CEDD Air Mouse

Arduino project for an ESP32 and MPU6050 Bluetooth air mouse.

New collaborators should read [CONTRIBUTING.md](CONTRIBUTING.md) for setup,
commits, synchronization, and pull requests. Use the
[hardware test record](docs/HARDWARE_TESTING.md) to share physical test results.
Report problems or propose tasks through GitHub Issues using the templates.

## Status

`CEDD/CEDD.ino` contains the Circuit Forge Version 2.0 air-mouse firmware
with a selectable Wokwi simulation mode. Hardware Bluetooth mode is the default.
The previous version passed Wokwi input testing. The updated calibration,
debounce, and scrolling behavior requires another interactive test.
Physical testing is pending.
Both updated modes compile for ESP32 Dev Module using the installed toolchain.
The current hardware configuration compiles using 1,143,621 bytes of flash and
39,556 bytes of RAM. The earlier simulation build used 288,093 bytes of flash
and 21,908 bytes of RAM; simulation was not rebuilt for the latest defaults.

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
6. Keep the sensor still during startup calibration (about three seconds).
   Open Serial Monitor at 115200 baud and confirm setup completes. If it reports
   MPU6050 not found, inspect sensor power and I2C wiring before continuing.
7. Pair `ESP32 BLE Mouse` in the computer's Bluetooth settings.
8. Hold the sensor still to check drift, then rotate gently in both directions
   on each axis. Test clicks, click-and-drag, scrolling, and reconnection after restart.

The hardware default is a sensitivity of `5.0` for a slower first test.
This is a starting value pending physical testing. Increase it for faster movement.
Increase the deadzone gradually if small gyro readings cause unwanted movement.
Reset the board while stationary to repeat calibration if drift occurs.
Calibration assumes the sensor remains still during measurement.
Use the configurator to swap or invert axes for your sensor mounting.
Pin assignments and timing constants are grouped at the top of the sketch.
The default MPU6050 address is `0x68` (AD0 low). Startup waits 1 second,
then averages 400 gyro samples spaced 5 ms apart. Bias values print at startup.
SDA/SCL use GPIO 21/22. The default axes use Z for horizontal and Y for vertical,
with X inverted. These directions assume the mounting used by the reference
design and may need adjustment after assembly.
Buttons use 25 ms debounce. Scrolling repeats every 150 ms without pausing
pointer movement. Holding both scroll buttons cancels scrolling.
Serial Monitor reports Bluetooth connection and disconnection transitions.
Disconnect power to stop the device during testing. Fast rotations are clamped
to the BLE mouse report range to prevent movement values from wrapping.

## Configure the mouse over USB

1. Upload the updated sketch once in hardware mode (`CEDD_SIMULATION = 0`).
2. Close Arduino Serial Monitor. Keep the mouse plugged in by USB and still
   while it calibrates. Pair it over Bluetooth to try changes as you make them.
3. In File Explorer, open the `configurator` folder and double-click
   **Open CEDD Configurator.cmd**. If you downloaded a ZIP, extract the full
   archive first so the launcher and script are in the same folder.
   The launcher applies `RemoteSigned` only to its PowerShell session. If the
   trusted repository download is marked as coming from the internet, open
   the script's **Properties** and choose **Unblock** if available.

4. Turn off **Demo mode** if enabled. On the **Mouse** tab, select the ESP32
   COM port and click **Connect / read**. If the board restarts
   when the app opens the port, wait for startup calibration and click again.
5. On **Pointer**, change a setting and click **Apply** to try it immediately. Click **Save
   to mouse** to apply the current values and store them across restarts.
   **Try defaults** applies the factory
   values temporarily. Save again if you want to keep those defaults.
6. Close the app to free the COM port for Arduino IDE. The mouse can run over
   Bluetooth without USB once it has a separate power source.

Device actions unlock after **Connect / read** gets a valid CEDD settings reply.
The connection label shows the selected port once verified and confirms when
settings are saved to the mouse.

The **Demo** tab works without hardware. Move the Horizontal and Vertical sliders
to simulate gyro rotation and see how the settings affect the dot. **Reset demo**
centers the dot and zeroes the simulated rotation. The live readout shows
rotation in rad/s, the signed movement per preview update, and why movement
may stop. A nonzero output at the preview edge still indicates a movement
command. The preview updates more slowly than the ESP32 and stays inside
the app window.

The **Presets** tab starts with Precision (3), Normal (5), and Fast (8).
Select a slot to preview its settings and click **Load into Pointer** to use them.
To update a slot on this PC, edit the Pointer values, return to Presets, select
the slot, and click **Overwrite selected preset**. To use the
preset on the mouse, connect it and click **Load into Pointer**, then **Apply** or
**Save to mouse**. Connecting reads the mouse's active settings first.

| Symptom | Adjustment |
| --- | --- |
| Too fast or too slow | Try sensitivity 3 or 7. The factory value is 5. |
| Drifts at rest | Reset while stationary first, then try a deadzone of 0.05 rad/s. |
| Small movements are ignored | Try 0.02 rad/s and check for drift. |
| Axes swapped | Enable **Swap horizontal and vertical axes**. |
| Axis moves backward | Toggle the corresponding **Invert** checkbox. |

Test one adjustment at a time. Hold the mouse still, move in each direction,
and try clicking a small target. Power-cycle after saving to check persistence.
Scroll timing remains adjustable in the sketch via `SCROLL_MS`.

## Wokwi simulation

1. Create an ESP32 project at https://wokwi.com/.
2. Copy `CEDD/CEDD.ino` into Wokwi's `sketch.ino` and add `CEDD/MouseSettings.h` as `MouseSettings.h`.
3. Replace Wokwi's `diagram.json` with `CEDD/diagram.json`.
4. Add `libraries.txt` using the contents of `CEDD/libraries.txt`.
5. Change `CEDD_SIMULATION` to `1` and start the simulation.
6. Leave rotation Y/Z at zero during calibration. Open Serial Monitor at
   115200 baud and confirm the `SIMULATION ready` message.
7. Click the MPU6050 and adjust rotation Z for horizontal movement and
   rotation Y for vertical movement. Nonzero movement prints `MOVE x=... y=...`.
8. Press the labeled buttons or keyboard keys L/R/U/D with the diagram focused.
   Confirm left/right press and release messages and scroll direction messages.

With rotation Y/Z at zero, no movement messages should appear. Test both
positive and negative rotation values. Movement reports are limited to ten
per second for readability. The diagram disables simulated contact bounce.
This checks input processing through serial output. Bluetooth pairing and
actual cursor movement require physical hardware.

To test the update, enable button bounce by removing `"bounce": "0"` from
button attributes. Hold each click for at least 25 ms and check one press/release
pair. Hold a scroll button while changing rotation to check concurrent output.
Hold both scroll buttons to check cancellation. To check bias calibration,
set a small constant rotation before startup and keep it unchanged through
calibration. Output should remain stationary until the rotation value changes.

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
