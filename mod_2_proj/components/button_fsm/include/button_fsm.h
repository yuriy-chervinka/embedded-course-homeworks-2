#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "driver/gpio.h"

// Timing constants
#define BTN_DEBOUNCE_MS       50u   // Debounce window for PRESSED->HELD and RELEASE->IDLE
#define BTN_LONG_PRESS_MS  2'000u   // Long press threshold
#define BTN_FSM_TICK_MS       10u   // Periodic esp_timer polling interval

// Crash sensor hardware interrupt pin
#define CRASH_SENSOR_PIN   GPIO_NUM_7


#ifdef __cplusplus
extern "C" {
#endif

// Debounce FSM states
typedef enum {
    BTN_STATE_IDLE = 0,
    BTN_STATE_PRESSED,
    BTN_STATE_HELD,
    BTN_STATE_RELEASE,
} button_state_t;

// Events emitted once per press cycle
typedef enum {
    BTN_EVENT_NONE = 0,
    BTN_EVENT_SHORT_PRESS, // Released before LONG_PRESS_MS
    BTN_EVENT_LONG_PRESS,  // Held >= LONG_PRESS_MS (emitted immediately while held)
} button_event_t;

// Button structure
typedef struct {
    gpio_num_t pin;          // Button GPIO pin
    button_state_t state;    // Current FSM state
    uint32_t state_enter_ms; // Timestamp (ms) when entering current state
    bool long_fired;         // Guard flag ensuring LONG_PRESS fires once
} button_fsm_t;

// FSM button API
void button_fsm_init(button_fsm_t *btn, gpio_num_t pin);
button_event_t button_fsm_tick(button_fsm_t *btn, uint32_t now_ms);
void button_fsm_start_timer(void);

// Application hook called every 10 ms by fsm_timer_cb (implemented in app_main.c)
void app_fsm_tick_all(uint32_t now_ms);

// Crash sensor ISR API
void crash_sensor_init(void (*on_crash_isr_deferred)(void));

#ifdef __cplusplus
}
#endif
