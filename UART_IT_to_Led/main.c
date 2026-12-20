/**
 * @project UART Interrupts to Led
 * @author Erwin Lejeune <erwin.lejeune15@gmail.com>
 * @date May, 2019
 * @copyright Copyright (C) MIT Licence.
 *
 * @brief STMicroelectronics STM32F4xx GPIO/UART
 *
 * Press the user button (PA0) to start. Then every 3 bytes received on USART2
 * (PA3 RX, 115200 8N1, interrupt-driven) toggle the LED on PA9 and report it.
 */

#include <string.h>
#include "stm32f4xx_hal.h"
#include "ringbuf.h"

static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);

UART_HandleTypeDef huart2;

static ringbuf_t rx_ring;
static uint8_t rx_byte;

static void uart_puts(const char *s)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 500);
}

void USART2_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  /* Interrupt context: queue the byte and re-arm. The LED and the message
   * used to be handled here, with a blocking transmit inside the ISR. */
  if (huart->Instance == USART2) {
    ringbuf_put(&rx_ring, rx_byte);
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2) {
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);  /* keep listening after an overrun */
  }
}

int main(void)
{
  /* HAL_Init() and clock setup already ran in __initialize_hardware().
   * USART2_IRQn is enabled in HAL_UART_MspInit(). */
  ringbuf_init(&rx_ring);
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  uart_puts("Push the button to start simulation...\r\n");
  while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) {
  }

  /* Owned by main() only now, so it needs no volatile. */
  GPIO_PinState led = GPIO_PIN_SET;
  uart_puts("Hey, here we use the USART2 Interrupt to trigger a LED reaction !\r\n");
  HAL_UART_Receive_IT(&huart2, &rx_byte, 1);

  uint32_t received = 0;
  while (1) {
    uint8_t byte;
    while (ringbuf_get(&rx_ring, &byte)) {
      if (++received % 3u != 0u) {
        continue;
      }
      /* Same sequence as 2019: the first toggle after the press turns the LED off. */
      led = (led == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, led);
      uart_puts(led == GPIO_PIN_SET ? "LED PA9 On\r\n" : "LED PA9 Off\r\n");
    }
  }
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
  HAL_UART_Init(&huart2);  /* clock, PA2/PA3, NVIC: HAL_UART_MspInit() */
}
