# CEDD Air Mouse

Arduino project for an ESP32 and MPU6050 Bluetooth air mouse.

## Status

`CEDD/CEDD.ino` contains the original Circuit Forge Version 2.0 ESP32 BLE
air-mouse firmware. Compilation and hardware testing are pending.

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
The sketch is imported from its Version 2.0 ESP32 BLE `main.ino` without
functional changes (upstream Git blob `4a6c2e55077c87842c9c85b2e18eedafecbd272d`).
