/**
 * @file      app_rc522.c
 * @brief     Application layer - card polling, registration, lookup
 * @version   1.1.0
 * @author    HH
 * @date      2026-05-31
 *
 * Card flow: WUPA/REQA -> Anticollision -> Select -> HALT
 *   WUPA wakes HALT-state cards, REQA detects fresh IDLE-state cards.
 */

#include "app/app_rc522.h"
#include "bsp_rc522_spi.h"
#include "bsp_eeprom.h"
#include <string.h>
#include <stdio.h>

static uint8_t  gs_current_uid[APP_MAX_UID_LEN];
static uint8_t  gs_current_uid_len = 0;
static uint16_t gs_current_user_id = 0;
static uint8_t  gs_initialized = 0;
static uint8_t  gs_card_present = 0;
static uint8_t  gs_card_missing_polls = 0;

#define PICC_CT                  0x88
#define PICC_SAK_CASCADE_BIT     0x04
#define CARD_REMOVAL_CONFIRM_POLLS 3

static void note_card_absent(void)
{
    if (!gs_card_present) return;
    if (gs_card_missing_polls < CARD_REMOVAL_CONFIRM_POLLS) {
        gs_card_missing_polls++;
    }
    if (gs_card_missing_polls >= CARD_REMOVAL_CONFIRM_POLLS) {
        gs_card_present = 0;
    }
}

static void note_card_seen(void)
{
    gs_card_missing_polls = 0;
}

/* ================================================================
 * Low-level card commands
 * ================================================================ */

static uint8_t set_crc(mfrc522_handle_t *h, mfrc522_bool_t enable)
{
    uint8_t res;

    res  = mfrc522_set_tx_crc_generation(h, enable);
    res |= mfrc522_set_rx_crc_generation(h, enable);
    return res;
}

static uint16_t calculate_crc_a(const uint8_t *frame, uint8_t len)
{
    uint16_t crc = 0x6363;
    uint8_t i;

    for (i = 0; i < len; i++) {
        uint8_t data = frame[i] ^ (uint8_t)(crc & 0x00FF);
        data ^= data << 4;
        crc = (crc >> 8) ^ ((uint16_t)data << 8) ^
              ((uint16_t)data << 3) ^ ((uint16_t)data >> 4);
    }

    return crc;
}

static void append_crc_a(uint8_t *frame, uint8_t len)
{
    uint16_t crc = calculate_crc_a(frame, len);

    frame[len] = (uint8_t)(crc & 0x00FF);
    frame[len + 1] = (uint8_t)(crc >> 8);
}

static uint8_t send_7bit_cmd(uint8_t cmd, uint8_t *rx, uint8_t *rx_len, uint8_t *err_out)
{
    mfrc522_handle_t *h = bsp_rc522_spi_get_handle();
    if (set_crc(h, MFRC522_BOOL_FALSE) != 0) return 1;
    (void)mfrc522_set_tx_last_bits(h, 7);
    return mfrc522_transceiver(h, MFRC522_COMMAND_TRANSCEIVE,
                               &cmd, 1, rx, rx_len, err_out, 50);
}

static uint8_t card_wupa(uint8_t *atqa)
{
    uint8_t rx[2] = {0}, rx_len = 2, err = 0;
    if (send_7bit_cmd(0x52, rx, &rx_len, &err) != 0 || err || rx_len != 2)
        return 1;
    atqa[0] = rx[0]; atqa[1] = rx[1];
    return 0;
}

static uint8_t card_request(uint8_t *atqa)
{
    uint8_t rx[2] = {0}, rx_len = 2, err = 0;
    if (send_7bit_cmd(0x26, rx, &rx_len, &err) != 0 || err || rx_len != 2)
        return 1;
    atqa[0] = rx[0]; atqa[1] = rx[1];
    return 0;
}

static uint8_t card_anticollision(uint8_t *uid, uint8_t *uid_len)
{
    mfrc522_handle_t *h = bsp_rc522_spi_get_handle();
    static const uint8_t cascade_codes[] = {0x93, 0x95, 0x97};
    uint8_t tx[9], rx[5], sak_rx[3], rx_len_out, err, sak, res;
    uint8_t level, out_pos = 0;

    for (level = 0; level < sizeof(cascade_codes); level++) {
        tx[0] = cascade_codes[level];
        tx[1] = 0x20;
        rx_len_out = sizeof(rx);
        err = 0;

        res = set_crc(h, MFRC522_BOOL_FALSE);
        if (res != 0) {
            return 1;
        }
        (void)mfrc522_set_tx_last_bits(h, 0);
        res = mfrc522_transceiver(h, MFRC522_COMMAND_TRANSCEIVE,
                                 tx, 2, rx, &rx_len_out, &err, 50);
        if (res != 0 ||
            err || rx_len_out != sizeof(rx) ||
            (uint8_t)(rx[0] ^ rx[1] ^ rx[2] ^ rx[3]) != rx[4]) {
            return 1;
        }

        tx[0] = cascade_codes[level];
        tx[1] = 0x70;
        memcpy(&tx[2], rx, sizeof(rx));
        append_crc_a(tx, 7);
        rx_len_out = sizeof(sak_rx);
        err = 0;
        res = set_crc(h, MFRC522_BOOL_FALSE);
        if (res != 0) {
            return 1;
        }
        res = mfrc522_transceiver(h, MFRC522_COMMAND_TRANSCEIVE,
                                 tx, 9, sak_rx, &rx_len_out, &err, 50);
        if (res != 0 ||
            err || rx_len_out != sizeof(sak_rx) ||
            calculate_crc_a(sak_rx, 1) !=
                ((uint16_t)sak_rx[2] << 8 | sak_rx[1])) {
            if (res == 6 && err == 0 && rx[0] != PICC_CT &&
                out_pos + 4 <= APP_MAX_UID_LEN) {
                memcpy(&uid[out_pos], rx, 4);
                out_pos += 4;
                *uid_len = out_pos;
                return 0;
            }
            return 1;
        }
        sak = sak_rx[0];

        if (rx[0] == PICC_CT) {
            if ((sak & PICC_SAK_CASCADE_BIT) == 0 ||
                out_pos + 3 > APP_MAX_UID_LEN) {
                return 1;
            }
            memcpy(&uid[out_pos], &rx[1], 3);
            out_pos += 3;
        } else {
            if ((sak & PICC_SAK_CASCADE_BIT) != 0 ||
                out_pos + 4 > APP_MAX_UID_LEN) {
                return 1;
            }
            memcpy(&uid[out_pos], rx, 4);
            out_pos += 4;
            *uid_len = out_pos;
            return 0;
        }
    }

    return 1;
}

static void card_halt(void)
{
    mfrc522_handle_t *h = bsp_rc522_spi_get_handle();
    uint8_t tx[4] = {0x50, 0x00}, rx[1] = {0}, rx_len = 1, err = 0;

    (void)mfrc522_set_tx_last_bits(h, 0);
    append_crc_a(tx, 2);
    (void)set_crc(h, MFRC522_BOOL_FALSE);
    (void)mfrc522_transceiver(h, MFRC522_COMMAND_TRANSCEIVE,
                              tx, 4, rx, &rx_len, &err, 10);
}

/* ================================================================
 * Public API
 * ================================================================ */

uint8_t app_rc522_init(void)
{
    if (bsp_rc522_spi_init() != 0) {
        printf("app: bsp init FAILED\r\n");
        return 1;
    }

    if (bsp_eeprom_init() != 0) {
        printf("app: eeprom init FAILED\r\n");
        return 1;
    }

    gs_initialized = 1;
    return 0;
}

uint8_t app_rc522_poll(void)
{
    uint8_t atqa[2], uid_buf[APP_MAX_UID_LEN], uid_len;
    uint8_t wupa_res, reqa_res;
    uint16_t user_index;

    if (!gs_initialized) return 0;

    /* WUPA first (wake HALT cards), then REQA (detect fresh IDLE cards) */
    wupa_res = card_wupa(atqa);
    reqa_res = 0;
    if (wupa_res != 0) reqa_res = card_request(atqa);
    if (wupa_res != 0 && reqa_res != 0) {
        note_card_absent();
        return 0;
    }
    note_card_seen();

    if (card_anticollision(uid_buf, &uid_len) != 0) {
        return 0;
    }

    if (gs_card_present && gs_current_uid_len == uid_len &&
        memcmp(gs_current_uid, uid_buf, uid_len) == 0) {
        return 0;
    }

    if (bsp_eeprom_find_uid_index(uid_buf, uid_len, &user_index) != 0) {
        if (app_register_card(uid_buf, uid_len) != 0) {
            card_halt();
            return 1;
        }
        gs_card_present = 1;
        card_halt();
        return 3;   /* new card registered */
    }

    /* Cache current card */
    memcpy(gs_current_uid, uid_buf, uid_len);
    gs_current_uid_len = uid_len;
    gs_current_user_id = user_index + 1;
    gs_card_present = 1;

    card_halt();
    return 2;   /* known card */
}

uint8_t app_register_card(const uint8_t *uid, uint8_t uid_len)
{
    if (uid == NULL || (uid_len != 4 && uid_len != 7 && uid_len != 10)) return 1;
    if (bsp_eeprom_add_uid(uid, uid_len) != 0) return 1;
    memcpy(gs_current_uid, uid, uid_len);
    gs_current_uid_len = uid_len;
    gs_current_user_id = bsp_eeprom_get_count();
    return 0;
}

uint8_t app_get_current_card(uint8_t *uid, uint8_t *uid_len)
{
    if (!gs_initialized || gs_current_uid_len == 0 || uid == NULL || uid_len == NULL) return 1;
    memcpy(uid, gs_current_uid, gs_current_uid_len);
    *uid_len = gs_current_uid_len;
    return 0;
}

uint8_t app_get_current_user_id(uint16_t *user_id)
{
    if (!gs_initialized || gs_current_user_id == 0 || user_id == NULL) return 1;
    *user_id = gs_current_user_id;
    return 0;
}
