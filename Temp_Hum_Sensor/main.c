/**
 * @project Temperature & Humidity Sensor for STM32
 * @author Erwin Lejeune <erwin.lejeune15@gmail.com>
 * @date May, 2019
 * @copyright Copyright (C) MIT Licence.
 *
 * @brief STMicroelectronics STM32F4xx I2C
 *
 * Press the user button (PA0): read the Si7021 over I2C1 (PB6 SCL, PB7 SDA),
 * print both values on USART2 (PA2 TX, 115200 8N1). The LED on PA9 is on
 * while the last reading is above 30 °C or 80 % RH.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32f4xx_hal.h"
#include "si7021.h"
#include "si7021_conv.h"

#define TEMP_LIMIT_CENTI  3000  /* 30.00 °C */
#define HUM_LIMIT_PERCENT 80u

UART_HandleTypeDef huart2;
I2C_HandleTypeDef hi2c1;

static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);

/* strlen, not sizeof: sizeof("abc") is 4 and would put a NUL byte on the wire. */
static void uart_puts(const char *s)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 500);
}

int main(void)
{
  /* HAL_Init() and the 168 MHz clock setup already ran in
   * __initialize_hardware() (_initialize_hardware.c), before main(). */

  /* The GPIO interrupt controller should be used in that code for the button;
   * it wasn't implemented on the virtual prototype this was written for, so
   * the button is polled. */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();

  uart_puts("Welcome to Hiventive's first weather station !\r\n");
  uart_puts("If either the temperature or the humidity are too high, the led will turn on.\r\n");

  int32_t temp_centi = 0;
  uint32_t humidity = 0;
  uint8_t warned_temp = 0;
  uint8_t warned_hum = 0;

  while (1) {
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) {
      humidity = si7021_measure_humidity(&hi2c1);
      temp_centi = si7021_measure_temperature(&hi2c1);

      char line[64];
      char value[16];
      if (temp_centi == SI7021_MEASURE_FAILED || humidity == SI7021_MEASURE_FAILED) {
        uart_puts("Sensor did not answer on I2C1.\r\n");
        temp_centi = 0;
        humidity = 0;
      } else {
        si7021_format_centi(value, sizeof value, temp_centi);
        snprintf(line, sizeof line, "New temperature measure... done.   : %s C\r\n", value);
        uart_puts(line);
        snprintf(line, sizeof line, "New humidity measure... done.      : %lu %%\r\n", (unsigned long)humidity);
        uart_puts(line);
      }

      /* Wait for release, then let the contacts settle. */
      while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) {
      }
      HAL_Delay(20);
    }

    uint8_t too_hot = temp_centi > TEMP_LIMIT_CENTI;
    uint8_t too_humid = humidity > HUM_LIMIT_PERCENT;

    if (too_hot && !warned_temp) {
      uart_puts("Temperature too high !!! ( > 30 )\r\n");
    }
    if (too_humid && !warned_hum) {
      uart_puts("Humidity too high !!! ( > 80 )\r\n");
    }
    warned_temp = too_hot;
    warned_hum = too_humid;

    /* Was: LED on, HAL_Delay(10000), LED off, which froze the button for 10 s. */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, (too_hot || too_humid) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  }
}

static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;  /* we are the master: our own address is unused */
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
    uart_puts("I2C1 init failed\r\n");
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
  HAL_UART_Init(&huart2);
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* Every peripheral on STM32 starts with its clock gated off: without this,
   * writes to GPIOA are silently ignored on real hardware. */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);

  /* BUTTON | PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* LED | PA9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* I2C1 and USART2 pins are set up in their MSP init (stm32f4xx_hal_msp.c). */
}
