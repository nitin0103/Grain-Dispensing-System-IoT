# Components and Their Roles

- **ESP32 development board:** reads the sensor, controls the servo, hosts the HTTP server, and connects to Wi-Fi.
- **Load cell:** converts applied force into a small electrical signal.
- **HX711:** amplifies and digitizes the load-cell signal for the ESP32.
- **Servo motor:** moves the mechanical gate between closed and open positions.
- **16x2 I2C LCD:** displays the measured quantity and operating state.
- **Power supply:** provides stable power. The servo should have a suitable external supply.
- **Hopper and gate mechanism:** stores grain and controls its flow. Mechanical design is prototype-specific.

Exact load-cell capacity, servo model, power-supply rating, and hopper dimensions were not provided. Add the actual part numbers after checking your prototype.
