/**
 * @project Basic Timer Test
 * @author Erwin Lejeune <erwin.lejeune15@gmail.com>
 * @date May, 2019
 * @copyright Copyright (C) MIT Licence.
 *
 * @brief STMicroelectronics STM32F4xx TIM
 *
 * TIM6 interrupts once a second; the main loop prints "hello" and "world"
 * in turn on UART4 (PC10 TX, 115200 8N1).
 */

#include <string.h>
#include "stm32f4xx_hal.h"
#include "timer_math.h"

#define TICK_PERIOD_US 1000000u  /* 1 s */

static void MX_UART4_UART_Init(void);
static void MX_TIM6_TIM_Init(void);

UART_HandleTypeDef huart4;
TIM_HandleTypeDef htim6;

/* Written by the ISR, read by main(): volatile, or the loop may never see it. */
static volatile uint32_t ticks_pending = 0;

static void uart_puts(const char *s)
{
  HAL_UART_Transmit(&huart4, (uint8_t *)s, (uint16_t)strlen(s), 500);
}

void TIM6_DAC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim6);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* Interrupt context: no UART here. The 2019 version transmitted from both
   * this callback and main(); HAL's handle lock makes one of them fail with
   * HAL_BUSY, and blocking in an ISR stalls everything below it. */
  if (htim->Instance == TIM6) {
    ticks_pending++;
  }
}

int main(void)
{
  /* HAL_Init() and the 168 MHz clock setup already ran in __initialize_hardware(). */
  MX_UART4_UART_Init();

  uart_puts("Timer 6 Testing...\r\n");

  MX_TIM6_TIM_Init();
  uart_puts("TIM6 Configured !\r\n");

  HAL_TIM_Base_Start_IT(&htim6);

  uint32_t seen = 0;
  while (1) {
    /* Was: if (counter == 500) / if (counter == 2000). The CPU passes the same
     * counter value many times (and can skip it), so prints repeated or vanished. */
    uint32_t now = ticks_pending;  /* one 32-bit read: atomic on Cortex-M */
    while (seen != now) {
      seen++;
      uart_puts((seen & 1u) ? "hello\r\n" : "world\r\n");
    }
  }
}

static void MX_TIM6_TIM_Init(void)
{
  /* The 2019 values were PSC = 16000 - 1, ARR = 2000: 2 s on a 16 MHz clock,
   * but TIM6 really runs at 84 MHz here (APB1 = 42 MHz, x2 for timers), which
   * made it 0.38 s. Compute them from the clock instead (timer_math.c, tested). */
  uint32_t apb1_div = 1u;
  switch (RCC->CFGR & RCC_CFGR_PPRE1) {
    case RCC_CFGR_PPRE1_DIV2:  apb1_div = 2u;  break;
    case RCC_CFGR_PPRE1_DIV4:  apb1_div = 4u;  break;
    case RCC_CFGR_PPRE1_DIV8:  apb1_div = 8u;  break;
    case RCC_CFGR_PPRE1_DIV16: apb1_div = 16u; break;
    default: break;
  }
  uint32_t tim_clk = timer_kernel_clock_hz(HAL_RCC_GetPCLK1Freq(), apb1_div);
  uint16_t psc = 0;
  uint16_t arr = 0;
  if (!timer_config_for_period_us(tim_clk, TICK_PERIOD_US, &psc, &arr)) {
    uart_puts("TIM6: period out of range\r\n");
    return;
  }

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = psc;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = arr;
  /* Was initialised twice and started in polling mode before Start_IT. */
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK) {  /* clock + NVIC: HAL_TIM_Base_MspInit() */
    uart_puts("TIM6 init failed\r\n");
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig);
}

static void MX_UART4_UART_Init(void)
{
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  HAL_UART_Init(&huart4);  /* clock + PC10/PC11: HAL_UART_MspInit() */
}
