/**
 * @project Button to Led (Polling)
 * @author Erwin Lejeune <erwin.lejeune15@gmail.com>
 * @date May, 2019
 * @copyright Copyright (C) MIT Licence.
 *
 * @brief STMicroelectronics STM32F4xx GPIO Test
 *
 * The LED on PA9 follows the user button on PA0. Each change is reported on
 * USART2 (PA2 TX, 115200 8N1). The button is polled and debounced in software
 * (debounce.c), without ever blocking the loop.
 */

#include <string.h>
#include "stm32f4xx_hal.h"
#include "debounce.h"

#define DEBOUNCE_MS 20u

static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);

UART_HandleTypeDef huart2;

static void uart_puts(const char *s)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 500);
}

int main(void)
{
  /* HAL_Init() and clock setup already ran in __initialize_hardware().
   * The 2019 version also called HAL_NVIC_EnableIRQ(6..10, 23, 38, 40) here:
   * EXTI0-4, EXTI9_5, USART2 and EXTI15_10, with no handlers and nothing
   * using them. Removed: an enabled IRQ without a handler lands in the
   * default handler's infinite loop if it ever fires. */

  MX_GPIO_Init();
  MX_USART2_UART_Init();

  uart_puts("Welcome to the blinky LED on STM32F4\r\n");
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);

  debounce_t button;
  debounce_init(&button, DEBOUNCE_MS, HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET, HAL_GetTick());

  while (1) {
    /* Was: one read every HAL_Delay(500), so presses shorter than 0.5 s were
     * missed and the LED lagged by up to half a second. */
    uint8_t raw = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET;
    switch (debounce_update(&button, raw, HAL_GetTick())) {
      case DEBOUNCE_PRESSED:
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_SET);
        uart_puts("led on\r\n");
        break;
      case DEBOUNCE_RELEASED:
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);
        uart_puts("led off\r\n");
        break;
      default:
        break;
    }
  }
}

static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  HAL_UART_Init(&huart2);  /* clock + PA2/PA3: HAL_UART_MspInit() */
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Was commented out. Peripheral clocks start gated off on STM32. */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);

  /* Button: PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* LED: PA9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
