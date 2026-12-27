#pragma once

#include <stdbool.h>
#include <stdint.h>

void bsp_led_init(uint32_t gpio_num);
void bsp_led_set(uint32_t gpio_num, bool state);