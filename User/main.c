/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH / HH
* Version            : V1.1.0
* Date               : 2026/05/31
* Description        : RC522 RFID card reader main program.
*
* Architecture layers:
*   App    (User/app/)    - business logic (card registration, lookup)
*   Bsp    (Core/)        - board-level bridges (GPIO, SPI, EEPROM)
*   Lib    (rc522.h)      - hardware-independent MFRC522 driver
*   HAL    (Peripheral/)  - CH32V30x peripheral library
*******************************************************************************/

#include "debug.h"
#include "app/app_rc522.h"
#include "app/app_vitals.h"
#include "bsp_ad8232.h"
#include "bsp_max30102.h"
#include "bsp_max30205.h"

#define MAIN_SAMPLE_PERIOD_MS     20
#define MAIN_RC522_PERIOD_MS      200
#define MAIN_PRINT_PERIOD_MS      1000

#define ENABLE_MAX30102           1
#define ENABLE_MAX30205           1
#define ENABLE_AD8232             1
#define ENABLE_VOFA_OUTPUT        0
#define ENABLE_TEXT_SUMMARY       1

/*********************************************************************
 * @fn      main
 *
 * @brief   Initialize system, RC522, and poll for cards.
 *
 * @return  none
 */
int main(void)
{
    uint8_t res;
    uint8_t ad8232_ready = 0;
    uint8_t max30102_ready = 0;
    uint8_t max30205_ready = 0;
    uint16_t rc522_elapsed_ms = MAIN_RC522_PERIOD_MS;
    uint16_t print_elapsed_ms = MAIN_PRINT_PERIOD_MS;
    app_max30102_result_t max30102_result = {0};
    app_ad8232_result_t ad8232_result = {0};
    uint8_t ad8232_lead_off = 1;
    int32_t temp = 0;
    uint8_t temp_valid = 0;
    int32_t latest_temp_for_plot = 0;

    /* System init */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);
    app_vitals_init();

    printf("=== RC522 RFID Reader ===\r\n");

    /* App layer init -> BSP init -> RC522 init + EEPROM init */
    res = app_rc522_init();
    if (res != 0) {
        printf("RC522 init FAILED (code %d)\r\n", res);
        while (1) { }
    }
    printf("RC522 init OK\r\n");

    if (ENABLE_MAX30102 && bsp_max30102_init() == 0) {
        max30102_ready = 1;
        printf("MAX30102 init OK\r\n");
    } else if (ENABLE_MAX30102) {
        printf("MAX30102 init FAILED\r\n");
    }

    if (ENABLE_MAX30205 && bsp_max30205_init() == 0) {
        max30205_ready = 1;
        printf("MAX30205 init OK\r\n");
    } else if (ENABLE_MAX30205) {
        printf("MAX30205 init FAILED\r\n");
    }

    if (ENABLE_AD8232 && bsp_ad8232_init() == 0) {
        ad8232_ready = 1;
        printf("AD8232 init OK\r\n");
    } else if (ENABLE_AD8232) {
        printf("AD8232 init FAILED\r\n");
    }

    while (1)
    {
        if (rc522_elapsed_ms >= MAIN_RC522_PERIOD_MS) {
            rc522_elapsed_ms = 0;

            /* Poll for cards (non-blocking, ~50ms timeout internally) */
            res = app_rc522_poll();

            switch (res) {
            case 0:
                /* No card in field - do nothing */
                break;

            case 1:
                printf("Card detected, registration failed\r\n");
                break;

            case 2: {
                /* Card already registered */
                uint8_t uid[APP_MAX_UID_LEN];
                uint8_t uid_len;
                uint16_t user_id;
                if (app_get_current_card(uid, &uid_len) == 0 &&
                    app_get_current_user_id(&user_id) == 0) {
                    printf("User%u Card: ", user_id);
                    for (uint8_t i = 0; i < uid_len; i++) {
                        printf("%02X", uid[i]);
                    }
                    printf(" [known]\r\n");
                }
                break;
            }

            case 3: {
                /* New card registered */
                uint8_t uid[APP_MAX_UID_LEN];
                uint8_t uid_len;
                uint16_t user_id;
                if (app_get_current_card(uid, &uid_len) == 0 &&
                    app_get_current_user_id(&user_id) == 0) {
                    printf("User%u Card: ", user_id);
                    for (uint8_t i = 0; i < uid_len; i++) {
                        printf("%02X", uid[i]);
                    }
                    printf(" [NEW - registered]\r\n");
                }
                break;
            }

            default:
                break;
            }
        }

        if (max30102_ready) {
            uint32_t red;
            uint32_t ir;

            if (bsp_max30102_read_sample(&red, &ir) == 0) {
                app_vitals_update_max30102(red, ir, &max30102_result);
                if (ENABLE_VOFA_OUTPUT) {
                    printf("%ld,%ld,%ld,%u\r\n",
                           (long)max30102_result.red_ac,
                           (long)max30102_result.ir_ac,
                           (long)latest_temp_for_plot,
                           max30102_result.valid ?
                               max30102_result.heart_rate_bpm : 0);
                }
            }
        }

        if (max30205_ready && print_elapsed_ms >= MAIN_PRINT_PERIOD_MS) {
            if (bsp_max30205_read_temperature_centi_c(&temp) == 0) {
                temp_valid = 1;
                latest_temp_for_plot = temp;
            }
        }

        if (!ENABLE_VOFA_OUTPUT && ad8232_ready) {
            uint16_t ecg_raw;

            ad8232_lead_off = bsp_ad8232_is_lead_off();
            if (ad8232_lead_off) {
                app_vitals_reset_ad8232();
                ad8232_result.valid = 0;
            } else if (bsp_ad8232_read_raw(&ecg_raw) == 0) {
                app_vitals_update_ad8232(ecg_raw, &ad8232_result);
            }
        }

        if (ENABLE_TEXT_SUMMARY && print_elapsed_ms >= MAIN_PRINT_PERIOD_MS) {
            print_elapsed_ms = 0;

            if (max30102_ready && max30102_result.valid) {
                printf("MAX30102 HR=%u SPO2=%u\r\n",
                       max30102_result.heart_rate_bpm,
                       max30102_result.spo2);
            } else if (max30102_ready) {
                printf("MAX30102 measuring...\r\n");
            }

            if (temp_valid) {
                int32_t whole = temp / 100;
                int32_t frac = temp % 100;

                if (frac < 0) frac = -frac;
                printf("MAX30205 TEMP=%ld.%02ldC\r\n",
                       (long)whole,
                       (long)frac);
            }

            if (ad8232_ready && ad8232_lead_off) {
                printf("AD8232 lead off\r\n");
            } else if (ad8232_ready && ad8232_result.valid) {
                printf("AD8232 ECG=%d HR=%u\r\n",
                       ad8232_result.filtered,
                       ad8232_result.heart_rate_bpm);
            } else if (ad8232_ready) {
                printf("AD8232 ECG=%d HR=--\r\n",
                       ad8232_result.filtered);
            }
        }

        Delay_Ms(20);
        rc522_elapsed_ms += MAIN_SAMPLE_PERIOD_MS;
        print_elapsed_ms += MAIN_SAMPLE_PERIOD_MS;
    }
}
