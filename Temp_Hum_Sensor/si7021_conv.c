/**
 * @file si7021_conv.c
 * @brief See si7021_conv.h.
 */
#include "si7021_conv.h"

#include <stdio.h>

int32_t si7021_temp_centi(uint16_t code)
{
  /* 175.72 °C * 100 = 17572 centi-degrees full scale; +32768 rounds the >>16. */
  int64_t scaled = ((int64_t)17572 * code + 32768) >> 16;
  return (int32_t)scaled - 4685;
}

uint8_t si7021_rh_percent(uint16_t code)
{
  int32_t rh = (int32_t)(((uint32_t)125u * code + 32768u) >> 16) - 6;
  /* The datasheet allows results slightly outside 0..100: clamp them. */
  if (rh < 0) {
    return 0u;
  }
  if (rh > 100) {
    return 100u;
  }
  return (uint8_t)rh;
}

uint16_t si7021_code(uint8_t msb, uint8_t lsb)
{
  return (uint16_t)(((uint16_t)msb << 8) | lsb);
}

size_t si7021_format_centi(char *out, size_t out_size, int32_t centi)
{
  if (out == NULL || out_size == 0u) {
    return 0u;
  }
  /* Work on the magnitude so -50 prints "-0.50", not "0.-50" or "-0.-50". */
  uint32_t mag = centi < 0 ? (uint32_t)(-(int64_t)centi) : (uint32_t)centi;
  int n = snprintf(out, out_size, "%s%lu.%02lu", centi < 0 ? "-" : "",
                   (unsigned long)(mag / 100u), (unsigned long)(mag % 100u));
  if (n < 0 || (size_t)n >= out_size) {
    return 0u;
  }
  return (size_t)n;
}
