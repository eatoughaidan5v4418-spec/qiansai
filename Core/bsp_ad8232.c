/**
 * @file      bsp_ad8232.c
 * @brief     AD8232 ECG analog input helper
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 *
 * AD8232 pin mapping:
 *   OUT -> PA0 / ADC1_IN0
 *   LO+ -> PC0
 *   LO- -> PC1
 */

#include "bsp_ad8232.h"
#include "ch32v30x_adc.h"
#include "ch32v30x_gpio.h"
#include "ch32v30x_rcc.h"

#define BSP_AD8232_ADC_TIMEOUT    60000U

uint8_t bsp_ad8232_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    ADC_InitTypeDef adc = {0};
    uint32_t timeout;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    gpio.GPIO_Pin = GPIO_Pin_0;
    gpio.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOC, &gpio);

    ADC_DeInit(ADC1);
    adc.ADC_Mode = ADC_Mode_Independent;
    adc.ADC_ScanConvMode = DISABLE;
    adc.ADC_ContinuousConvMode = DISABLE;
    adc.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    adc.ADC_DataAlign = ADC_DataAlign_Right;
    adc.ADC_NbrOfChannel = 1;
    adc.ADC_OutputBuffer = ADC_OutputBuffer_Disable;
    adc.ADC_Pga = ADC_Pga_1;
    ADC_Init(ADC1, &adc);

    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_239Cycles5);
    ADC_Cmd(ADC1, ENABLE);

    ADC_ResetCalibration(ADC1);
    timeout = BSP_AD8232_ADC_TIMEOUT;
    while (ADC_GetResetCalibrationStatus(ADC1) != RESET) {
        if (timeout-- == 0) return 1;
    }

    ADC_StartCalibration(ADC1);
    timeout = BSP_AD8232_ADC_TIMEOUT;
    while (ADC_GetCalibrationStatus(ADC1) != RESET) {
        if (timeout-- == 0) return 1;
    }

    return 0;
}

uint8_t bsp_ad8232_read_raw(uint16_t *value)
{
    uint32_t timeout = BSP_AD8232_ADC_TIMEOUT;

    if (value == 0) return 1;

    ADC_ClearFlag(ADC1, ADC_FLAG_EOC);
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET) {
        if (timeout-- == 0) return 1;
    }

    *value = ADC_GetConversionValue(ADC1);
    return 0;
}

uint8_t bsp_ad8232_is_lead_off(void)
{
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_0) != Bit_RESET) {
        return 1;
    }
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_1) != Bit_RESET) {
        return 1;
    }
    return 0;
}
