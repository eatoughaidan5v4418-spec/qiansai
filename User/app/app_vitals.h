/**
 * @file      app_vitals.h
 * @brief     Lightweight vital-sign algorithms for sensor bring-up
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#ifndef APP_VITALS_H
#define APP_VITALS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t valid;
    uint16_t heart_rate_bpm;
    uint8_t spo2;
    int32_t red_ac;
    int32_t ir_ac;
} app_max30102_result_t;

typedef struct {
    uint8_t valid;
    int16_t filtered;
    uint16_t heart_rate_bpm;
} app_ad8232_result_t;

void app_vitals_init(void);
void app_vitals_update_max30102(uint32_t red, uint32_t ir,
                                app_max30102_result_t *result);
void app_vitals_update_ad8232(uint16_t raw,
                              app_ad8232_result_t *result);
void app_vitals_reset_ad8232(void);

#ifdef __cplusplus
}
#endif

#endif
