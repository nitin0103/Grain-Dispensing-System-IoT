# Working Principle

1. The ESP32 initializes the HX711, servo PWM, LCD, Wi-Fi, and HTTP server.
2. At startup, the firmware captures a raw HX711 reading as the tare baseline.
3. The HX711 provides subsequent raw readings. The firmware converts the difference from the baseline into grams using a calibration factor.
4. The ESP32 serves the dashboard over the local Wi-Fi network.
5. The user enters a target quantity in grams and sends a request to `/api/dispense`.
6. The firmware opens the servo gate.
7. The firmware compares the measured quantity with the target. When the target is reached, or the timeout expires, it closes the gate.
8. The dashboard polls `/api/status` and displays the latest weight and state; the LCD displays the weight locally.

## Measurement assumption

This implementation assumes the load cell measures the quantity being dispensed as an increasing weight relative to the startup tare. If your actual arrangement weighs the remaining grain in a container (so the measured weight decreases), the comparison logic must be reversed or redesigned. Confirm the mechanical arrangement before use.

## Control limitations

The gate is controlled with a simple open/close threshold. Grain already falling after the servo closes can cause overshoot. A practical system may need a calibrated early cutoff, feed-rate control, or a two-stage coarse/fine dispensing strategy.
