/**
 * @file      bsp_rc522.h
 * @brief     bsp rc522 common header file
 * @version   1.0.0
 * @author    HH
 * @date      2026-05-28
 */

#ifndef BSP_RC522_H
#define BSP_RC522_H

#include "rc522.h"

#ifdef __cplusplus
extern "C"{
#endif

/**
 * @defgroup bsp_rc522_driver bsp_rc522 driver function
 * @brief    bsp_rc522 driver modules
 * @{
 */

/**
 * @brief  interface reset gpio init
 * @return status code
 *         - 0 success
 *         - 1 reset gpio init failed
 * @note   none
 */
uint8_t bsp_rc522_reset_gpio_init(void);

/**
 * @brief  interface reset gpio deinit
 * @return status code
 *         - 0 success
 *         - 1 reset gpio deinit failed
 * @note   none
 */
uint8_t bsp_rc522_reset_gpio_deinit(void);

/**
 * @brief     interface reset gpio write
 * @param[in] value written value
 * @return    status code
 *            - 0 success
 *            - 1 reset gpio write failed
 * @note      none
 */
uint8_t bsp_rc522_reset_gpio_write(uint8_t value);

/**
 * @brief     interface delay ms
 * @param[in] ms time
 * @note      none
 */
void bsp_rc522_delay_ms(uint32_t ms);

/**
 * @brief     interface print format data
 * @param[in] fmt format data
 * @note      none
 */
void bsp_rc522_debug_print(const char *const fmt, ...);

/**
 * @brief     interface receive callback
 * @param[in] type irq type
 * @note      none
 */
void bsp_rc522_receive_callback(uint16_t type);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif
