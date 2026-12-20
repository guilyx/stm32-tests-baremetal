/**
 * @file si7021.h
 * @brief Si7021 humidity / temperature sensor over I2C (STM32 HAL).
 *
 * This header was missing from the 2019 commit (si7021.c includes it); it is
 * rebuilt from what si7021.c and main.c use. The driver itself is based on
 * Konstantin Belyalov's MIT-licensed si7021 code (see si7021.c).
 */
#ifndef SI7021_H
#define SI7021_H

#include <stdint.h>

#include "stm32f4xx_hal.h"

/* Si7021 7-bit I2C address is 0x40. STM32 HAL wants it shifted left by one
 * (it sets the R/W bit itself), so the value passed to HAL is 0x80. */
#define SI7021_I2C_ADDR               (0x40u << 1)

/* Returned instead of a reading when the I2C transfer fails. Out of range of
 * every valid result (RH 0..100, temperature -4685..12887 centi-degrees). */
#define SI7021_MEASURE_FAILED         0xFFFF

/* User register 1 (datasheet table "User Register 1"). */
#define SI7021_RESOLUTION_RH12_TEMP14 0x00u
#define SI7021_RESOLUTION_RH8_TEMP12  0x01u
#define SI7021_RESOLUTION_RH10_TEMP13 0x80u
#define SI7021_RESOLUTION_RH11_TEMP11 0x81u
#define SI7021_HEATER_OFF             0x00u
#define SI7021_HEATER_ON              0x04u

uint64_t si7021_read_id(I2C_HandleTypeDef *hi2c);
uint32_t si7021_set_config(I2C_HandleTypeDef *hi2c, uint8_t heater, uint8_t resolution);
uint32_t si7021_set_heater_power(I2C_HandleTypeDef *hi2c, uint8_t power);

/** Relative humidity in % (0..100), or SI7021_MEASURE_FAILED. */
uint32_t si7021_measure_humidity(I2C_HandleTypeDef *hi2c);

/** Temperature in hundredths of °C (may be negative), or SI7021_MEASURE_FAILED. */
int32_t si7021_measure_temperature(I2C_HandleTypeDef *hi2c);
int32_t si7021_read_previous_temperature(I2C_HandleTypeDef *hi2c);

#endif /* SI7021_H */
