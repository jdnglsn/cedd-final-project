# Hardware test record

Copy this checklist into an issue or PR and fill in the results for your build.

- Commit tested
- Tester and date
- ESP32 board model
- ESP32 core version
- Arduino IDE version
- BLE Mouse and Adafruit library versions
- Computer OS and Bluetooth adapter
- Sensor mounting orientation and changed tuning values

## Procedure

1. Check the README wiring with power disconnected.
2. Compile hardware mode and record flash/RAM usage.
3. Upload, place the sensor still, and reset. Wait for calibration to finish.
4. Pair with `ESP32 BLE Mouse` and check the connection message.
5. Perform the checks below. Record actual results and any unexpected behavior.

| Check | Expected result | Actual result |
| --- | --- | --- |
| Stationary for 30 seconds | Cursor remains approximately still | |
| Rotation on both axes in both directions | Correct cursor direction | |
| Single left/right clicks | One action per press | |
| Hold left and move | Drag continues until release | |
| Hold each scroll button | Repeated scroll in correct direction | |
| Move while scrolling | Both remain responsive | |
| Hold both scroll buttons | Scrolling cancels | |
| Power cycle while paired | Recalibrates and reconnects | |
| Disconnect/reconnect while clicking | Buttons release correctly afterward | |

Report persistent drift, reversed axes, missed clicks, or reconnection failures
with the settings and reproduction steps. Physical testing is pending until a
tester records results. Wokwi checks do not verify Bluetooth or real sensor noise.
