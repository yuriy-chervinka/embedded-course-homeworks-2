#include "bsp_led.h"
#include "driver/gpio.h"

void bsp_led_init(uint32_t gpio_num)
{
	gpio_reset_pin((gpio_num_t)gpio_num);
	gpio_set_direction((gpio_num_t)gpio_num, GPIO_MODE_OUTPUT);
}

void bsp_led_set(uint32_t gpio_num, bool state)
{
	gpio_set_level((gpio_num_t)gpio_num, state ? 1 : 0);
}