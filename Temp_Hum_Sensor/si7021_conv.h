/**
 * @file si7021_conv.h
 * @brief Si7021 raw-code -> physical units. Pure C, no HAL: host-tested in tests/.
 *
 * Formulas from the Si7021-A20 datasheet:
 *   RH   [%]  = 125    * code / 65536 - 6
 *   Temp [°C] = 175.72 * code / 65536 - 46.85
 * Integer maths only (no float on the hot path, no libm).
 */
#ifndef SI7021_CONV_H
#define SI7021_CONV_H

#include <stddef.h>
#include <stdint.h>

/** Temperature in hundredths of a degree C (2305 = 23.05 °C). Can be negative. */
int32_t si7021_temp_centi(uint16_t code);

/** Relative humidity in whole percent, rounded, clamped to 0..100. */
uint8_t si7021_rh_percent(uint16_t code);

/** Two bytes as read from the sensor (MSB first) -> 16-bit code. */
uint16_t si7021_code(uint8_t msb, uint8_t lsb);

/** Format centi-degrees as "23.05", "-0.50", ... Returns chars written (no NUL), 0 if it didn't fit. */
size_t si7021_format_centi(char *out, size_t out_size, int32_t centi);

#endif /* SI7021_CONV_H */
