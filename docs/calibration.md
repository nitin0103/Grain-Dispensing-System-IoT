# HX711 Calibration Procedure

**Do not use the placeholder calibration factor as if it were calibrated.** The factor depends on your load cell, HX711 module, mounting, and wiring.

1. Mechanically mount the load cell in its final orientation.
2. Keep the platform empty and stable.
3. Flash the firmware and record the startup raw tare value printed in the serial monitor.
4. Place a known reference mass on the platform (for example, a verified 100 g mass).
5. Record the raw reading. Repeat and average several stable readings.
6. Calculate:

   `counts_per_gram = (loaded_raw - tare_raw) / known_mass_in_grams`

7. Replace `HX711_COUNTS_PER_GRAM` in `firmware/main/app_config.h` with the calculated signed value.
8. Rebuild and flash.
9. Test at multiple known masses across the intended operating range.
10. If the reading decreases when mass is added, the factor may be negative; preserve the sign or adjust the wiring/logic consistently.

## Calibration quality

Check zero stability, repeatability, linearity, and mechanical friction. Recalibrate if the load cell mounting or wiring changes. Do not calibrate with grain moving or the servo vibrating the platform.
