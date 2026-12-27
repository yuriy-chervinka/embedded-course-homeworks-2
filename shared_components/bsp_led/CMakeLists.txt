idf_component_register(
    SRCS "bsp_led.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_gpio
)
