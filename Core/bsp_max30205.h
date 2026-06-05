/**
 * @file      bsp_max30205.h
 * @brief     MAX30205 body temperature sensor driver
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

//PB6 7 I2C1
#ifndef BSP_MAX30205_H
#define BSP_MAX30205_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initialize MAX30205 on I2C1.
 * @return 0 success, 1 failed
 */
uint8_t bsp_max30205_init(void);

/**
 * @brief  Read temperature in centi-Celsius.
 * @param  temp_centi_c pointer to signed centi-Celsius output
 * @return 0 success, 1 failed
 */
uint8_t bsp_max30205_read_temperature_centi_c(int32_t *temp_centi_c);

#ifdef __cplusplus
}
#endif

#endif
