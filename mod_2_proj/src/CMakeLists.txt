idf_component_register(
    SRCS "app_main.c"
    INCLUDE_DIRS "."
    REQUIRES button_fsm load_driver pot_sensor freertos esp_common
)