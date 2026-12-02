idf_component_register(SRCS "env_control.c" INCLUDE_DIRS "include"
                       PRIV_REQUIRES sensor_hub servo_flower status_led display_ili9341 freertos)
