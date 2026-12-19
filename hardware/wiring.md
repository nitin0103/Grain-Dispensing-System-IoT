# Wiring Guide

**Verify every connection against your actual modules and board before applying power.** The GPIO mapping for HX711 and servo comes from the project details supplied earlier. LCD SDA/SCL are assumptions.

## ESP32 signal connections

| Module | Module pin | ESP32 pin | Notes |
|---|---|---:|---|
| HX711 | DOUT / DT | GPIO 5 | Digital data |
| HX711 | SCK | GPIO 18 | Clock |
| HX711 | VCC | 3.3 V or module-rated supply | Check your HX711 breakout specification |
| HX711 | GND | GND | Common ground |
| Load cell | E+, E-, A+, A- | HX711 terminals | Match the load-cell wiring diagram; wire colors are not universal |
| Servo | Signal | GPIO 4 | PWM control |
| Servo | V+ | External regulated supply | Voltage/current depend on servo model |
| Servo | GND | Supply GND and ESP32 GND | Common ground is required |
| LCD backpack | SDA | GPIO 21 (assumed) | Confirm |
| LCD backpack | SCL | GPIO 22 (assumed) | Confirm |
| LCD backpack | VCC | Module-rated supply | Check backpack voltage and I2C pull-up voltage |
| LCD backpack | GND | GND | Common ground |

## Power and electrical precautions

1. Do not power the servo from the ESP32 3.3 V output.
2. Use a regulated servo supply that meets the servo's voltage and peak-current requirements.
3. Connect the servo supply ground and ESP32 ground together.
4. Confirm the I2C pull-up voltage. ESP32 GPIOs are not 5 V tolerant.
5. Confirm HX711 breakout supply and logic levels before connecting DOUT/SCK.
6. Power off before changing wiring.
7. Keep the load cell mechanically mounted and free from side loads.

## Before first power-up

- Check for shorts between VCC and GND.
- Check the ESP32 GPIO numbers against the exact board pinout.
- Confirm LCD I2C address with an I2C scanner if `0x27` does not respond.
- Confirm servo ground is common with ESP32 ground.
- Start with the servo linkage disconnected.
