#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "adc_cal_reader.h"

static const char *TAG = "app_main";

#define POT_ADC_UNIT        ADC_UNIT_1
#define POT_ADC_CHANNEL     ADC_CHANNEL_9 // GPIO10 at ESP32-S3
#define POT_ADC_ATTEN       ADC_ATTEN_DB_12
#define MEASURE_PERIOD_MS   100u

static void print_table_header(void)
{
    printf("\nADC Configuration: Bitwidth=%u-bit (0..%u) | Atten=12dB | Vref_int=%.0fmV | U_max=%.0fmV\n",
           ADC_BIT_WIDTH_BITS, ADC_MAX_RAW_VALUE, ADC_VREF_INTERNAL_MV, ADC_FULL_SCALE_MV);
    printf("RAW    U_manual(mV)   U_cali(mV)   Error(%%)   Atten   Bits\n");
    printf("-----------------------------------------------------------\n");
}

void app_main(void)
{
    adc_cal_reader_t pot_reader;
    if (!adc_cal_reader_init(&pot_reader, POT_ADC_UNIT, POT_ADC_CHANNEL, POT_ADC_ATTEN)) {
        ESP_LOGE(TAG, "Failed to initialize ADC calibration reader");
        return;
    }

    print_table_header();

    uint32_t row_count = 0;
    while (1) {
        adc_measurement_t meas;
        if (adc_cal_reader_measure(&pot_reader, &meas)) {
            printf("%4u      %7.1f          %4d       %6.2f    12dB     %2u\n",
                   meas.raw,
                   meas.u_manual_mv,
                   meas.u_cali_mv,
                   meas.error_pct,
                   ADC_BIT_WIDTH_BITS);

            row_count++;
            // Повторюємо заголовок кожні 25 рядків для зручності читання в консолі
            if ((row_count % 25u) == 0u) {
                print_table_header();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(MEASURE_PERIOD_MS));
    }
}
