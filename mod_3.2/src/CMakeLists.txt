idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES adc_cal_reader freertos esp_common
)