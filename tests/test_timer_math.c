#include "check.h"
#include "timer_math.h"

int main(void)
{
  /* STM32F4 Discovery clock tree from _initialize_hardware.c:
   * HSE 8 MHz -> PLL 168 MHz SYSCLK, APB1 = /4 = 42 MHz -> TIM6 kernel clock 84 MHz. */
  const uint32_t tim6_clk = timer_kernel_clock_hz(42000000u, 4u);
  CHECK_EQ_LL(tim6_clk, 84000000);
  CHECK_EQ_LL(timer_kernel_clock_hz(84000000u, 2u), 168000000); /* APB2 timers */
  CHECK_EQ_LL(timer_kernel_clock_hz(16000000u, 1u), 16000000);  /* prescaler 1: no doubling */

  /* The 2019 values PSC = 16000 - 1, ARR = 2000 assumed a 16 MHz clock (HSI, no PLL): */
  CHECK_EQ_LL(timer_period_us(16000000u, 15999u, 2000u), 2001000);  /* ~2 s as intended */
  CHECK_EQ_LL(timer_period_us(tim6_clk, 15999u, 2000u), 381143);    /* ~0.38 s on the real clock */

  /* Worked example in docs/LEARNING.md: 1 s at 84 MHz */
  uint16_t psc = 0, arr = 0;
  CHECK(timer_config_for_period_us(tim6_clk, 1000000u, &psc, &arr));
  CHECK_EQ_LL(psc, 1343);
  CHECK_EQ_LL(arr, 62499);
  CHECK_EQ_LL(timer_period_us(tim6_clk, psc, arr), 1000000);

  /* 1 ms tick: smallest prescaler wins (PSC = 1, ARR = 41999) */
  CHECK(timer_config_for_period_us(tim6_clk, 1000u, &psc, &arr));
  CHECK_EQ_LL(psc, 1);
  CHECK_EQ_LL(arr, 41999);

  /* Longest period a 16-bit PSC/ARR pair can do at 84 MHz is 2^32 / 84 MHz ~= 51.1 s */
  CHECK(timer_config_for_period_us(tim6_clk, 51000000u, &psc, &arr));
  CHECK(!timer_config_for_period_us(tim6_clk, 52000000u, &psc, &arr));
  CHECK(!timer_config_for_period_us(tim6_clk, 0u, &psc, &arr));

  /* No exact split: still within one tick of the target */
  CHECK(timer_config_for_period_us(1000003u, 1000000u, &psc, &arr));
  CHECK(timer_period_us(1000003u, psc, arr) >= 999990 && timer_period_us(1000003u, psc, arr) <= 1000010);

  return CHECK_DONE("timer_math");
}
