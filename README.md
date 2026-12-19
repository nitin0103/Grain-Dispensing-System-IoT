# IoT-Based Grain Dispensing System

An ESP32-based reference implementation for dispensing a requested quantity of grain using a load cell, HX711 amplifier, servo gate, LCD, and a Wi-Fi web dashboard.

> **Important — reconstructed reference implementation:** This repository was created from the project description available in the conversation. It is not a recovery of your original college project source code. The pin assignments below reflect the details previously provided, but the exact circuit, calibration constant, mechanical arrangement, and end-to-end behavior must be checked against your physical prototype before you claim that this code was used or tested in it.

## Features in this implementation

- ESP-IDF firmware (C) for ESP32.
- HX711 load-cell reading through GPIO bit-banging.
- Servo PWM using the ESP-IDF LEDC driver.
- 16x2 I2C LCD support using the ESP-IDF I2C master driver.
- Wi-Fi station connection.
- HTTP server hosted by the ESP32.
- Browser dashboard served by the ESP32 with live status polling.
- Target quantity entry and a dispense/stop interface.
- Dispensing stops when the measured increase from the tare baseline reaches the requested target.

## What is known versus what is reconstructed

### Project details previously supplied by the developer

- Controller: ESP32.
- Weight sensor: load cell with HX711.
- HX711 DOUT: GPIO 5.
- HX711 SCK: GPIO 18.
- Servo signal: GPIO 4.
- LCD: 16x2 I2C, address `0x27`.
- The ESP32 connects to Wi-Fi and exposes a web interface.
- The intended workflow includes entering a target quantity, displaying weight, and operating a servo gate.

### Reconstructed / must be verified on the actual hardware

- This repository uses **ESP-IDF**, as requested for this GitHub version. Your original firmware framework was not independently verified.
- LCD SDA/SCL are assigned to GPIO 21/22 as common ESP32 defaults; confirm your board wiring.
- HX711 calibration factor is a placeholder and must be calibrated with known weights.
- The implementation treats dispensed quantity as the increase in load-cell reading after tare. Confirm that your sensor mechanically measures the dispensed grain in this way.
- Servo pulse limits, direction, open/closed angles, and gate mechanics need physical calibration.
- The LCD driver assumes a common PCF8574 backpack mapping. Some LCD backpacks use a different mapping.
- No evidence has been supplied that this exact source has been flashed, compiled, or tested on your prototype.
- This version does not claim custom application-level FreeRTOS task design. ESP-IDF itself uses FreeRTOS internally.

## Hardware

| Component | Purpose |
|---|---|
| ESP32 development board | Main controller and Wi-Fi |
| Load cell | Measures weight |
| HX711 module | Amplifies and digitizes load-cell signal |
| Servo motor | Opens/closes the grain gate |
| 16x2 LCD with I2C backpack | Local display |
| Regulated servo supply | Powers servo (sized for the servo) |
| Jumper wires / mechanical hopper | Connections and grain path |

## Pin map used by this reference

| Signal | ESP32 GPIO |
|---|---:|
| HX711 DOUT | 5 |
| HX711 SCK | 18 |
| Servo PWM | 4 |
| LCD SDA | 21 (assumption; verify) |
| LCD SCL | 22 (assumption; verify) |

**Power warning:** Do not power a servo from the ESP32 3.3 V pin. Use a suitable regulated supply for the servo and connect the supply ground to ESP32 ground. Check the servo's signal-voltage requirements and the ESP32 board's electrical limits. Never connect the load cell directly to GPIO pins; connect it to the HX711 module.

See [`hardware/wiring.md`](hardware/wiring.md) and [`hardware/components.md`](hardware/components.md).

## Repository structure

```text
Grain-Dispensing-System-IoT/
├── README.md
├── CMakeLists.txt
├── sdkconfig.defaults
├── firmware/
│   └── main/
│       ├── CMakeLists.txt
│       ├── app_main.c
│       ├── app_config.h
│       ├── hx711.c
│       ├── hx711.h
│       ├── servo.c
│       ├── servo.h
│       ├── lcd_i2c.c
│       ├── lcd_i2c.h
│       └── www/
│           ├── index.html
│           ├── style.css
│           └── script.js
├── hardware/
│   ├── wiring.md
│   └── components.md
├── docs/
│   ├── working-principle.md
│   ├── architecture.md
│   ├── calibration.md
│   └── testing-checklist.md
└── LICENSE
```

## Software requirements

- ESP-IDF 5.1 or newer (the code uses the new I2C master driver API available in ESP-IDF 5.x).
- ESP32 target.
- USB data cable and a serial monitor.
- A browser on a device connected to the same Wi-Fi network.

## Configure and build

Open an ESP-IDF terminal in the repository root:

```bash
idf.py set-target esp32
```

Edit `WIFI_SSID` and `WIFI_PASSWORD` in `firmware/main/app_config.h` before building. Do not commit your real Wi-Fi password to a public repository.

Then build, flash, and monitor:

```bash
idf.py build
idf.py -p PORT flash monitor
```

Replace `PORT` with the serial port for your board (for example, `COM5` on Windows or `/dev/ttyUSB0` on Linux). The firmware prints the ESP32 IP address after connecting to Wi-Fi. Open that IP address in a browser connected to the same network.


## Calibration is mandatory

The HX711 output is not automatically in grams. Follow [`docs/calibration.md`](docs/calibration.md) and set `HX711_COUNTS_PER_GRAM` in `app_config.h`. The current value is only a placeholder. Do not operate the gate with an uncalibrated scale.

## API endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/` | Dashboard |
| GET | `/style.css` | Dashboard stylesheet |
| GET | `/script.js` | Dashboard JavaScript |
| GET | `/api/status` | Current reading and state as JSON |
| POST | `/api/dispense` | Start with JSON `{"target_g": 250}` |
| POST | `/api/stop` | Stop dispensing |

## Safety and limitations

- Test with the hopper empty and the servo linkage disconnected first.
- Use a physical emergency stop or power disconnect during development.
- A load-cell system can overshoot due to grain flow after the gate closes. This simple implementation does not provide predictive cutoff compensation.
- This is a learning/reference implementation, not a certified weighing or safety system.
- Do not expose the ESP32 HTTP server directly to the public internet. It has no authentication or TLS in this starter version.

## Suggested GitHub repository description

`ESP32 + HX711 load-cell based IoT grain dispenser with servo control, LCD feedback, and an ESP-IDF hosted web dashboard.`

## Suggested first commit

`Add ESP-IDF firmware, ESP32 web dashboard, and hardware documentation`
