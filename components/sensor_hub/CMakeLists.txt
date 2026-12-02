idf_component_register(SRCS "sensor_hub.c" INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c freertos
                       PRIV_REQUIRES board_config bme280 cm1107 pm2009 cb_hcho battery servo_flower )
