$ErrorActionPreference = 'Stop'

function Assert-Contains {
    param(
        [string]$Path,
        [string]$Pattern,
        [string]$Message
    )

    $content = Get-Content -Raw -Path $Path
    if ($content -notmatch $Pattern) {
        throw "$Message ($Path)"
    }
}

function Assert-NotContains {
    param(
        [string]$Path,
        [string]$Pattern,
        [string]$Message
    )

    $content = Get-Content -Raw -Path $Path
    if ($content -match $Pattern) {
        throw "$Message ($Path)"
    }
}

Assert-Contains 'User\rc522.c' 'mfrc522_irq_handler\(handle\)' `
    'transceiver must poll the RC522 IRQ registers while waiting'
Assert-NotContains 'User\rc522.c' 'debug_print\("mfrc522: read timeout\.\\n"\)' `
    'normal card polling timeout must not flood the serial output'
Assert-Contains 'User\app\app_rc522.c' '0x93,\s*0x95,\s*0x97' `
    'application must support all three ISO14443A cascade levels'
Assert-Contains 'User\app\app_rc522.c' 'uint8_t\s+tx\[9\]' `
    'cascade helper needs a nine-byte SELECT frame buffer including CRC_A'
Assert-Contains 'User\app\app_rc522.c' 'tx,\s*2,\s*rx,\s*&rx_len_out' `
    'anticollision command must send only SEL and NVB bytes'
Assert-Contains 'User\app\app_rc522.c' 'append_crc_a' `
    'SELECT and HALT frames must append CRC_A explicitly for compatible RC522 chips'
Assert-Contains 'User\app\app_rc522.c' 'tx,\s*9,\s*sak_rx,\s*&rx_len_out' `
    'SELECT command must transmit seven payload bytes plus CRC_A'
Assert-Contains 'User\app\app_rc522.c' 'sak_rx\[3\]' `
    'SELECT response buffer must include SAK and CRC_A'
Assert-NotContains 'User\app\app_rc522.c' 'app: select frame=' `
    'release output must not expose SELECT frame diagnostics'
Assert-NotContains 'User\app\app_rc522.c' 'legacy UID accepted without final SELECT' `
    'release output must silently handle compatible legacy UID cards'
Assert-NotContains 'Core\bsp_rc522_spi.c' 'rc522: regs command=' `
    'release output must not expose RC522 register snapshots'
Assert-NotContains 'User\app\app_rc522.c' 'app: poll stage=' `
    'release output must not expose polling diagnostics'
Assert-NotContains 'User\rc522.c' 'mfrc522: version id =' `
    'release output must not expose RC522 version diagnostics'
Assert-NotContains 'User\rc522.c' 'mfrc522: find error\.' `
    'normal legacy-card compatibility path must not print driver errors'
Assert-Contains 'User\app\app_rc522.c' 'MFRC522_BOOL_FALSE' `
    'application must disable CRC for short frames and anticollision'
Assert-Contains 'Core\bsp_eeprom.h' '#define\s+BSP_EEPROM_RECORD_SIZE\s+12' `
    'EEPROM records must store UID length plus up to 10 UID bytes'
Assert-Contains 'Core\bsp_eeprom.c' 'rewrite_page' `
    'EEPROM updates must erase and rewrite the complete Flash page'
Assert-Contains 'Core\bsp_eeprom.h' '0x0803FF00' `
    'EEPROM storage must use the reserved final 256-byte page inside 256K Flash'
Assert-Contains 'Core\bsp_eeprom.c' 'FLASH_ROM_ERASE\(BSP_EEPROM_PAGE_ADDR,\s*BSP_EEPROM_PAGE_SIZE\)' `
    'EEPROM erase must use the CH32 256-byte ROM erase interface'
Assert-Contains 'Core\bsp_eeprom.c' 'FLASH_ROM_WRITE\(BSP_EEPROM_PAGE_ADDR,\s*page_words,\s*BSP_EEPROM_PAGE_SIZE\)' `
    'EEPROM programming must use the CH32 256-byte ROM write interface'
Assert-Contains 'Core\bsp_eeprom.c' 'memcmp\(\(void \*\)BSP_EEPROM_PAGE_ADDR,\s*page,\s*BSP_EEPROM_PAGE_SIZE\)' `
    'EEPROM rewrite must verify Flash contents after programming'
Assert-Contains 'User\app\app_rc522.c' 'gs_card_present' `
    'application must suppress repeated reports while the same card remains in the field'
Assert-Contains 'User\app\app_rc522.c' 'CARD_REMOVAL_CONFIRM_POLLS\s+3' `
    'application must debounce card removal across several missed polls'
Assert-Contains 'User\app\app_rc522.c' 'gs_card_missing_polls\+\+' `
    'application must count consecutive missed card polls before unlocking'
Assert-Contains 'Core\bsp_eeprom.h' 'bsp_eeprom_find_uid_index' `
    'EEPROM BSP must expose UID record index lookup for stable user mapping'
Assert-Contains 'User\app\app_rc522.c' 'gs_current_user_id' `
    'application must cache the current one-based user ID'
Assert-Contains 'User\app\app_rc522.h' 'app_get_current_user_id' `
    'application must expose the current user ID for sensor-data association'
Assert-Contains 'User\main.c' 'User%u Card:' `
    'serial output must include the mapped user ID'
Assert-Contains 'Ld\Link.ld' 'LENGTH\s*=\s*0x3FF00' `
    'linker must reserve the EEPROM page at 0x0003FF00'

Write-Output 'RC522 static regression checks passed.'
