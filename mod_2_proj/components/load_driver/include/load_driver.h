#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LOAD_BUZZER_PIN GPIO_NUM_11 // BC547B base via 220 Ohm resistor
#define LOAD_RELAY_PIN  GPIO_NUM_12 // Songle Relay Module IN pin

void load_driver_init(void);
void load_relay_set(bool on);
void load_buzzer_set(bool on);
void load_buzzer_chirp(uint32_t ms);

#ifdef __cplusplus
}
#endif
