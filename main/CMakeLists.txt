idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES board_config sensor_hub servo_flower status_led
                                display_ili9341 face_eyes env_control wifi_manager web_server dev_console nvs_flash)
