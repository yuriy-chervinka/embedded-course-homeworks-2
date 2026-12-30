#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADC_BIT_WIDTH_BITS      12u
#define ADC_MAX_RAW_VALUE       ((1u << ADC_BIT_WIDTH_BITS) - 1u) // 4095
#define ADC_VREF_INTERNAL_MV    1100.0f
#define ADC_FULL_SCALE_MV       3100.0f // Maximum measurable voltage at 12 dB

typedef struct {
    adc_oneshot_unit_handle_t adc_handle;
    adc_cali_handle_t cali_handle;
    adc_unit_t unit;
    adc_channel_t channel;
    adc_atten_t atten;
    bool is_calibrated;
} adc_cal_reader_t;

typedef struct {
    uint16_t raw;
    float u_manual_mv;
    int u_cali_mv;
    float error_pct;
} adc_measurement_t;

bool adc_cal_reader_init(adc_cal_reader_t *reader, adc_unit_t unit, adc_channel_t channel, adc_atten_t atten);
bool adc_cal_reader_measure(const adc_cal_reader_t *reader, adc_measurement_t *out_meas);

#ifdef __cplusplus
}
#endif
