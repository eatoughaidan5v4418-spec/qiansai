/**
 * @file      bsp_rc522.c
 * @brief     bsp rc522 common source file - GPIO, delay, debug, callback
 * @version   1.0.0
 * @author    HH
 * @date      2026-05-28
 */

#include "bsp_rc522.h"
#include "debug.h"
#include <stdarg.h>

/* ================================================================
 * Pin mapping for RFID-RC522 -> CH32V307 (SPI1 + GPIO)
 * ----------------------------------------------------------------
 * RC522 RST  (NRSTPD)  -> PB0   (GPIO output, push-pull)
 * RC522 IRQ            -> PB1   (GPIO input, pull-up)
 * RC522 SDA (NSS/CS)   -> PA4   (GPIO output, push-pull)
 * RC522 SCK            -> PA5   (SPI1_SCK, AF push-pull)
 * RC522 MISO           -> PA6   (SPI1_MISO, input floating)
 * RC522 MOSI           -> PA7   (SPI1_MOSI, AF push-pull)
 * ================================================================ */

#define BSP_RC522_RST_PORT     GPIOB
#define BSP_RC522_RST_PIN      GPIO_Pin_0
#define BSP_RC522_IRQ_PORT     GPIOB
#define BSP_RC522_IRQ_PIN      GPIO_Pin_1

/**
 * @brief  interface reset gpio init
 * @return status code (0 success, 1 failed)
 */
uint8_t bsp_rc522_reset_gpio_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* RST pin: push-pull output, default high */
    GPIO_InitStructure.GPIO_Pin   = BSP_RC522_RST_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_RC522_RST_PORT, &GPIO_InitStructure);
    GPIO_SetBits(BSP_RC522_RST_PORT, BSP_RC522_RST_PIN);

    /* IRQ pin: input with pull-up */
    GPIO_InitStructure.GPIO_Pin   = BSP_RC522_IRQ_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BSP_RC522_IRQ_PORT, &GPIO_InitStructure);

    return 0;
}

/**
 * @brief  interface reset gpio deinit
 * @return status code (0 success, 1 failed)
 */
uint8_t bsp_rc522_reset_gpio_deinit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    GPIO_InitStructure.GPIO_Pin  = BSP_RC522_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(BSP_RC522_RST_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = BSP_RC522_IRQ_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(BSP_RC522_IRQ_PORT, &GPIO_InitStructure);

    return 0;
}

/**
 * @brief     interface reset gpio write
 * @param[in] value 0 = low (reset active), 1 = high
 * @return    status code (0 success, 1 failed)
 */
uint8_t bsp_rc522_reset_gpio_write(uint8_t value)
{
    if (value) {
        GPIO_SetBits(BSP_RC522_RST_PORT, BSP_RC522_RST_PIN);
        Delay_Ms(50);  /* give RC522 time to boot after reset release */
    } else {
        GPIO_ResetBits(BSP_RC522_RST_PORT, BSP_RC522_RST_PIN);
    }
    return 0;
}

/**
 * @brief     interface delay ms
 * @param[in] ms milliseconds
 */
void bsp_rc522_delay_ms(uint32_t ms)
{
    Delay_Ms(ms);
}

/**
 * @brief     interface debug print (formatted)
 * @param[in] fmt format string
 * @param[in] ... variable arguments
 */
void bsp_rc522_debug_print(const char *const fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

/**
 * @brief     interface receive callback (IRQ handler)
 * @param[in] type interrupt type flags
 * @note      stub for future IRQ-driven operation
 */
void bsp_rc522_receive_callback(uint16_t type)
{
    /* TODO: handle RC522 interrupt events */
    (void)type;
}
