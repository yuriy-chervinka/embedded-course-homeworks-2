#include "button_fsm.h"
#include "load_driver.h"
#include "pot_sensor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "app_main";

// Polled FSM buttons
#define BTN_LOCK_PIN   GPIO_NUM_4
#define BTN_TURN_L_PIN GPIO_NUM_5
#define BTN_HAZARD_PIN GPIO_NUM_6

#define N_FSM_BUTTONS 3
enum {
    IDX_LOCK = 0,
    IDX_TURN_L,
    IDX_HAZARD,
};

static button_fsm_t s_buttons[N_FSM_BUTTONS];

// Body Control Module state flags
static volatile bool s_locked     = false;
static volatile bool s_valet_mode = false;
static volatile bool s_turn_l_on  = false;
static volatile bool s_hazard_on  = false;

static void handle_lock_button(button_event_t ev)
{
    if (ev == BTN_EVENT_SHORT_PRESS) {
        s_locked = !s_locked;
        load_relay_set(s_locked);
        load_buzzer_chirp(s_locked ? 80 : 40);
        ESP_LOGI(TAG, "Door lock: %s", s_locked ? "LOCKED" : "UNLOCKED");
    } else if (ev == BTN_EVENT_LONG_PRESS) {
        s_valet_mode = !s_valet_mode;
        load_buzzer_chirp(300);
        ESP_LOGW(TAG, "VALET mode: %s", s_valet_mode ? "ENABLED" : "DISABLED");
    }
}

static void handle_turn_button(button_event_t ev)
{
    if (ev == BTN_EVENT_SHORT_PRESS) {
        s_turn_l_on = !s_turn_l_on;
        ESP_LOGI(TAG, "Left turn signal: %s", s_turn_l_on ? "ON" : "OFF");
    } else if (ev == BTN_EVENT_LONG_PRESS) {
        ESP_LOGI(TAG, "Left turn signal: lane-change mode (3 blinks)");
    }
}

static void handle_hazard_button(button_event_t ev)
{
    if (ev == BTN_EVENT_SHORT_PRESS) {
        s_hazard_on = !s_hazard_on;
        ESP_LOGW(TAG, "HAZARD lights: %s", s_hazard_on ? "ON" : "OFF");
    } else if (ev == BTN_EVENT_LONG_PRESS) {
        ESP_LOGI(TAG, "Diagnostics: testing relay & buzzer...");
        load_relay_set(true);
        load_buzzer_set(true);
        vTaskDelay(pdMS_TO_TICKS(200));
        load_relay_set(false);
        load_buzzer_set(false);
    }
}

// Executed every 10 ms from esp_timer context
void app_fsm_tick_all(uint32_t now_ms)
{
    button_event_t ev;

    ev = button_fsm_tick(&s_buttons[IDX_LOCK], now_ms);
    if (ev != BTN_EVENT_NONE) {
        handle_lock_button(ev);
    }

    ev = button_fsm_tick(&s_buttons[IDX_TURN_L], now_ms);
    if (ev != BTN_EVENT_NONE) {
        handle_turn_button(ev);
    }

    ev = button_fsm_tick(&s_buttons[IDX_HAZARD], now_ms);
    if (ev != BTN_EVENT_NONE) {
        handle_hazard_button(ev);
    }
}

// Deferred crash reaction executed in crash_task (safe for logging and delays)
static void on_crash_deferred(void)
{
    s_hazard_on = true;
    load_relay_set(true);
    load_buzzer_set(true);
    vTaskDelay(pdMS_TO_TICKS(150));
    load_relay_set(false);
    load_buzzer_set(false);
    ESP_LOGE(TAG, "!!! CRASH SENSOR TRIGGERED - Hazard lights forced ON !!!");
}

// Variable-period blinker task controlled by potentiometer (200..800 ms)
static void blink_task(void *arg)
{
    bool led_phase = false;

    while (1) {
        uint16_t raw = pot_sensor_get_raw();
        uint32_t period_ms = 200u + (((uint32_t)raw * 600u) / 4095u);

        if (s_hazard_on || s_turn_l_on) {
            led_phase = !led_phase;
            load_buzzer_set(led_phase);
        } else {
            load_buzzer_set(false);
            led_phase = false;
        }

        vTaskDelay(pdMS_TO_TICKS(period_ms / 2u));
    }
}

void app_main(void)
{
    load_driver_init();

    button_fsm_init(&s_buttons[IDX_LOCK],   BTN_LOCK_PIN);
    button_fsm_init(&s_buttons[IDX_TURN_L], BTN_TURN_L_PIN);
    button_fsm_init(&s_buttons[IDX_HAZARD], BTN_HAZARD_PIN);

    crash_sensor_init(on_crash_deferred);
    pot_sensor_init();
    button_fsm_start_timer();

    xTaskCreate(blink_task, "blink_task", 2048, NULL, 5, NULL);

    ESP_LOGI(TAG, "Body Control Module started.");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP_LOGI(TAG, "Status: locked=%d valet=%d turnL=%d hazard=%d pot=%u",
                 s_locked, s_valet_mode, s_turn_l_on, s_hazard_on,
                 pot_sensor_get_raw());
    }
}
