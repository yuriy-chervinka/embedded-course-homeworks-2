idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES sma_filter ldr_sensor esp_driver_gpio freertos esp_common
)