#include "adc_cal_reader.h"
#include <math.h>
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

static const char *TAG = "adc_cal_reader";

static bool init_calibration(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id  = unit,
        .chan     = channel,
        .atten    = atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    esp_err_t ret = adc_cali_create_scheme_curve_fitting(&cali_cfg, out_handle);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "eFuse Curve Fitting calibration enabled");
        return true;
    }

    ESP_LOGW(TAG, "Calibration failed or eFuse not burned (err=0x%x)", ret);
    return false;
}

bool adc_cal_reader_init(adc_cal_reader_t *reader, adc_unit_t unit, adc_channel_t channel, adc_atten_t atten)
{
    if (reader == NULL) {
        return false;
    }

    reader->unit          = unit;
    reader->channel       = channel;
    reader->atten         = atten;
    reader->cali_handle   = NULL;
    reader->is_calibrated = false;

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = unit,
    };
    if (adc_oneshot_new_unit(&unit_cfg, &reader->adc_handle) != ESP_OK) {
        return false;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten    = atten,
    };
    if (adc_oneshot_config_channel(reader->adc_handle, channel, &chan_cfg) != ESP_OK) {
        return false;
    }

    reader->is_calibrated = init_calibration(unit, channel, atten, &reader->cali_handle);
    return true;
}

bool adc_cal_reader_measure(const adc_cal_reader_t *reader, adc_measurement_t *out_meas)
{
    if (reader == NULL || out_meas == NULL) {
        return false;
    }

    int raw = 0;
    if (adc_oneshot_read(reader->adc_handle, reader->channel, &raw) != ESP_OK) {
        return false;
    }

    out_meas->raw = (uint16_t)raw;
    out_meas->u_manual_mv = ((float)raw / (float)ADC_MAX_RAW_VALUE) * ADC_FULL_SCALE_MV;

    if (reader->is_calibrated) {
        int cali_mv = 0;
        if (adc_cali_raw_to_voltage(reader->cali_handle, raw, &cali_mv) == ESP_OK) {
            out_meas->u_cali_mv = cali_mv;
            if (cali_mv > 0) {
                out_meas->error_pct = (fabsf(out_meas->u_manual_mv - (float)cali_mv) / (float)cali_mv) * 100.0f;
            } else {
                out_meas->error_pct = 0.0f;
            }
            return true;
        }
    }

    out_meas->u_cali_mv = 0;
    out_meas->error_pct = 0.0f;
    return true;
}
