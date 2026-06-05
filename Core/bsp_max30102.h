/**
 * @file      bsp_max30102.h
 * @brief     MAX30102 pulse oximeter raw sample driver
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#ifndef BSP_MAX30102_H
#define BSP_MAX30102_H

//PB10 11 I2C2

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initialize MAX30102 on the shared I2C2 bus.
 * @return 0 success, 1 failed
 */
uint8_t bsp_max30102_init(void);

/**
 * @brief  Read one raw FIFO sample.
 * @param  red pointer to raw RED sample output
 * @param  ir pointer to raw IR sample output
 * @return 0 success, 1 failed
 */
uint8_t bsp_max30102_read_sample(uint32_t *red, uint32_t *ir);

/**
 * @brief  Read the MAX30102 part ID register.
 * @param  part_id pointer to part ID output
 * @return 0 success, 1 failed
 */
uint8_t bsp_max30102_read_part_id(uint8_t *part_id);

#ifdef __cplusplus
}
#endif

#endif
