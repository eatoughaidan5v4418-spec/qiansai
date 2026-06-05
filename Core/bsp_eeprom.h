/**
 * @file      bsp_eeprom.h
 * @brief     Flash-based EEPROM emulation for card UID storage
 * @version   1.0.0
 * @author    HH
 * @date      2026-05-31
 */

#ifndef BSP_EEPROM_H
#define BSP_EEPROM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup bsp_eeprom BSP EEPROM module
 *  @brief    Flash EEPROM emulation using internal CH32V30x Flash
 *  @{
 */

/* Reserve the final 256-byte page inside the 256K Flash region. */
#define BSP_EEPROM_PAGE_ADDR    0x0803FF00
#define BSP_EEPROM_PAGE_SIZE    256
#define BSP_EEPROM_MAX_UID_LEN  10
#define BSP_EEPROM_RECORD_SIZE  12
#define BSP_EEPROM_MAX_CARDS    21

#define BSP_EEPROM_MAGIC        0xA55A

/**
 * @brief  Initialize EEPROM storage (verify magic, erase if invalid)
 * @return 0 success, 1 failed
 */
uint8_t bsp_eeprom_init(void);

/**
 * @brief  Add a new card UID to EEPROM
 * @param  uid     pointer to UID buffer
 * @param  uid_len UID length (4, 7, or 10 bytes)
 * @return 0 success, 1 failed or already exists
 */
uint8_t bsp_eeprom_add_uid(const uint8_t *uid, uint8_t uid_len);

/**
 * @brief  Check if a card UID exists in EEPROM
 * @param  uid     pointer to UID buffer
 * @param  uid_len UID length (4, 7, or 10 bytes)
 * @return 0 not found, 1 found
 */
uint8_t bsp_eeprom_find_uid(const uint8_t *uid, uint8_t uid_len);

/**
 * @brief  Find a card UID and return its zero-based storage index
 * @param  uid     pointer to UID buffer
 * @param  uid_len UID length (4, 7, or 10 bytes)
 * @param  index   pointer to output storage index
 * @return 0 found, 1 not found or invalid argument
 */
uint8_t bsp_eeprom_find_uid_index(const uint8_t *uid, uint8_t uid_len,
                                  uint16_t *index);

/**
 * @brief  Get the number of stored cards
 * @return card count
 */
uint16_t bsp_eeprom_get_count(void);

/**
 * @brief  Get a stored UID by index
 * @param  index card index (0-based)
 * @param  uid     pointer to output UID buffer
 * @param  uid_len pointer to output UID length
 * @return 0 success, 1 invalid index
 */
uint8_t bsp_eeprom_get_uid(uint16_t index, uint8_t *uid, uint8_t *uid_len);

/**
 * @brief  Erase all stored UIDs
 * @return 0 success, 1 failed
 */
uint8_t bsp_eeprom_erase_all(void);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
