idf_component_register(SRCS "face_render.c" "face_eyes.c" INCLUDE_DIRS "include"
                       PRIV_REQUIRES display_ili9341 freertos esp_system esp_timer)
