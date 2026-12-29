#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "ldr_sensor.h"
#include "sma_filter.h"

static const char *TAG = "app_main";

// Hardware settings
#define LED_GPIO_PIN        GPIO_NUM_11
#define LDR_ADC_UNIT        ADC_UNIT_1
#define LDR_ADC_CHANNEL     ADC_CHANNEL_9 // GPIO10 на ESP32-S3

// SMA and Hysteresis Settings (12-bit ADC: 0–4095)
#define SMA_WINDOW_SIZE     16u
#define THRESHOLD_DARK_ON   1400u // The LED turns on when the value falls below 1400
#define THRESHOLD_LIGHT_OFF 1800u // The LED turns off when the value exceeds 1800
#define SAMPLE_PERIOD_MS    50u

static void led_init(gpio_num_t pin)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << pin),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    gpio_set_level(pin, 0);
}

void app_main(void)
{
    led_init(LED_GPIO_PIN);

    ldr_sensor_t ldr;
    if (!ldr_sensor_init(&ldr, LDR_ADC_UNIT, LDR_ADC_CHANNEL)) {
        ESP_LOGE(TAG, "Failed to initialize LDR ADC sensor");
        return;
    }

    sma_filter_t sma;
    if (!sma_filter_init(&sma, SMA_WINDOW_SIZE)) {
        ESP_LOGE(TAG, "Failed to initialize SMA filter");
        return;
    }

    bool led_state = false;
    ESP_LOGI(TAG, "LDR SMA controller started (DARK <= %u, LIGHT >= %u)",
             THRESHOLD_DARK_ON, THRESHOLD_LIGHT_OFF);

    while (1) {
        uint16_t raw = 0;
        if (ldr_sensor_read_raw(&ldr, &raw)) {
            uint16_t filtered = sma_filter_update(&sma, raw);

            // Hysteresis logic (Schmitt trigger)
            if (!led_state && (filtered <= THRESHOLD_DARK_ON)) {
                led_state = true;
                gpio_set_level(LED_GPIO_PIN, 1);
                ESP_LOGW(TAG, "Dark detected (SMA=%u) -> LED ON", filtered);
            } else if (led_state && (filtered >= THRESHOLD_LIGHT_OFF)) {
                led_state = false;
                gpio_set_level(LED_GPIO_PIN, 0);
                ESP_LOGI(TAG, "Light detected (SMA=%u) -> LED OFF", filtered);
            }

            ESP_LOGD(TAG, "raw=%u, sma=%u, led=%d", raw, filtered, led_state);
        }

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}
