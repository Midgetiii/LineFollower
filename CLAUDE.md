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
- `Technische tekeningen/LineFollower Mechanisch.EASM` — mechanical assembly (eDrawings/SolidWorks, binary).
- `Datasheets/` — datasheets for the ESP32-S3, DRV8833, QTR-8x, MP1584EN and N20 motor. **Consult these when answering questions about configuration settings or giving pinout suggestions**: read the relevant PDF rather than relying on memory, and cite it. Things to check there: which ESP32-S3 pins are ADC1 (ADC2 cannot be used while Wi-Fi is active), strapping pins and pins reserved for flash/PSRAM, DRV8833 PWM input modes and nFAULT/nSLEEP behaviour, and the MP1584EN output-voltage setting.
- `Bill of materials/` — BOM table in Markdown.
- `Instructable/` and `Parcours/` — currently empty placeholders (build write-up and test track).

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

- `include/config.h` — the single place for pins **and all tuning values** (PWM, minimum PWM, motor inversion, sensor thresholds, PID gains, speeds, timeouts) and the `HARDWARE_TEST` / `SERIAL_DEBUG` flags. Change things here, not in the `.cpp` files. - **Pins** follow the electrical schematic: QTR LED1..8 = GPIO 18, 17, 16, 15, 7, 6, 5, 4; DRV8833 IN1–IN4 = 41, 40, 39, 38; nSLEEP = 42; nFAULT = 1; START = 45; Fault/Busy LEDs = 46/8.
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
- `main.cpp` — sets up the LEDs, runs `HardwareTest` or `StateMachine`, and prints sensor values plus position every 250 ms. It prints only in IDLE or test mode, so the control loop isn't slowed.

Serial output uses `Serial0` (UART0) throughout. This board builds with `ARDUINO_USB_CDC_ON_BOOT=0`, where the core only defines `Serial`, so `config.h` aliases `Serial0` to `Serial`. `platformio.ini` pins `espressif32 @ ^6.13.0` (Arduino core 2.0.x). Core 3.x changes the `analogWrite`/`ledc` API that `MotorDriver` uses.
