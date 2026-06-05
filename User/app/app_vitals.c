/**
 * @file      app_vitals.c
 * @brief     Lightweight vital-sign algorithms for sensor bring-up
 * @version   1.0.0
 * @author    HH
 * @date      2026-06-04
 */

#include "app/app_vitals.h"
#include <string.h>

#define APP_VITALS_MAX30102_SAMPLE_MS      32
#define APP_VITALS_MAX30102_WINDOW         100
#define APP_VITALS_PPG_FIR_TAPS            32
#define APP_VITALS_MAX30102_MIN_PEAK_MS    450
#define APP_VITALS_MAX30102_MAX_PEAK_MS    1333
#define APP_VITALS_MAX30102_MIN_BPM        45
#define APP_VITALS_MAX30102_MAX_BPM        150
#define APP_VITALS_MAX30102_INTERVALS      5
#define APP_VITALS_AD8232_SAMPLE_MS        20

static const uint16_t FIRCoeffs[12] = {
    172, 321, 579, 927, 1360, 1858,
    2390, 2916, 3391, 3768, 4012, 4096
};

typedef struct {
    uint32_t red[APP_VITALS_MAX30102_WINDOW];
    uint32_t ir[APP_VITALS_MAX30102_WINDOW];
    uint16_t index;
    uint16_t count;
    uint32_t sample_count;
    int32_t red_baseline;
    int32_t ir_baseline;
    int64_t red_dc_reg;
    int64_t ir_dc_reg;
    int16_t red_fir_buf[APP_VITALS_PPG_FIR_TAPS];
    int16_t ir_fir_buf[APP_VITALS_PPG_FIR_TAPS];
    uint8_t red_fir_offset;
    uint8_t ir_fir_offset;
    int32_t ir_envelope;
    int32_t prev2;
    int32_t prev1;
    uint32_t last_peak_sample;
    uint16_t interval_history[APP_VITALS_MAX30102_INTERVALS];
    uint8_t interval_index;
    uint8_t interval_count;
    app_max30102_result_t result;
} max30102_state_t;

typedef struct {
    int32_t baseline;
    int32_t envelope;
    int16_t prev_filtered;
    uint16_t refractory_ms;
    uint32_t sample_count;
    uint32_t last_peak_sample;
    app_ad8232_result_t result;
} ad8232_state_t;

static max30102_state_t gs_max30102;
static ad8232_state_t gs_ad8232;

static uint32_t u32_abs_diff(uint32_t a, uint32_t b)
{
    return a > b ? a - b : b - a;
}

static int32_t i32_abs(int32_t value)
{
    return value < 0 ? -value : value;
}

static int16_t clamp_i16(int32_t value)
{
    if (value > 32767) return 32767;
    if (value < -32768) return -32768;
    return (int16_t)value;
}

static int32_t ppg_average_dc_estimator(int64_t *state, uint32_t sample)
{
    *state += ((((int64_t)sample << 15) - *state) >> 4);
    return (int32_t)(*state >> 15);
}

static int16_t ppg_low_pass_fir_filter(int16_t input,
                                       int16_t *buffer,
                                       uint8_t *offset)
{
    uint8_t i;
    uint8_t pos;
    int32_t z;

    buffer[*offset] = input;
    z = (int32_t)FIRCoeffs[11] * buffer[(*offset - 11U) & 0x1F];
    for (i = 0; i < 11U; i++) {
        pos = (*offset - i) & 0x1F;
        z += (int32_t)FIRCoeffs[i] *
             (buffer[pos] + buffer[(*offset - 22U + i) & 0x1F]);
    }
    *offset = (uint8_t)((*offset + 1U) & 0x1F);
    return (int16_t)(z >> 15);
}

void app_vitals_init(void)
{
    memset(&gs_max30102, 0, sizeof(gs_max30102));
    memset(&gs_ad8232, 0, sizeof(gs_ad8232));
}

void app_vitals_update_max30102(uint32_t red, uint32_t ir,
                                app_max30102_result_t *result)
{
    uint32_t red_dc = 0;
    uint32_t ir_dc = 0;
    uint32_t red_ac = 0;
    uint32_t ir_ac = 0;
    uint32_t ratio;
    int32_t ir_signal;
    int32_t ir_threshold;
    int16_t spo2;
    uint16_t i;

    gs_max30102.red_baseline =
        ppg_average_dc_estimator(&gs_max30102.red_dc_reg, red);
    gs_max30102.ir_baseline =
        ppg_average_dc_estimator(&gs_max30102.ir_dc_reg, ir);
    gs_max30102.result.red_ac =
        ppg_low_pass_fir_filter(
            clamp_i16((int32_t)red - gs_max30102.red_baseline),
            gs_max30102.red_fir_buf,
            &gs_max30102.red_fir_offset);
    gs_max30102.result.ir_ac =
        ppg_low_pass_fir_filter(
            clamp_i16((int32_t)ir - gs_max30102.ir_baseline),
            gs_max30102.ir_fir_buf,
            &gs_max30102.ir_fir_offset);

    gs_max30102.red[gs_max30102.index] = red;
    gs_max30102.ir[gs_max30102.index] = ir;
    gs_max30102.index++;
    if (gs_max30102.index >= APP_VITALS_MAX30102_WINDOW) {
        gs_max30102.index = 0;
    }
    if (gs_max30102.count < APP_VITALS_MAX30102_WINDOW) {
        gs_max30102.count++;
    }
    gs_max30102.sample_count++;

    if (gs_max30102.count >= APP_VITALS_MAX30102_WINDOW) {
        for (i = 0; i < APP_VITALS_MAX30102_WINDOW; i++) {
            red_dc += gs_max30102.red[i] / APP_VITALS_MAX30102_WINDOW;
            ir_dc += gs_max30102.ir[i] / APP_VITALS_MAX30102_WINDOW;
        }

        for (i = 0; i < APP_VITALS_MAX30102_WINDOW; i++) {
            red_ac += u32_abs_diff(gs_max30102.red[i], red_dc) /
                      APP_VITALS_MAX30102_WINDOW;
            ir_ac += u32_abs_diff(gs_max30102.ir[i], ir_dc) /
                     APP_VITALS_MAX30102_WINDOW;
        }

        if (red_dc > 0 && ir_dc > 0 && ir_ac > 0) {
            ratio = (red_ac * ir_dc * 100UL) / (ir_ac * red_dc);
            spo2 = 110 - (int16_t)((25UL * ratio) / 100UL);
            if (spo2 > 100) spo2 = 100;
            if (spo2 < 70) spo2 = 70;
            gs_max30102.result.spo2 = (uint8_t)spo2;
        }

        ir_signal = gs_max30102.result.ir_ac;
        gs_max30102.ir_envelope +=
            (i32_abs(ir_signal) - gs_max30102.ir_envelope) / 8;
        ir_threshold = gs_max30102.ir_envelope;
        if (ir_threshold < 50) ir_threshold = 50;

        if (gs_max30102.prev1 > gs_max30102.prev2 &&
            gs_max30102.prev1 > ir_signal &&
            gs_max30102.prev1 > ir_threshold) {
            uint32_t peak_sample = gs_max30102.sample_count - 1U;
            uint32_t since_last = peak_sample -
                                  gs_max30102.last_peak_sample;
            uint32_t interval_ms = since_last *
                                   APP_VITALS_MAX30102_SAMPLE_MS;

            if (gs_max30102.last_peak_sample == 0U) {
                gs_max30102.last_peak_sample = peak_sample;
            } else if (interval_ms >= APP_VITALS_MAX30102_MIN_PEAK_MS &&
                       interval_ms <= APP_VITALS_MAX30102_MAX_PEAK_MS) {
                uint32_t sum = 0;
                uint16_t bpm;

                gs_max30102.interval_history[gs_max30102.interval_index] =
                    (uint16_t)interval_ms;
                gs_max30102.interval_index++;
                if (gs_max30102.interval_index >=
                    APP_VITALS_MAX30102_INTERVALS) {
                    gs_max30102.interval_index = 0;
                }
                if (gs_max30102.interval_count <
                    APP_VITALS_MAX30102_INTERVALS) {
                    gs_max30102.interval_count++;
                }

                for (i = 0; i < gs_max30102.interval_count; i++) {
                    sum += gs_max30102.interval_history[i];
                }

                bpm = (uint16_t)(60000UL /
                    (sum / gs_max30102.interval_count));
                if (bpm >= APP_VITALS_MAX30102_MIN_BPM &&
                    bpm <= APP_VITALS_MAX30102_MAX_BPM) {
                    gs_max30102.result.heart_rate_bpm = bpm;
                    gs_max30102.result.valid = 1;
                }
                gs_max30102.last_peak_sample = peak_sample;
            } else if (interval_ms > APP_VITALS_MAX30102_MAX_PEAK_MS) {
                gs_max30102.last_peak_sample = peak_sample;
            }
        }
        gs_max30102.prev2 = gs_max30102.prev1;
        gs_max30102.prev1 = ir_signal;
    }

    if (result != 0) {
        *result = gs_max30102.result;
    }
}

void app_vitals_update_ad8232(uint16_t raw,
                              app_ad8232_result_t *result)
{
    int32_t filtered;
    int32_t abs_filtered;
    int32_t threshold;

    if (gs_ad8232.sample_count == 0) {
        gs_ad8232.baseline = raw;
    }

    gs_ad8232.sample_count++;
    gs_ad8232.baseline += ((int32_t)raw - gs_ad8232.baseline) / 16;
    filtered = (int32_t)raw - gs_ad8232.baseline;
    abs_filtered = i32_abs(filtered);
    gs_ad8232.envelope += (abs_filtered - gs_ad8232.envelope) / 8;
    threshold = gs_ad8232.envelope * 2;
    if (threshold < 50) threshold = 50;

    if (gs_ad8232.refractory_ms > APP_VITALS_AD8232_SAMPLE_MS) {
        gs_ad8232.refractory_ms -= APP_VITALS_AD8232_SAMPLE_MS;
    } else {
        gs_ad8232.refractory_ms = 0;
    }

    if (filtered > threshold &&
        gs_ad8232.prev_filtered <= threshold &&
        gs_ad8232.refractory_ms == 0) {
        uint32_t since_last = gs_ad8232.sample_count -
                              gs_ad8232.last_peak_sample;
        uint32_t interval_ms = since_last * APP_VITALS_AD8232_SAMPLE_MS;

        if (interval_ms >= 300U && interval_ms <= 2000U) {
            gs_ad8232.result.heart_rate_bpm =
                (uint16_t)(60000UL / interval_ms);
            gs_ad8232.result.valid = 1;
        }
        gs_ad8232.last_peak_sample = gs_ad8232.sample_count;
        gs_ad8232.refractory_ms = 250;
    }

    if (filtered > 32767) filtered = 32767;
    if (filtered < -32768) filtered = -32768;
    gs_ad8232.prev_filtered = (int16_t)filtered;
    gs_ad8232.result.filtered = (int16_t)filtered;

    if (result != 0) {
        *result = gs_ad8232.result;
    }
}

void app_vitals_reset_ad8232(void)
{
    memset(&gs_ad8232, 0, sizeof(gs_ad8232));
}
