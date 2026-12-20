#include "check.h"
#include "debounce.h"

int main(void)
{
  debounce_t d;
  debounce_init(&d, 20u, 0u, 1000u);

  /* Contact bounce: 1,0,1,0 every 2 ms. Nothing accepted yet. */
  CHECK_EQ_LL(debounce_update(&d, 1u, 1002u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 0u, 1004u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 1u, 1006u), DEBOUNCE_NONE);
  /* Stable high from 1006: still waiting at 1025 (19 ms)... */
  CHECK_EQ_LL(debounce_update(&d, 1u, 1025u), DEBOUNCE_NONE);
  /* ...pressed at 1026 (20 ms), exactly once. */
  CHECK_EQ_LL(debounce_update(&d, 1u, 1026u), DEBOUNCE_PRESSED);
  CHECK_EQ_LL(debounce_update(&d, 1u, 1100u), DEBOUNCE_NONE);
  CHECK_EQ_LL(d.stable, 1);

  /* A 5 ms glitch low while held does not release. */
  CHECK_EQ_LL(debounce_update(&d, 0u, 1200u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 1u, 1205u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 1u, 1300u), DEBOUNCE_NONE);
  CHECK_EQ_LL(d.stable, 1);

  /* Real release. */
  CHECK_EQ_LL(debounce_update(&d, 0u, 1400u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 0u, 1420u), DEBOUNCE_RELEASED);

  /* HAL_GetTick() wraps after ~49.7 days: the window must still work across it. */
  debounce_init(&d, 20u, 0u, 0xFFFFFFF0u);
  CHECK_EQ_LL(debounce_update(&d, 1u, 0xFFFFFFF8u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 1u, 0x00000005u), DEBOUNCE_NONE);  /* 13 ms */
  CHECK_EQ_LL(debounce_update(&d, 1u, 0x0000000Cu), DEBOUNCE_PRESSED); /* 20 ms */

  /* Any non-zero raw level counts as pressed (GPIO_PIN_SET == 1, but be lenient). */
  debounce_init(&d, 0u, 0u, 0u);
  CHECK_EQ_LL(debounce_update(&d, 7u, 1u), DEBOUNCE_NONE);
  CHECK_EQ_LL(debounce_update(&d, 7u, 1u), DEBOUNCE_PRESSED);

  return CHECK_DONE("debounce");
}
