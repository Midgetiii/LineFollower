# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project overview

A line-following robot (school/maker project). Documentation, folder names and serial/log messages are in **Dutch**; keep new docs and user-facing strings in Dutch unless asked otherwise.

Hardware:
- **MCU:** ESP32-S3-WROOM-1 N16R8 on a breakout board that has its own power regulation (PlatformIO board `freenove_esp32_s3_wroom`).
- **Motor driver:** DRV8833 dual H-bridge driving two GA12-N20 6 V 1000 RPM DC motors
- **Line sensor:** Pololu QTR-8A, 8-channel *analog* IR array, read via ESP32-S3 ADC pins
- **Power:** 2× CS-CWE700SL 3.7 V LiPo in series (7.4 V nominal, 8.4 V full), feeding the breakout board and DRV8833 VM. There's no separate buck converter any more. The schematic PDF still shows the old 2CR11108 + MP1584EN, and the MP1584EN datasheet is still in `Datasheets/`.
- **UI:** ON/OFF slide switch, Start/Stop push button, "Driver Fault" LED and "Busy" LED (1 kΩ resistors)

## Repository layout

- `Code/LineFollowerCode/` — firmware, a **PlatformIO** project (Arduino framework, `espressif32` platform). Run all PlatformIO commands from this folder.
- `Technische tekeningen/LineFollower Elektrisch.pdf` — electrical schematic (the KiCad sources were removed from the repo). Use it to check wiring, but pin numbers in the code live in `include/config.h`.
- `Technische tekeningen/Mechanisch/` — mechanical assembly `LineFollower Mechanisch.EASM` (eDrawings/SolidWorks, binary) and the 3D-print parts as STL: BaseFrame, HatFrame, MotorHolder, Glider, BatteryHolder.
- `Datasheets/` — datasheets for the ESP32-S3, DRV8833, QTR-8x, MP1584EN and N20 motor. **Consult these when answering questions about configuration settings or giving pinout suggestions**: read the relevant PDF rather than relying on memory, and cite it. Things to check there: which ESP32-S3 pins are ADC1 (ADC2 cannot be used while Wi-Fi is active), strapping pins and pins reserved for flash/PSRAM, DRV8833 PWM input modes and nFAULT/nSLEEP behaviour, and the MP1584EN output-voltage setting.
- `Bill of materials/` — BOM table in Markdown.
- `Instructable/Readme.md` (build guide) and `Gebruiksaanwijzing/Readme.md` (user manual) — Dutch docs that describe the wiring, `config.h` settings and robot behaviour. Update them when pins, settings or behaviour change.
- `Parcours/` — empty placeholder for the test track.

## Build and upload

`pio` is not on PATH; it is installed at `~/.platformio/penv/Scripts/pio.exe` (normally used via the VS Code PlatformIO extension).

```sh
cd Code/LineFollowerCode
~/.platformio/penv/Scripts/pio.exe run                    # build
~/.platformio/penv/Scripts/pio.exe run -t upload          # flash
~/.platformio/penv/Scripts/pio.exe device monitor -b 115200
```

There are no unit tests (`test/` only has the PlatformIO template README).

## Firmware architecture

- `include/config.h` — pins, hardware flags (`HARDWARE_TEST`, `BLUETOOTH`, `SLOW_DECAY`, `INVERT_*`, PWM frequency, sensor thresholds) and the **default** tuning values (speeds, PID gains, `MIN_PWM`, calibration/search/timeout values). Change pins and flags here, not in the `.cpp` files.
- **Pins** follow the electrical schematic: QTR LED1..8 = GPIO 18, 17, 16, 15, 7, 6, 5, 4; DRV8833 IN1–IN4 = 41, 40, 39, 38; nSLEEP = 42; nFAULT = 1; START = 45; Fault/Busy LEDs = 46/8.
  - GPIO45 and GPIO46 are strapping pins with internal pull-downs at reset. GPIO45 sets VDD_SPI: low means 3.3 V flash. The START button and the LED-plus-resistor to GND can only pull these pins low, so they're safe. Never add an external pull-up to them.
  - GPIO15–18 are on ADC2, so don't enable Wi-Fi without moving those sensors to ADC1.
  - GPIO33–37 are taken by the octal PSRAM (N16R8).
- `MotorDriver` — DRV8833. `drive(left, right)` takes −255…255. Motor A (left) is on `IN1/IN2`, motor B (right) on `IN3/IN4`. It uses 20 kHz `analogWrite` PWM, slow decay by default (`SLOW_DECAY`; speed 0 then brakes), and maps any non-zero speed onto `MIN_PWM…255`. `stop()` lets the motors coast and `brake()` shorts them. `enable()` drives nSLEEP and waits tWAKE (1 ms). `fault()` reads nFAULT.
- `SensorArray` — 12-bit `analogRead` of the 8 QTR channels (index 0 = leftmost). `calibrate()` tracks min/max per sensor, and `normalized()` gives 0 (background) to 1000 (line). Without calibration it falls back to the full ADC range. `position()` returns a centroid in −3.5…+3.5 and ignores values under `NOISE_FLOOR`. It returns `false` if no sensor is above `LINE_THRESHOLD`.
- `PIDController` — PID with output limit, conditional integration (anti-windup), integral clamped to `I_LIMIT`, and a low-pass-filtered D term.
- `LineFollower` — PID → differential drive around `BASE_SPEED`, and wheels may run backward. When the line is lost it turns toward the last seen side, and after `LOST_TIMEOUT_MS` it brakes and `update()` returns `false`.
- `StateMachine` — drive mode (`HARDWARE_TEST=false`): IDLE → (START) CALIBRATE if not yet calibrated, otherwise RUN. During calibration the robot turns back and forth over the line for `CAL_MS`. START in RUN returns to IDLE. A DRV8833 fault leads to FAULT (Fault LED on, START resets). The control loop runs every `LOOP_MS`, with `dt` measured in `micros()`.
- `HardwareTest` — the old test sequence (`HARDWARE_TEST=true`): motor A forward/back, B forward/back, then both, with 2 s per step and 500 ms pauses. A second press aborts.
- `Button` — debounced START button (active LOW, `INPUT_PULLUP`). `wasPressed()` returns true once per press. Holding the button at boot doesn't count as a press.
- `Settings` — the runtime tuning values (`settings.kp`, `baseSpeed`, `minPwm`, …). They're initialised from the `config.h` defaults, loaded from NVS (`Preferences`, namespace `linefollower`) at boot, and saved with the `save` command. `MotorDriver`, `LineFollower` and `StateMachine` read `settings`, not the `Config::` defaults, so new tunables belong in both `Settings` and the `params[]` table in `Commands.cpp`. If you change the struct layout, bump `VERSION` in `Settings.cpp`.
- `BleUart` — Bluetooth LE serial link using the Nordic UART Service, advertised as `Config::BLE_NAME`. The ESP32-S3 has **no classic Bluetooth**, so `BluetoothSerial` can't be used. Received characters pass from the BLE task to `loop()` through a FreeRTOS queue. Output is sent as 20-byte notifications, at most one every 5 ms.
- `Commands` — text commands, the same over BLE and USB serial: `help`, `show`, `set <name> <value>`, `save`, `defaults`, `start`, `stop`, `calibrate`, `sensors`, `debug on|off`. Start/stop/calibrate come back as an `Action`, which `main.cpp` passes to `StateMachine::command()` (or toggles `HardwareTest`).
- `Log` (`Out`) — a `Print` that writes to both `Serial0` and BLE. Use `Out.print/println/printf` for user-facing messages.
- `main.cpp` — sets up the LEDs, loads the settings, starts BLE, runs `HardwareTest` or `StateMachine`, and handles commands. When `settings.debug` is on it prints the START/nFAULT state, the sensor values and the position every 250 ms, but only in IDLE or test mode, so the control loop isn't slowed.

Serial output goes through `Out`, which wraps `Serial0` (UART0). This board builds with `ARDUINO_USB_CDC_ON_BOOT=0`, where the core only defines `Serial`, so `config.h` aliases `Serial0` to `Serial`. `platformio.ini` pins `espressif32 @ ^6.13.0` (Arduino core 2.0.x). Core 3.x changes the `analogWrite`/`ledc` API that `MotorDriver` uses.
