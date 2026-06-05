/**
 * @file      bsp_max30205.c
 * @brief     MAX30205 body temperature sensor driver
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#include "bsp_max30205.h"
#include "bsp_i2c1.h"

#define MAX30205_I2C_ADDR       0x48
#define MAX30205_REG_TEMP       0x00
#define MAX30205_REG_CONFIG     0x01

uint8_t bsp_max30205_init(void)
{
    uint8_t config = 0x00;

    if (bsp_i2c1_init() != 0) return 1;
    if (bsp_i2c1_write_reg(MAX30205_I2C_ADDR,
                           MAX30205_REG_CONFIG,
                           &config,
                           1) != 0) {
        return 1;
    }

    return 0;
}

uint8_t bsp_max30205_read_temperature_centi_c(int32_t *temp_centi_c)
{
    uint8_t data[2];
    int16_t raw;

    if (temp_centi_c == 0) return 1;
    if (bsp_i2c1_read_reg(MAX30205_I2C_ADDR,
                          MAX30205_REG_TEMP,
                          data,
                          sizeof(data)) != 0) {
        return 1;
    }

    raw = (int16_t)(((uint16_t)data[0] << 8) | data[1]);
    *temp_centi_c = (int32_t)raw * 100L / 256L;
    return 0;
}
