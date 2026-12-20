/**
 * @file timer_math.c
 * @brief See timer_math.h.
 */
#include "timer_math.h"

#include <stddef.h>

uint32_t timer_kernel_clock_hz(uint32_t pclk_hz, uint32_t apb_prescaler)
{
  return apb_prescaler <= 1u ? pclk_hz : 2u * pclk_hz;
}

uint64_t timer_period_us(uint32_t timer_clk_hz, uint32_t psc, uint32_t arr)
{
  if (timer_clk_hz == 0u) {
    return 0u;
  }
  uint64_t ticks = (uint64_t)(psc + 1u) * (uint64_t)(arr + 1u);
  return (ticks * 1000000u + timer_clk_hz / 2u) / timer_clk_hz;
}

bool timer_config_for_period_us(uint32_t timer_clk_hz, uint32_t period_us, uint16_t *psc, uint16_t *arr)
{
  if (psc == NULL || arr == NULL || timer_clk_hz == 0u || period_us == 0u) {
    return false;
  }
  /* Total timer ticks for one period, rounded. */
  uint64_t ticks = ((uint64_t)timer_clk_hz * period_us + 500000u) / 1000000u;
  if (ticks == 0u || ticks > 65536ull * 65536ull) {
    return false;
  }
  /* Smallest divider that brings the count under 2^16. */
  uint64_t min_div = (ticks + 65535u) / 65536u;
  if (min_div == 0u) {
    min_div = 1u;
  }
  for (uint64_t div = min_div; div <= 65536u; div++) {
    if (ticks % div == 0u) {
      *psc = (uint16_t)(div - 1u);
      *arr = (uint16_t)(ticks / div - 1u);
      return true;
    }
  }
  /* No exact split: nearest count with the smallest divider. */
  uint64_t count = (ticks + min_div / 2u) / min_div;
  if (count > 65536u) {
    count = 65536u;
  }
  *psc = (uint16_t)(min_div - 1u);
  *arr = (uint16_t)(count - 1u);
  return true;
}
