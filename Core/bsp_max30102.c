/**
 * @file      bsp_max30102.c
 * @brief     MAX30102 pulse oximeter raw sample driver
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#include "bsp_max30102.h"
#include "bsp_i2c2.h"
#include "debug.h"

#define MAX30102_I2C_ADDR              0x57
#define MAX30102_PART_ID_EXPECTED      0x15

#define MAX30102_REG_INTR_STATUS_1     0x00
#define MAX30102_REG_FIFO_WR_PTR       0x04
#define MAX30102_REG_OVF_COUNTER       0x05
#define MAX30102_REG_FIFO_RD_PTR       0x06
#define MAX30102_REG_FIFO_DATA         0x07
#define MAX30102_REG_FIFO_CONFIG       0x08
#define MAX30102_REG_MODE_CONFIG       0x09
#define MAX30102_REG_SPO2_CONFIG       0x0A
#define MAX30102_REG_LED1_PA           0x0C
#define MAX30102_REG_LED2_PA           0x0D
#define MAX30102_REG_PART_ID           0xFF

static uint8_t write_reg(uint8_t reg, uint8_t value)
{
    return bsp_i2c2_write_reg(MAX30102_I2C_ADDR, reg, &value, 1);
}

static uint8_t read_reg(uint8_t reg, uint8_t *value)
{
    return bsp_i2c2_read_reg(MAX30102_I2C_ADDR, reg, value, 1);
}

uint8_t bsp_max30102_read_part_id(uint8_t *part_id)
{
    if (part_id == 0) return 1;
    return read_reg(MAX30102_REG_PART_ID, part_id);
}

uint8_t bsp_max30102_init(void)
{
    uint8_t part_id;

    if (bsp_i2c2_init() != 0) return 1;
    if (bsp_max30102_read_part_id(&part_id) != 0) return 1;
    if (part_id != MAX30102_PART_ID_EXPECTED) return 1;

    if (write_reg(MAX30102_REG_MODE_CONFIG, 0x40) != 0) return 1;
    Delay_Ms(10);

    if (write_reg(MAX30102_REG_INTR_STATUS_1, 0x00) != 0) return 1;
    if (write_reg(MAX30102_REG_FIFO_WR_PTR, 0x00) != 0) return 1;
    if (write_reg(MAX30102_REG_OVF_COUNTER, 0x00) != 0) return 1;
    if (write_reg(MAX30102_REG_FIFO_RD_PTR, 0x00) != 0) return 1;

    /* Average 4 samples, FIFO rollover enabled, almost-full at 17 samples. */
    if (write_reg(MAX30102_REG_FIFO_CONFIG, 0x5F) != 0) return 1;

    /* SPO2 mode: RED + IR. */
    if (write_reg(MAX30102_REG_MODE_CONFIG, 0x03) != 0) return 1;

    /* 100 sps, 411 us pulse width, 18-bit ADC range. */
    if (write_reg(MAX30102_REG_SPO2_CONFIG, 0x27) != 0) return 1;

    /* Conservative LED currents for first bring-up. */
    if (write_reg(MAX30102_REG_LED1_PA, 0x24) != 0) return 1;
    if (write_reg(MAX30102_REG_LED2_PA, 0x24) != 0) return 1;

    return 0;
}

uint8_t bsp_max30102_read_sample(uint32_t *red, uint32_t *ir)
{
    uint8_t fifo[6];

    if (red == 0 || ir == 0) return 1;
    if (bsp_i2c2_read_reg(MAX30102_I2C_ADDR,
                          MAX30102_REG_FIFO_DATA,
                          fifo,
                          sizeof(fifo)) != 0) {
        return 1;
    }

    *red = (((uint32_t)fifo[0] << 16) |
            ((uint32_t)fifo[1] << 8) |
            fifo[2]) & 0x3FFFF;
    *ir = (((uint32_t)fifo[3] << 16) |
           ((uint32_t)fifo[4] << 8) |
           fifo[5]) & 0x3FFFF;

    return 0;
}
