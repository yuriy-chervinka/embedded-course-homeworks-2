#include "button_fsm.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "button_fsm";
static QueueHandle_t s_crash_queue = NULL;

// --- Hardware Interrupt (Crash Sensor on GPIO7) ---

static void IRAM_ATTR crash_isr_handler(void *arg)
{
    uint32_t dummy = 1;
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(s_crash_queue, &dummy, &woken);
    if (woken) {
        portYIELD_FROM_ISR();
    }
}

static void crash_task(void *arg)
{
    void (*callback)(void) = (void (*)(void))arg;
    uint32_t dummy = 0;

    while (1) {
        if (xQueueReceive(s_crash_queue, &dummy, portMAX_DELAY)) {
            ESP_LOGW(TAG, "CRASH! Hardware interrupt triggered on GPIO%d", CRASH_SENSOR_PIN);
            if (callback != NULL) {
                callback();
            }
        }
    }
}

void crash_sensor_init(void (*on_crash_isr_deferred)(void))
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << CRASH_SENSOR_PIN),
        .mode         = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .intr_type    = GPIO_INTR_POSEDGE, // Trigger on LOW -> HIGH transition
    };
    gpio_config(&cfg);

    s_crash_queue = xQueueCreate(4, sizeof(uint32_t));
    gpio_install_isr_service(0);
    gpio_isr_handler_add(CRASH_SENSOR_PIN, crash_isr_handler, NULL);

    xTaskCreate(crash_task, "crash_task", 3072, (void *)on_crash_isr_deferred, 10, NULL);
}

// --- FSM Debounce Logic (Polled Buttons) ---

static inline bool raw_pressed(gpio_num_t pin)
{
    return gpio_get_level(pin) == 1; // Internal pull-down: HIGH = pressed
}

void button_fsm_init(button_fsm_t *btn, gpio_num_t pin)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << pin),
        .mode         = GPIO_MODE_INPUT,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);

    btn->pin            = pin;
    btn->state          = BTN_STATE_IDLE;
    btn->state_enter_ms = 0;
    btn->long_fired     = false;
}

button_event_t button_fsm_tick(button_fsm_t *btn, uint32_t now_ms)
{
    bool pressed = raw_pressed(btn->pin);
    button_event_t event = BTN_EVENT_NONE;

    switch (btn->state) {
        case BTN_STATE_IDLE:
            if (pressed) {
                btn->state          = BTN_STATE_PRESSED;
                btn->state_enter_ms = now_ms;
            }
            break;

        case BTN_STATE_PRESSED:
            if (!pressed) {
                // Bounce dropped before 50 ms -> return to IDLE
                btn->state = BTN_STATE_IDLE;
            } else if ((now_ms - btn->state_enter_ms) >= BTN_DEBOUNCE_MS) {
                // Stable press confirmed -> transition to HELD
                btn->state          = BTN_STATE_HELD;
                btn->state_enter_ms = now_ms;
                btn->long_fired     = false;
            }
            break;

        case BTN_STATE_HELD: {
            uint32_t held_ms = now_ms - btn->state_enter_ms;

            if (!pressed) {
                // Released: emit SHORT_PRESS only if LONG_PRESS was not already fired
                if (!btn->long_fired) {
                    event = BTN_EVENT_SHORT_PRESS;
                }
                btn->state          = BTN_STATE_RELEASE;
                btn->state_enter_ms = now_ms;
            } else if (!btn->long_fired && (held_ms >= BTN_LONG_PRESS_MS)) {
                // Held >= 2000 ms: emit LONG_PRESS immediately once
                event           = BTN_EVENT_LONG_PRESS;
                btn->long_fired = true;
            }
            break;
        }

        case BTN_STATE_RELEASE:
            if (pressed) {
                // Release bounce -> return to HELD
                btn->state = BTN_STATE_HELD;
            } else if ((now_ms - btn->state_enter_ms) >= BTN_DEBOUNCE_MS) {
                // Stable release confirmed -> return to IDLE
                btn->state = BTN_STATE_IDLE;
            }
            break;
    }

    return event;
}

// --- 10 ms Periodic Timer ---

static void fsm_timer_cb(void *arg)
{
    uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000ULL);
    app_fsm_tick_all(now_ms);
}

void button_fsm_start_timer(void)
{
    const esp_timer_create_args_t args = {
        .callback = &fsm_timer_cb,
        .name     = "fsm_tick",
    };
    esp_timer_handle_t timer = NULL;
    esp_timer_create(&args, &timer);
    esp_timer_start_periodic(timer, BTN_FSM_TICK_MS * 1000ULL);
}
