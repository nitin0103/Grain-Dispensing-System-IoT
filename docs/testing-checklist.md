# Bench Testing Checklist

Record the actual result/date for each item before describing it as tested.

- [ ] ESP32 builds successfully with the selected ESP-IDF version.
- [ ] Firmware flashes and boots.
- [ ] HX711 responds consistently.
- [ ] Empty-platform tare is stable.
- [ ] Known reference masses produce acceptable readings.
- [ ] LCD displays readable text at the expected I2C address.
- [ ] Servo moves to the intended closed position.
- [ ] Servo moves to the intended open position without binding.
- [ ] Servo supply does not reset the ESP32.
- [ ] ESP32 joins the configured Wi-Fi network.
- [ ] Serial monitor prints the assigned IP address.
- [ ] Dashboard loads from the ESP32 IP address.
- [ ] `/api/status` returns valid JSON.
- [ ] Start request is rejected for invalid target values.
- [ ] Stop request closes the gate.
- [ ] Dispensing stops at the target in repeated tests.
- [ ] Timeout closes the gate if target is not reached.
- [ ] Overshoot and sensor disconnection behavior are evaluated.

Do not tick a box until you have physically performed that test.
