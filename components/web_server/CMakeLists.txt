idf_component_register(SRCS "web_server.c" INCLUDE_DIRS "include"
                       REQUIRES esp_http_server
                       PRIV_REQUIRES sensor_hub servo_flower env_control)
