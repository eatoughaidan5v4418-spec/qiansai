/**
 * @file      bsp_rc522_spi.h
 * @brief     bsp rc522 spi header file
 * @version   1.1.0
 * @author    HH
 * @date      2026-05-31
 */

#ifndef BSP_RC522_SPI_H
#define BSP_RC522_SPI_H

#include "rc522.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup bsp_rc522_spi BSP RC522 SPI module
 *  @{
 */

/**
 * @brief  get the rc522 handle
 * @return pointer to rc522 handle
 */
mfrc522_handle_t *bsp_rc522_spi_get_handle(void);

/**
 * @brief     SPI hardware bus init (GPIO + SPI1 peripheral)
 * @return    0 success, 1 failed
 * @note      called as callback by mfrc522 library
 */
uint8_t bsp_rc522_spi_bus_init(void);

/**
 * @brief     SPI hardware bus deinit
 * @return    0 success, 1 failed
 * @note      called as callback by mfrc522 library
 */
uint8_t bsp_rc522_spi_bus_deinit(void);

/**
 * @brief     high-level BSP init: link callbacks + hardware init + rc522 chip init
 * @return    0 success, 1 failed
 */
uint8_t bsp_rc522_spi_init(void);

/**
 * @brief     high-level BSP deinit: rc522 deinit + hardware deinit
 * @return    0 success, 1 failed
 */
uint8_t bsp_rc522_spi_deinit(void);

/**
 * @brief      SPI bus read (RC522 register via SPI)
 * @param[in]  reg register address (6-bit)
 * @param[out] buf pointer to data buffer
 * @param[in]  len data length in bytes
 * @return     0 success, 1 failed
 */
uint8_t bsp_rc522_spi_read(uint8_t reg, uint8_t *buf, uint16_t len);

/**
 * @brief     SPI bus write (RC522 register via SPI)
 * @param[in] reg register address (6-bit)
 * @param[in] buf pointer to data buffer
 * @param[in] len data length in bytes
 * @return    0 success, 1 failed
 */
uint8_t bsp_rc522_spi_write(uint8_t reg, uint8_t *buf, uint16_t len);

/** @} */

#ifdef __cplusplus
}
#endif

#endif
