/**
 * @file      bsp_i2c1.h
 * @brief     I2C1 bus helper for MAX30205 temperature sensor
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#ifndef BSP_I2C1_H
#define BSP_I2C1_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initialize I2C1 on PB6/PB7 at 100 kHz.
 * @return 0 success, 1 failed
 */
uint8_t bsp_i2c1_init(void);

/**
 * @brief  Write bytes to an 8-bit register on a 7-bit I2C device address.
 * @param  dev_addr_7bit 7-bit I2C device address
 * @param  reg register address
 * @param  data pointer to bytes to write
 * @param  len number of bytes to write
 * @return 0 success, 1 failed
 */
uint8_t bsp_i2c1_write_reg(uint8_t dev_addr_7bit, uint8_t reg,
                           const uint8_t *data, uint16_t len);

/**
 * @brief  Read bytes from an 8-bit register on a 7-bit I2C device address.
 * @param  dev_addr_7bit 7-bit I2C device address
 * @param  reg register address
 * @param  data pointer to output buffer
 * @param  len number of bytes to read
 * @return 0 success, 1 failed
 */
uint8_t bsp_i2c1_read_reg(uint8_t dev_addr_7bit, uint8_t reg,
                          uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif
