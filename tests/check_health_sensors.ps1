$ErrorActionPreference = 'Stop'

function Assert-Contains {
    param(
        [string]$Path,
        [string]$Pattern,
        [string]$Message
    )

    if (!(Test-Path $Path)) {
        throw "$Message ($Path missing)"
    }

    $content = Get-Content -Raw -Path $Path
    if ($content -notmatch $Pattern) {
        throw "$Message ($Path)"
    }
}

Assert-Contains 'Core\bsp_i2c2.h' 'bsp_i2c2_init' `
    'I2C2 BSP must expose initialization'
Assert-Contains 'Core\bsp_i2c2.c' 'GPIO_Pin_10\s*\|\s*GPIO_Pin_11' `
    'I2C2 must use PB10/PB11 default pins'
Assert-Contains 'Core\bsp_i2c2.c' 'RCC_APB1Periph_I2C2' `
    'I2C2 peripheral clock must be enabled'
Assert-Contains 'Core\bsp_i2c2.c' 'I2C_ClockSpeed\s*=\s*100000' `
    'I2C2 bus must start at 100 kHz for shared sensor bus reliability'
Assert-Contains 'Core\bsp_i2c2.h' 'bsp_i2c2_read_reg' `
    'I2C2 BSP must expose register read helper'
Assert-Contains 'Core\bsp_i2c2.h' 'bsp_i2c2_write_reg' `
    'I2C2 BSP must expose register write helper'

Assert-Contains 'Core\bsp_i2c1.h' 'bsp_i2c1_init' `
    'I2C1 BSP must expose initialization for MAX30205'
Assert-Contains 'Core\bsp_i2c1.c' 'GPIO_Pin_6\s*\|\s*GPIO_Pin_7' `
    'I2C1 must use PB6/PB7 default pins'
Assert-Contains 'Core\bsp_i2c1.c' 'RCC_APB1Periph_I2C1' `
    'I2C1 peripheral clock must be enabled'
Assert-Contains 'Core\bsp_i2c1.h' 'bsp_i2c1_read_reg' `
    'I2C1 BSP must expose register read helper'
Assert-Contains 'Core\bsp_i2c1.h' 'bsp_i2c1_write_reg' `
    'I2C1 BSP must expose register write helper'

Assert-Contains 'Core\bsp_max30102.h' 'bsp_max30102_init' `
    'MAX30102 BSP must expose initialization'
Assert-Contains 'Core\bsp_max30102.c' 'MAX30102_I2C_ADDR\s+0x57' `
    'MAX30102 driver must use 7-bit address 0x57'
Assert-Contains 'Core\bsp_max30102.c' 'MAX30102_PART_ID_EXPECTED\s+0x15' `
    'MAX30102 driver must validate part ID 0x15'
Assert-Contains 'Core\bsp_max30102.c' 'MAX30102_REG_FIFO_DATA\s+0x07' `
    'MAX30102 driver must read FIFO data register'
Assert-Contains 'Core\bsp_max30102.h' 'bsp_max30102_read_sample' `
    'MAX30102 BSP must expose raw RED/IR sample read'
Assert-Contains 'Core\bsp_max30102.c' '0x3FFFF' `
    'MAX30102 raw samples must be masked to 18 bits'

Assert-Contains 'Core\bsp_max30205.h' 'bsp_max30205_init' `
    'MAX30205 BSP must expose initialization'
Assert-Contains 'Core\bsp_max30205.c' 'MAX30205_I2C_ADDR\s+0x48' `
    'MAX30205 driver must use default 7-bit address 0x48'
Assert-Contains 'Core\bsp_max30205.c' 'MAX30205_REG_TEMP\s+0x00' `
    'MAX30205 driver must read temperature register'
Assert-Contains 'Core\bsp_max30205.h' 'bsp_max30205_read_temperature_centi_c' `
    'MAX30205 BSP must expose centi-Celsius temperature read'
Assert-Contains 'Core\bsp_max30205.c' 'raw \* 100L / 256L' `
    'MAX30205 conversion must use 1/256 C LSB'

Assert-Contains 'Core\bsp_ad8232.h' 'bsp_ad8232_init' `
    'AD8232 BSP must expose initialization'
Assert-Contains 'Core\bsp_ad8232.c' 'GPIO_Pin_0' `
    'AD8232 analog input must use PA0'
Assert-Contains 'Core\bsp_ad8232.c' 'ADC_Channel_0' `
    'AD8232 analog input must use ADC channel 0'
Assert-Contains 'Core\bsp_ad8232.c' 'RCC_APB2Periph_ADC1' `
    'AD8232 BSP must enable ADC1 clock'
Assert-Contains 'Core\bsp_ad8232.c' 'ADC_ResetCalibration\(ADC1\)' `
    'AD8232 BSP must calibrate ADC1'
Assert-Contains 'Core\bsp_ad8232.h' 'bsp_ad8232_read_raw' `
    'AD8232 BSP must expose raw ADC read'
Assert-Contains 'Core\bsp_ad8232.c' 'ADC_GetConversionValue\(ADC1\)' `
    'AD8232 BSP must return ADC1 conversion value'
Assert-Contains 'Core\bsp_ad8232.h' 'bsp_ad8232_is_lead_off' `
    'AD8232 BSP must expose lead-off detection'
Assert-Contains 'Core\bsp_ad8232.c' 'GPIO_Pin_0\s*\|\s*GPIO_Pin_1' `
    'AD8232 lead-off inputs must use PC0/PC1'
Assert-Contains 'Core\bsp_ad8232.c' 'RCC_APB2Periph_GPIOC' `
    'AD8232 BSP must enable GPIOC for lead-off inputs'
Assert-Contains 'Core\bsp_ad8232.c' 'GPIO_Mode_IPU' `
    'AD8232 lead-off inputs must be configured as pulled-up digital inputs'
Assert-Contains 'Core\bsp_ad8232.c' 'GPIO_ReadInputDataBit\(GPIOC,\s*GPIO_Pin_0\)' `
    'AD8232 BSP must read LO+ from PC0'
Assert-Contains 'Core\bsp_ad8232.c' 'GPIO_ReadInputDataBit\(GPIOC,\s*GPIO_Pin_1\)' `
    'AD8232 BSP must read LO- from PC1'

Assert-Contains 'User\app\app_vitals.h' 'app_vitals_init' `
    'Vitals app must expose initialization'
Assert-Contains 'User\app\app_vitals.h' 'app_vitals_update_max30102' `
    'Vitals app must accept MAX30102 RED/IR samples'
Assert-Contains 'User\app\app_vitals.h' 'red_ac' `
    'MAX30102 result must expose RED AC waveform'
Assert-Contains 'User\app\app_vitals.h' 'ir_ac' `
    'MAX30102 result must expose IR AC waveform'
Assert-Contains 'User\app\app_vitals.c' 'APP_VITALS_MAX30102_SAMPLE_MS\s+32' `
    'MAX30102 algorithm must match the observed VOFA output rate of about 31Hz'
Assert-Contains 'User\app\app_vitals.c' 'red_baseline' `
    'MAX30102 algorithm must maintain a RED baseline for AC waveform output'
Assert-Contains 'User\app\app_vitals.c' 'ir_baseline' `
    'MAX30102 algorithm must maintain an IR baseline for AC waveform output'
Assert-Contains 'User\app\app_vitals.c' 'ppg_average_dc_estimator' `
    'MAX30102 filter must use a DC average estimator'
Assert-Contains 'User\app\app_vitals.c' 'ppg_low_pass_fir_filter' `
    'MAX30102 filter must use a low-pass FIR stage'
Assert-Contains 'User\app\app_vitals.c' 'FIRCoeffs' `
    'MAX30102 filter must keep FIR coefficients explicit for review'
Assert-Contains 'User\app\app_vitals.c' 'spo2 = 110 -' `
    'MAX30102 algorithm must estimate SpO2 from RED/IR ratio'
Assert-Contains 'User\app\app_vitals.c' 'heart_rate_bpm' `
    'MAX30102 algorithm must estimate heart rate'
Assert-Contains 'User\app\app_vitals.c' 'APP_VITALS_MAX30102_MIN_PEAK_MS\s+450' `
    'MAX30102 heart-rate detector must reject peaks closer than 450ms'
Assert-Contains 'User\app\app_vitals.c' 'APP_VITALS_MAX30102_MIN_BPM\s+45' `
    'MAX30102 heart-rate detector must clamp minimum plausible BPM'
Assert-Contains 'User\app\app_vitals.c' 'APP_VITALS_MAX30102_MAX_BPM\s+150' `
    'MAX30102 heart-rate detector must clamp maximum plausible BPM'
Assert-Contains 'User\app\app_vitals.c' 'interval_history' `
    'MAX30102 heart-rate detector must average multiple beat intervals'
Assert-Contains 'User\app\app_vitals.c' 'ir_envelope' `
    'MAX30102 heart-rate detector must use dynamic IR thresholding'
Assert-Contains 'User\app\app_vitals.h' 'app_vitals_update_ad8232' `
    'Vitals app must accept AD8232 ADC samples'
Assert-Contains 'User\app\app_vitals.c' 'APP_VITALS_AD8232_SAMPLE_MS\s+20' `
    'AD8232 algorithm must document the 20ms sample period'
Assert-Contains 'User\app\app_vitals.c' 'refractory_ms' `
    'AD8232 algorithm must use an R-peak refractory period'
Assert-Contains 'User\app\app_vitals.c' 'baseline' `
    'AD8232 algorithm must maintain a baseline filter'
Assert-Contains 'User\app\app_vitals.c' 'filtered' `
    'AD8232 algorithm must expose filtered ECG value'

Assert-Contains 'User\main.c' 'bsp_max30102_init' `
    'main must initialize MAX30102'
Assert-Contains 'User\main.c' 'MAX30102 HR=%u SPO2=%u' `
    'main must print computed MAX30102 heart rate and SpO2'
Assert-Contains 'User\main.c' '#define\s+ENABLE_VOFA_OUTPUT\s+0' `
    'main must provide switchable VOFA waveform output'
Assert-Contains 'User\main.c' '%ld,%ld,%ld,%u' `
    'main must print AC waveform and heart-rate rows for VOFA plotting'
Assert-Contains 'User\main.c' 'bsp_max30205_init' `
    'main must initialize MAX30205'
Assert-Contains 'User\main.c' 'MAX30205 TEMP=%ld.%02ldC' `
    'main must print MAX30205 temperature'
Assert-Contains 'User\main.c' 'latest_temp_for_plot' `
    'main must include MAX30205 temperature trend as a numeric VOFA channel'
Assert-Contains 'User\main.c' 'bsp_ad8232_init' `
    'main must initialize AD8232'
Assert-Contains 'User\main.c' '#define\s+ENABLE_AD8232\s+1' `
    'AD8232 must be enabled after the module is connected'
Assert-Contains 'User\main.c' 'AD8232 ECG=%d HR=%u' `
    'main must print filtered AD8232 ECG and detected heart rate'
Assert-Contains 'User\main.c' 'bsp_ad8232_is_lead_off' `
    'main must check AD8232 lead-off status before reporting heart rate'
Assert-Contains 'User\main.c' 'AD8232 lead off' `
    'main must print AD8232 lead-off status when electrodes are not attached'
Assert-Contains 'User\main.c' 'Delay_Ms\(20\)' `
    'main loop must sample vitals every 20ms'
Assert-Contains 'User\main.c' 'app_vitals_update_max30102' `
    'main must feed MAX30102 samples into vitals algorithm'
Assert-Contains 'User\main.c' 'app_vitals_update_ad8232' `
    'main must feed AD8232 samples into vitals algorithm'
Assert-Contains 'obj\Core\subdir.mk' 'bsp_i2c2\.c' `
    'generated make fragment must include bsp_i2c2.c'
Assert-Contains 'obj\Core\subdir.mk' 'bsp_max30102\.c' `
    'generated make fragment must include bsp_max30102.c'
Assert-Contains 'obj\Core\subdir.mk' 'bsp_i2c1\.c' `
    'generated make fragment must include bsp_i2c1.c'
Assert-Contains 'obj\Core\subdir.mk' 'bsp_max30205\.c' `
    'generated make fragment must include bsp_max30205.c'
Assert-Contains 'obj\Core\subdir.mk' 'bsp_ad8232\.c' `
    'generated make fragment must include bsp_ad8232.c'
Assert-Contains 'obj\User\app\subdir.mk' 'app_vitals\.c' `
    'generated make fragment must include app_vitals.c'

Write-Output 'Health sensor static checks passed.'
