idf_component_register(SRCS "app.c"
                            "audio.c"
                            "controls.c"
                            "display.c"
                            "game.c"
                            "main.c"
                       INCLUDE_DIRS "../include"
                       REQUIRES driver 
                                esp_driver_ledc 
                                esp_driver_rmt 
                                esp_driver_gpio 
                                esp_timer)