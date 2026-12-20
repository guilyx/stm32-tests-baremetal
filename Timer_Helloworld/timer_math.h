/**
 * @file timer_math.h
 * @brief STM32 timer prescaler / auto-reload maths. Pure C, host-tested in tests/.
 *
 *   update rate = f_timer / ((PSC + 1) * (ARR + 1))
 *
 * f_timer is the timer's *kernel* clock: on STM32F4 a timer on an APB bus whose
 * prescaler is not 1 runs at twice that bus clock (RM0090, "Clock tree").
 */
#ifndef TIMER_MATH_H
#define TIMER_MATH_H

#include <stdbool.h>
#include <stdint.h>

/** Timer kernel clock from the APB clock and the APB prescaler (1, 2, 4, 8, 16). */
uint32_t timer_kernel_clock_hz(uint32_t pclk_hz, uint32_t apb_prescaler);

/** Period in microseconds (rounded) for a given PSC and ARR. */
uint64_t timer_period_us(uint32_t timer_clk_hz, uint32_t psc, uint32_t arr);

/**
 * Pick PSC and ARR (both 16-bit) for @p period_us. Prefers an exact split with
 * the smallest prescaler (best resolution); falls back to the nearest one.
 * @return false if the period is 0 or too long for a 16-bit timer at this clock.
 */
bool timer_config_for_period_us(uint32_t timer_clk_hz, uint32_t period_us, uint16_t *psc, uint16_t *arr);

#endif /* TIMER_MATH_H */
