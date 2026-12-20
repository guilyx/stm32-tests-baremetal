/**
 * @project UART Test for STM32
 * @author Erwin Lejeune <erwin.lejeune15@gmail.com>
 * @date May, 2019
 * @copyright Copyright (C) MIT Licence.
 *
 * @brief STMicroelectronics STM32F4xx UART
 *
 * UART4 (PC10 TX / PC11 RX, 115200 8N1) receives under interrupt. Every byte
 * goes into a ring buffer; every 3 bytes the main loop answers "interrupted".
 */

#include <string.h>
#include "stm32f4xx_hal.h"
#include "ringbuf.h"

static void MX_UART4_UART_Init(void);

/* Was named huart2 while driving UART4: names that lie cause wiring bugs. */
UART_HandleTypeDef huart4;

static ringbuf_t rx_ring;
static uint8_t rx_byte;  /* HAL writes the received byte here, then calls back */

static void uart_puts(const char *s)
{
  HAL_UART_Transmit(&huart4, (uint8_t *)s, (uint16_t)strlen(s), 500);
}

void UART4_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart4);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  /* Interrupt context: store and re-arm, nothing else. The 2019 version sent
   * "interrupted\r\n" from here with a blocking HAL_UART_Transmit. */
  if (huart->Instance == UART4) {
    ringbuf_put(&rx_ring, rx_byte);
    HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  /* Overrun, framing or noise error: HAL has already cleared the flag and
   * stopped receiving. Without re-arming here, RX goes silent for good. */
  if (huart->Instance == UART4) {
    HAL_UART_Receive_IT(&huart4, &rx_byte, 1);
  }
}

int main(void)
{
  /* HAL_Init() and clock setup already ran in __initialize_hardware().
   * The NVIC line (was HAL_NVIC_EnableIRQ(52), a magic number for UART4_IRQn)
   * is enabled in HAL_UART_MspInit(). */
  ringbuf_init(&rx_ring);
  MX_UART4_UART_Init();

  uart_puts("hello world\r\n");
  HAL_UART_Receive_IT(&huart4, &rx_byte, 1);

  uint32_t received = 0;
  while (1) {
    uint8_t byte;
    while (ringbuf_get(&rx_ring, &byte)) {
      if (++received % 3u == 0u) {
        uart_puts("interrupted\r\n");
      }
    }
  }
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
  HAL_UART_Init(&huart4);  /* clock, PC10/PC11, NVIC: HAL_UART_MspInit() */
}
