idf_component_register(SRCS "dev_console.c" INCLUDE_DIRS "include"
                       PRIV_REQUIRES servo_flower freertos esp_driver_usb_serial_jtag)