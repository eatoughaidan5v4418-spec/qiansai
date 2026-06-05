/**
 * @file      app_rc522.h
 * @brief     Application layer - card polling, registration, lookup
 * @version   1.0.0
 * @author    HH
 * @date      2026-05-31
 *
 * Layering:
 *   App (this)     -> pure business logic
 *   Bsp (Core/)    -> bridges board resources and Lib driver
 *   Lib (rc522.h)  -> hardware-independent MFRC522 driver
 *   HAL (Peripheral/) -> CH32V30x peripheral library
 */

#ifndef APP_RC522_H
#define APP_RC522_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup app_rc522 App RC522 module
 *  @brief    Card management business logic
 *  @{
 */

#define APP_MAX_UID_LEN     10      /**< ISO14443A UID length: 4, 7, or 10 bytes */

/**
 * @brief  Initialize the RC522 application layer
 * @return 0 success, 1 failed
 * @note   calls bsp_rc522_spi_init + bsp_eeprom_init
 */
uint8_t app_rc522_init(void);

/**
 * @brief  Poll for a card once (non-blocking)
 * @return 0 no card, 1 card detected, 2 card already registered, 3 new card registered
 * @note   call this periodically in main loop
 */
uint8_t app_rc522_poll(void);

/**
 * @brief  Register a new card (called internally by poll, or externally)
 * @param  uid     pointer to UID buffer
 * @param  uid_len UID length in bytes
 * @return 0 success, 1 failed (already exists or storage full)
 */
uint8_t app_register_card(const uint8_t *uid, uint8_t uid_len);

/**
 * @brief  Get the currently cached card UID
 * @param  uid     pointer to output UID buffer
 * @param  uid_len pointer to output UID length
 * @return 0 success, 1 no card cached
 */
uint8_t app_get_current_card(uint8_t *uid, uint8_t *uid_len);

/**
 * @brief  Get the currently cached one-based user ID
 * @param  user_id pointer to output user ID
 * @return 0 success, 1 no card cached
 */
uint8_t app_get_current_user_id(uint16_t *user_id);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
