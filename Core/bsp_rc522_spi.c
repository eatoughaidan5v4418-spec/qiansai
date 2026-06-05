/**
 * @file      bsp_rc522_spi.c
 * @brief     bsp rc522 spi source file - SPI1 hardware driver for RC522
 * @version   1.1.0
 * @author    HH
 * @date      2026-05-31
 *
 * SPI1 pin mapping:
 *   PA4 - NSS (CS)  - GPIO output, software-controlled
 *   PA5 - SCK       - SPI1 alternate function
 *   PA6 - MISO      - SPI1 alternate function (input)
 *   PA7 - MOSI      - SPI1 alternate function
 *
 * SPI config: Mode 0 (CPOL=0, CPHA=0), MSB first, 8-bit, ~375 KHz (safe)
 *
 * RC522 SPI frame format:
 *   Address byte = ((reg & 0x3F) << 1) | rw_bit
 *   rw_bit: 0 = write, 1 = read
 */

#include "bsp_rc522_spi.h"
#include "bsp_rc522.h"
#include "ch32v30x_spi.h"
#include "ch32v30x_gpio.h"
#include "ch32v30x_rcc.h"
#include "debug.h"


/* CS/NSS pin: PA4 */
#define RC522_CS_PORT   GPIOA
#define RC522_CS_PIN    GPIO_Pin_4

static mfrc522_handle_t gs_handle;      /**< rc522 handle */

/* ---------- CS pin helpers ---------- */
static void cs_low(void)
{
    GPIO_ResetBits(RC522_CS_PORT, RC522_CS_PIN);
}

static void cs_high(void)
{
    GPIO_SetBits(RC522_CS_PORT, RC522_CS_PIN);
}

/* SPI byte-level transfer: sends one byte, returns received byte */
static uint8_t spi_transfer_byte(uint8_t tx_data)
{
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI1, tx_data);
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET);
    return (uint8_t)SPI_I2S_ReceiveData(SPI1);
}

/* ================================================================
 * SPI hardware bus init / deinit (called by mfrc522 library)
 * ================================================================ */

uint8_t bsp_rc522_spi_bus_init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    SPI_InitTypeDef   SPI_InitStructure  = {0};

    /* Clock GPIOA + GPIOB + SPI1 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_SPI1, ENABLE);

    /* PB0: RST pin - push-pull output, default high (keep RC522 out of reset) */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(GPIOB, GPIO_Pin_0);

    /* PA4: CS (software NSS, push-pull output, default high) */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    cs_high();

    /* PA5: SCK, PA7: MOSI (alternate function push-pull) */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA6: MISO (input pull-up, reads 0xFF if RC522 not driving) */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* Configure SPI1: Mode 0, MSB first, ~375 KHz */
    SPI_InitStructure.SPI_Direction      = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode           = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize       = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL           = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA           = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_NSS            = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_256;
    SPI_InitStructure.SPI_FirstBit       = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial  = 7;
    SPI_Init(SPI1, &SPI_InitStructure);

    SPI_Cmd(SPI1, ENABLE);

    return 0;
}

uint8_t bsp_rc522_spi_bus_deinit(void)
{
    SPI_Cmd(SPI1, DISABLE);

    /* Return PA4/PA5/PA6/PA7 to floating input */
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    return 0;
}

/* ================================================================
 * SPI register read / write (called by mfrc522 library)
 * ================================================================ */

uint8_t bsp_rc522_spi_read(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (buf == NULL || len == 0) return 1;

    cs_low();
    (void)spi_transfer_byte(reg);           /* address already formatted by library */

    for (i = 0; i < len; i++) {
        buf[i] = spi_transfer_byte(0xFF);   /* dummy write to clock in data */
    }
    cs_high();

    return 0;
}

uint8_t bsp_rc522_spi_write(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (buf == NULL || len == 0) return 1;

    cs_low();
    (void)spi_transfer_byte(reg);           /* address already formatted by library */

    for (i = 0; i < len; i++) {
        (void)spi_transfer_byte(buf[i]);    /* send data byte */
    }
    cs_high();

    return 0;
}


/* ---------- Dummy IIC/UART stubs (unused, required by library validation) ---------- */
static uint8_t dummy_init(void) { return 1; }
static uint8_t dummy_deinit(void) { return 1; }
static uint8_t dummy_iic_read(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{ (void)addr; (void)reg; (void)buf; (void)len; return 1; }
static uint8_t dummy_iic_write(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len)
{ (void)addr; (void)reg; (void)buf; (void)len; return 1; }
static uint16_t dummy_uart_read(uint8_t *buf, uint16_t len)
{ (void)buf; (void)len; return 0; }
static uint8_t dummy_uart_write(uint8_t *buf, uint16_t len)
{ (void)buf; (void)len; return 1; }
static uint8_t dummy_uart_flush(void) { return 1; }
/* ================================================================
 * High-level BSP init / deinit
 * ================================================================ */

mfrc522_handle_t *bsp_rc522_spi_get_handle(void)
{
    return &gs_handle;
}

uint8_t bsp_rc522_spi_init(void)
{
    uint8_t res;

    /* 1. Hardware init first (SPI bus + GPIO) */
    if (bsp_rc522_spi_bus_init() != 0) return 1;

    /* 2. Link all callback functions into the driver handle */
    DRIVER_MFRC522_LINK_INIT(&gs_handle, mfrc522_handle_t);
    DRIVER_MFRC522_LINK_RESET_GPIO_INIT(&gs_handle, bsp_rc522_reset_gpio_init);
    DRIVER_MFRC522_LINK_RESET_GPIO_DEINIT(&gs_handle, bsp_rc522_reset_gpio_deinit);
    DRIVER_MFRC522_LINK_RESET_GPIO_WRITE(&gs_handle, bsp_rc522_reset_gpio_write);

    /* NOT bsp_rc522_spi_init (would recurse!) - use bus init instead */
    DRIVER_MFRC522_LINK_SPI_INIT(&gs_handle, bsp_rc522_spi_bus_init);
    DRIVER_MFRC522_LINK_SPI_DEINIT(&gs_handle, bsp_rc522_spi_bus_deinit);
    DRIVER_MFRC522_LINK_SPI_READ(&gs_handle, bsp_rc522_spi_read);
    DRIVER_MFRC522_LINK_SPI_WRITE(&gs_handle, bsp_rc522_spi_write);
    DRIVER_MFRC522_LINK_IIC_INIT(&gs_handle, dummy_init);
    DRIVER_MFRC522_LINK_IIC_DEINIT(&gs_handle, dummy_deinit);
    DRIVER_MFRC522_LINK_IIC_READ(&gs_handle, dummy_iic_read);
    DRIVER_MFRC522_LINK_IIC_WRITE(&gs_handle, dummy_iic_write);
    DRIVER_MFRC522_LINK_UART_INIT(&gs_handle, dummy_init);
    DRIVER_MFRC522_LINK_UART_DEINIT(&gs_handle, dummy_deinit);
    DRIVER_MFRC522_LINK_UART_READ(&gs_handle, dummy_uart_read);
    DRIVER_MFRC522_LINK_UART_WRITE(&gs_handle, dummy_uart_write);
    DRIVER_MFRC522_LINK_UART_FLUSH(&gs_handle, dummy_uart_flush);

    DRIVER_MFRC522_LINK_DELAY_MS(&gs_handle, bsp_rc522_delay_ms);
    DRIVER_MFRC522_LINK_DEBUG_PRINT(&gs_handle, bsp_rc522_debug_print);
    DRIVER_MFRC522_LINK_RECEIVE_CALLBACK(&gs_handle, bsp_rc522_receive_callback);

    /* 3. Set interface to SPI */
    res = mfrc522_set_interface(&gs_handle, MFRC522_INTERFACE_SPI);
    if (res != 0) { bsp_rc522_debug_print("rc522: set interface failed.\n"); return 1; }

    /* 4. Init RC522 chip (calls bus callbacks internally) */
    res = mfrc522_init(&gs_handle);
    if (res != 0) { bsp_rc522_debug_print("rc522: init failed.\n"); return 1; }

    /* 5. Configure RC522 registers (same as original sequence) */
    res  = mfrc522_set_receiver_analog(&gs_handle, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt1_pin_invert(&gs_handle, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt_pin_type(&gs_handle, MFRC522_INTERRUPT_PIN_TYPE_STANDARD_CMOS);
    res |= mfrc522_set_force_iic_high_speed(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_clear_temperature_error(&gs_handle, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_water_level(&gs_handle, 0x08);
    res |= mfrc522_stop_timer(&gs_handle);
    res |= mfrc522_set_rx_align(&gs_handle, MFRC522_RX_ALIGN_0);
    res |= mfrc522_set_value_clear_after_coll(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_tx_crc_generation(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_tx_speed(&gs_handle, MFRC522_SPEED_106_KBD);
    res |= mfrc522_set_modulation_invert(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_rx_crc_generation(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_rx_speed(&gs_handle, MFRC522_SPEED_106_KBD);
    res |= mfrc522_set_rx_no_error(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_stop_send(&gs_handle);
    res |= mfrc522_set_rx_multiple(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_tx_input(&gs_handle, MFRC522_TX_INPUT_INTERNAL_ENCODER);
    res |= mfrc522_set_mfout_input(&gs_handle, MFRC522_MFOUT_INPUT_3_STATE);
    res |= mfrc522_set_min_level(&gs_handle, 0x08);
    res |= mfrc522_set_collision_level(&gs_handle, 0x07);
    res |= mfrc522_set_channel_reception(&gs_handle, MFRC522_CHANNEL_RECEPTION_STRONGER);
    res |= mfrc522_set_fix_iq(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_timer_prescal_even(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_timer_constant_reception(&gs_handle, 0);
    res |= mfrc522_set_timer_constant_sync(&gs_handle, 0);
    res |= mfrc522_set_tx_wait(&gs_handle, 0);
    res |= mfrc522_set_parity_disable(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_serial_speed(&gs_handle, 0, 0);
    res |= mfrc522_set_modulation_width(&gs_handle, 0x26);
    res |= mfrc522_set_cwgsn(&gs_handle, 0x0F);
    res |= mfrc522_set_modgsn(&gs_handle, 0x0F);
    res |= mfrc522_set_cwgsp(&gs_handle, 0x0F);
    res |= mfrc522_set_modgsp(&gs_handle, 0x0F);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_TX, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_RX, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_IDLE, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_HI_ALERT, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_LO_ALERT, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_ERR, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt1(&gs_handle, MFRC522_INTERRUPT1_TIMER, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_interrupt2(&gs_handle, MFRC522_INTERRUPT2_MFIN_ACT, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_interrupt2(&gs_handle, MFRC522_INTERRUPT2_CRC, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_crc_msb_first(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_tx_wait_rf(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_mfin_polarity(&gs_handle, MFRC522_MFIN_POLARITY_HIGH);
    res |= mfrc522_set_crc_preset(&gs_handle, MFRC522_CRC_PRESET_6363);
    res |= mfrc522_set_force_100_ask(&gs_handle, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_contactless_uart_input(&gs_handle, MFRC522_CONTACTLESS_UART_INTERNAL_ANALOG_MODULE);
    res |= mfrc522_set_rx_wait(&gs_handle, 0);
    res |= mfrc522_set_rx_gain(&gs_handle, MFRC522_RX_GAIN_48_DB);
    res |= mfrc522_set_timer_auto(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_timer_gated_mode(&gs_handle, MFRC522_TIMER_GATED_MODE_NONE);
    res |= mfrc522_set_timer_auto_restart(&gs_handle, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_timer_prescaler(&gs_handle, 0x00);
    res |= mfrc522_set_timer_reload(&gs_handle, 0x00);
    res |= mfrc522_set_antenna_driver(&gs_handle, MFRC522_ANTENNA_DRIVER_TX1_RF, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_antenna_driver(&gs_handle, MFRC522_ANTENNA_DRIVER_TX2_RF, MFRC522_BOOL_TRUE);
    res |= mfrc522_set_mifare_crypto1_on(&gs_handle, MFRC522_BOOL_FALSE);
    if (res != 0) {
        bsp_rc522_debug_print("rc522: config sequence failed (0x%02X).\n", res);
        (void)mfrc522_deinit(&gs_handle);
        return 1;
    }

    return 0;
}

uint8_t bsp_rc522_spi_deinit(void)
{
    uint8_t res;

    /* Antenna off */
    res  = mfrc522_set_antenna_driver(&gs_handle, MFRC522_ANTENNA_DRIVER_TX1_RF, MFRC522_BOOL_FALSE);
    res |= mfrc522_set_antenna_driver(&gs_handle, MFRC522_ANTENNA_DRIVER_TX2_RF, MFRC522_BOOL_FALSE);
    if (res != 0) return 1;

    /* Deinit driver */
    if (mfrc522_deinit(&gs_handle) != 0) return 1;

    /* Hardware deinit */
    return bsp_rc522_spi_bus_deinit();
}







