/**
 * @file      bsp_eeprom.c
 * @brief     Flash-based EEPROM emulation for card UID storage
 * @version   1.1.0
 * @author    HH
 * @date      2026-05-31
 */

#include "bsp_eeprom.h"
#include "ch32v30x_flash.h"
#include <string.h>

/* EEPROM page layout:
 * [magic: 2] [count: 2] [record0: 12] ... [recordN: 12]
 * Record layout: [uid_len: 1] [uid: 10] [marker: 1]
 */
#define HEADER_SIZE      4
#define RECORD_MARKER    0xA5

static uint16_t gs_card_count = 0;
static uint8_t  gs_initialized = 0;

static uint8_t uid_len_is_valid(uint8_t uid_len)
{
    return uid_len == 4 || uid_len == 7 || uid_len == 10;
}

static uint32_t record_addr(uint16_t index)
{
    return BSP_EEPROM_PAGE_ADDR + HEADER_SIZE +
           (uint32_t)index * BSP_EEPROM_RECORD_SIZE;
}

static uint8_t record_is_valid(uint16_t index)
{
    uint32_t addr = record_addr(index);

    return uid_len_is_valid(*(uint8_t *)addr) &&
           *(uint8_t *)(addr + BSP_EEPROM_RECORD_SIZE - 1) == RECORD_MARKER;
}

static void prepare_empty_page(uint8_t *page)
{
    memset(page, 0xFF, BSP_EEPROM_PAGE_SIZE);
    page[0] = (uint8_t)(BSP_EEPROM_MAGIC & 0xFF);
    page[1] = (uint8_t)(BSP_EEPROM_MAGIC >> 8);
    page[2] = 0;
    page[3] = 0;
}

static uint8_t rewrite_page(const uint8_t *page)
{
    uint32_t page_words[BSP_EEPROM_PAGE_SIZE / sizeof(uint32_t)];

    memcpy(page_words, page, BSP_EEPROM_PAGE_SIZE);
    if (FLASH_ROM_ERASE(BSP_EEPROM_PAGE_ADDR,
                        BSP_EEPROM_PAGE_SIZE) != FLASH_COMPLETE) {
        return 1;
    }
    if (FLASH_ROM_WRITE(BSP_EEPROM_PAGE_ADDR, page_words,
                        BSP_EEPROM_PAGE_SIZE) != FLASH_COMPLETE) {
        return 1;
    }
    return memcmp((void *)BSP_EEPROM_PAGE_ADDR, page,
                  BSP_EEPROM_PAGE_SIZE) == 0 ? 0 : 1;
}

uint8_t bsp_eeprom_init(void)
{
    uint16_t magic = *(uint16_t *)BSP_EEPROM_PAGE_ADDR;
    uint16_t count = *(uint16_t *)(BSP_EEPROM_PAGE_ADDR + 2);
    uint16_t i;

    if (magic == BSP_EEPROM_MAGIC && count <= BSP_EEPROM_MAX_CARDS) {
        for (i = 0; i < count; i++) {
            if (!record_is_valid(i)) break;
        }
        if (i == count) {
            gs_card_count = count;
            gs_initialized = 1;
            return 0;
        }
    }

    {
        uint8_t page[BSP_EEPROM_PAGE_SIZE];
        prepare_empty_page(page);
        if (rewrite_page(page) != 0) return 1;
    }

    gs_card_count = 0;
    gs_initialized = 1;
    return 0;
}

uint8_t bsp_eeprom_add_uid(const uint8_t *uid, uint8_t uid_len)
{
    uint8_t page[BSP_EEPROM_PAGE_SIZE];
    uint32_t offset;

    if (!gs_initialized || uid == NULL || !uid_len_is_valid(uid_len) ||
        bsp_eeprom_find_uid(uid, uid_len) ||
        gs_card_count >= BSP_EEPROM_MAX_CARDS) {
        return 1;
    }

    memcpy(page, (void *)BSP_EEPROM_PAGE_ADDR, BSP_EEPROM_PAGE_SIZE);
    offset = HEADER_SIZE + (uint32_t)gs_card_count * BSP_EEPROM_RECORD_SIZE;
    memset(&page[offset], 0xFF, BSP_EEPROM_RECORD_SIZE);
    page[offset] = uid_len;
    memcpy(&page[offset + 1], uid, uid_len);
    page[offset + BSP_EEPROM_RECORD_SIZE - 1] = RECORD_MARKER;
    page[2] = (uint8_t)((gs_card_count + 1) & 0xFF);
    page[3] = (uint8_t)((gs_card_count + 1) >> 8);

    if (rewrite_page(page) != 0) return 1;
    gs_card_count++;
    return 0;
}

uint8_t bsp_eeprom_find_uid(const uint8_t *uid, uint8_t uid_len)
{
    uint16_t index;

    return bsp_eeprom_find_uid_index(uid, uid_len, &index) == 0;
}

uint8_t bsp_eeprom_find_uid_index(const uint8_t *uid, uint8_t uid_len,
                                  uint16_t *index)
{
    uint16_t i;

    if (!gs_initialized || uid == NULL || index == NULL ||
        !uid_len_is_valid(uid_len)) {
        return 1;
    }

    for (i = 0; i < gs_card_count; i++) {
        uint32_t addr = record_addr(i);
        if (*(uint8_t *)addr == uid_len &&
            memcmp((void *)(addr + 1), uid, uid_len) == 0) {
            *index = i;
            return 0;
        }
    }
    return 1;
}

uint16_t bsp_eeprom_get_count(void)
{
    return gs_card_count;
}

uint8_t bsp_eeprom_get_uid(uint16_t index, uint8_t *uid, uint8_t *uid_len)
{
    uint32_t addr;

    if (!gs_initialized || uid == NULL || uid_len == NULL ||
        index >= gs_card_count || !record_is_valid(index)) {
        return 1;
    }

    addr = record_addr(index);
    *uid_len = *(uint8_t *)addr;
    memcpy(uid, (void *)(addr + 1), *uid_len);
    return 0;
}

uint8_t bsp_eeprom_erase_all(void)
{
    uint8_t page[BSP_EEPROM_PAGE_SIZE];

    if (!gs_initialized) return 1;
    prepare_empty_page(page);
    if (rewrite_page(page) != 0) return 1;
    gs_card_count = 0;
    return 0;
}
