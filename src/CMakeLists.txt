idf_component_register(SRCS "game.c"
                            "controls.c"
                            "audio.c"
                            "display.c"
                            "app.c"
                            "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES driver 
                                esp_driver_ledc 
                                esp_driver_rmt 
                                esp_driver_gpio 
                                esp_timer)