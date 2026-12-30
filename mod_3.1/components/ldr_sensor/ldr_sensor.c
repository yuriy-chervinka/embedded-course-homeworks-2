#include "ldr_sensor.h"

bool ldr_sensor_init(ldr_sensor_t *sensor, adc_unit_t unit, adc_channel_t channel)
{
    if (sensor == NULL) {
        return false;
    }

    sensor->channel = channel;

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = unit,
    };
    if (adc_oneshot_new_unit(&unit_cfg, &sensor->adc_handle) != ESP_OK) {
        return false;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT, // 12 біт (0..4095)
        .atten    = ADC_ATTEN_DB_12,      // Діапазон вимірювання до ~3.3V
    };
    if (adc_oneshot_config_channel(sensor->adc_handle, channel, &chan_cfg) != ESP_OK) {
        return false;
    }

    return true;
}

bool ldr_sensor_read_raw(const ldr_sensor_t *sensor, uint16_t *out_raw)
{
    if (sensor == NULL || out_raw == NULL) {
        return false;
    }

    int raw = 0;
    if (adc_oneshot_read(sensor->adc_handle, sensor->channel, &raw) != ESP_OK) {
        return false;
    }

    *out_raw = (uint16_t)raw;
    return true;
}
