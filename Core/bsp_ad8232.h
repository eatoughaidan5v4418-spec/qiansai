/**
 * @file      bsp_ad8232.h
 * @brief     AD8232 ECG analog input helper
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */
// OUT -> PA0 ADC1_IN0, LO+ -> PC0, LO- -> PC1

#ifndef BSP_AD8232_H
#define BSP_AD8232_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initialize PA0 / ADC1_IN0 for AD8232 output.
 * @return 0 success, 1 failed
 */
uint8_t bsp_ad8232_init(void);

/**
 * @brief  Read one raw 12-bit ADC sample from AD8232 output.
 * @param  value pointer to raw ADC output
 * @return 0 success, 1 failed
 */
uint8_t bsp_ad8232_read_raw(uint16_t *value);

/**
 * @brief  Check AD8232 lead-off pins.
 * @return 1 if LO+ or LO- reports electrode lead-off, 0 otherwise
 */
uint8_t bsp_ad8232_is_lead_off(void);

#ifdef __cplusplus
}
#endif

#endif
