/**
 * @file      bsp_i2c1.c
 * @brief     I2C1 bus helper for MAX30205 temperature sensor
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 *
 * I2C1 pin mapping:
 *   PB6 - I2C1_SCL, alternate-function open-drain
 *   PB7 - I2C1_SDA, alternate-function open-drain
 */

#include "bsp_i2c1.h"
#include "ch32v30x_gpio.h"
#include "ch32v30x_i2c.h"
#include "ch32v30x_rcc.h"

#define BSP_I2C1_TIMEOUT    60000U

static uint8_t wait_event(uint32_t event)
{
    uint32_t timeout = BSP_I2C1_TIMEOUT;

    while (!I2C_CheckEvent(I2C1, event)) {
        if (timeout-- == 0) {
            I2C_GenerateSTOP(I2C1, ENABLE);
            return 1;
        }
    }
    return 0;
}

static uint8_t wait_flag(uint32_t flag, FlagStatus status)
{
    uint32_t timeout = BSP_I2C1_TIMEOUT;

    while (I2C_GetFlagStatus(I2C1, flag) != status) {
        if (timeout-- == 0) {
            I2C_GenerateSTOP(I2C1, ENABLE);
            return 1;
        }
    }
    return 0;
}

uint8_t bsp_i2c1_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    I2C_InitTypeDef i2c = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    gpio.GPIO_Mode = GPIO_Mode_AF_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);

    I2C_DeInit(I2C1);
    i2c.I2C_ClockSpeed = 100000;
    i2c.I2C_Mode = I2C_Mode_I2C;
    i2c.I2C_DutyCycle = I2C_DutyCycle_2;
    i2c.I2C_OwnAddress1 = 0x00;
    i2c.I2C_Ack = I2C_Ack_Enable;
    i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &i2c);

    I2C_Cmd(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return 0;
}

uint8_t bsp_i2c1_write_reg(uint8_t dev_addr_7bit, uint8_t reg,
                           const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint8_t dev_addr = (uint8_t)(dev_addr_7bit << 1);

    if (data == 0 || len == 0) return 1;
    if (wait_flag(I2C_FLAG_BUSY, RESET) != 0) return 1;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (wait_event(I2C_EVENT_MASTER_MODE_SELECT) != 0) return 1;
    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Transmitter);
    if (wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != 0) return 1;

    I2C_SendData(I2C1, reg);
    if (wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != 0) return 1;

    for (i = 0; i < len; i++) {
        I2C_SendData(I2C1, data[i]);
        if (wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != 0) return 1;
    }

    I2C_GenerateSTOP(I2C1, ENABLE);
    return 0;
}

uint8_t bsp_i2c1_read_reg(uint8_t dev_addr_7bit, uint8_t reg,
                          uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint8_t dev_addr = (uint8_t)(dev_addr_7bit << 1);

    if (data == 0 || len == 0) return 1;
    if (wait_flag(I2C_FLAG_BUSY, RESET) != 0) return 1;

    I2C_AcknowledgeConfig(I2C1, ENABLE);
    I2C_GenerateSTART(I2C1, ENABLE);
    if (wait_event(I2C_EVENT_MASTER_MODE_SELECT) != 0) return 1;
    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Transmitter);
    if (wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != 0) return 1;

    I2C_SendData(I2C1, reg);
    if (wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != 0) return 1;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (wait_event(I2C_EVENT_MASTER_MODE_SELECT) != 0) return 1;
    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Receiver);
    if (wait_event(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) != 0) return 1;

    for (i = 0; i < len; i++) {
        if (i == (uint16_t)(len - 1)) {
            I2C_AcknowledgeConfig(I2C1, DISABLE);
            I2C_GenerateSTOP(I2C1, ENABLE);
        }
        if (wait_flag(I2C_FLAG_RXNE, SET) != 0) return 1;
        data[i] = I2C_ReceiveData(I2C1);
    }

    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return 0;
}
