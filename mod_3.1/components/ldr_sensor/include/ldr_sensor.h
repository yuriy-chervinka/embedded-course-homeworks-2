#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_adc/adc_oneshot.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    adc_oneshot_unit_handle_t adc_handle;
    adc_channel_t channel;
} ldr_sensor_t;

bool ldr_sensor_init(ldr_sensor_t *sensor, adc_unit_t unit, adc_channel_t channel);
bool ldr_sensor_read_raw(const ldr_sensor_t *sensor, uint16_t *out_raw);

#ifdef __cplusplus
}
#endif
